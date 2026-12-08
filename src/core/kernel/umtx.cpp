// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include <array>
#include <atomic>
#include <cstring>
#include <limits>
#include <utility>

#include "common/enum.h"
#include "common/logging/log.h"
#include "core/kernel/dynlib.h"
#include "core/kernel/mutex.h"
#include "core/kernel/queue.h"
#include "core/kernel/sleepqueue.h"
#include "core/kernel/syscalls.h"
#include "core/kernel/thr.h"
#include "core/kernel/umtx.h"

namespace Core {

enum class UmtxType : u32 {
    SimpleWait = 0,
    Cv = 1,
    Sem = 2,
    Umtx = 3,
    SimpleMutex = 4,
    PiMutex = 5,
    PpMutex = 6,
    Rwlock = 7,
};

struct UmtxKey {
    uintptr_t a{};
    uintptr_t b{};
    UmtxType type{};
    u32 hash{};
    bool shared{false};
};

struct UmtxqQueue;

enum class UqFlags : u32 {
    None = 0x0u,
    Umtxq = 0x1u,
};
DECLARE_ENUM_FLAG_OPERATORS(UqFlags)

struct UmtxQ : TailqEntry<UmtxQ> {
    UmtxKey uq_key{};
    UqFlags uq_flags{UqFlags::None};
    s32 uq_inherited_pri{0x3ff};
    KThread* uq_thread{nullptr};
    UmtxqQueue* uq_spare_queue{nullptr};
    UmtxqQueue* uq_cur_queue{nullptr};
};

struct UmtxqQueue : ListEntry<UmtxqQueue> {
    Tailq<UmtxQ> head;
    UmtxKey key{};
    s32 length{0};
};

using UmtxqList = List<UmtxqQueue>;

namespace {

constexpr size_t UmtxChains = 512;
constexpr u32 UmtxGoldenRatioPrime = 0x9e370001u;
constexpr u32 UmtxShifts = 23;
constexpr s32 UmtxBusySpins = 200;

constexpr u32 UmutexUnowned = 0x0;
constexpr u32 UmutexDestroyed = 0x40000000u;
constexpr u32 UmutexContested = 0x80000000u;

enum class UmutexFlags : u32 {
    None = 0x0u,
    ErrorCheck = 0x02u,
    PrioInherit = 0x04u,
    PrioProtect = 0x08u,
    Handoff = 0x80u,
    KernelPrio = 0x400u,    // Orbis
};
DECLARE_ENUM_FLAG_OPERATORS(UmutexFlags)

enum class UrwlockState : u32 {
    WriteOwner = 0x80000000u,
    WriteWaiters = 0x40000000u,
    ReadWaiters = 0x20000000u,
    MaxReaders = 0x1fffffffu,
};
DECLARE_ENUM_FLAG_OPERATORS(UrwlockState)

UrwlockState IncReaders(UrwlockState state) {
    return static_cast<UrwlockState>(std::to_underlying(state) + 1);
}

UrwlockState DecReaders(UrwlockState state) {
    return static_cast<UrwlockState>(std::to_underlying(state) - 1);
}

enum class UrwlockFlags : u32 {
    PreferReader = 0x2u,
};
DECLARE_ENUM_FLAG_OPERATORS(UrwlockFlags)

enum class CvWaitFlags : u64 {
    CheckUnparking = 0x01ULL,
    AbsTime = 0x02ULL,
    ClockId = 0x04ULL,
};
DECLARE_ENUM_FLAG_OPERATORS(CvWaitFlags)

struct Umutex {
    u32 m_owner;
    UmutexFlags m_flags;
    u32 m_ceilings[2];
    u32 m_spare[4];
};
static_assert(sizeof(Umutex) == 32);

struct Ucond {
    u32 c_has_waiters;
    u32 c_flags;
    Clock c_clockid;
    u32 c_spare[1];
};
static_assert(sizeof(Ucond) == 16);

struct Urwlock {
    UrwlockState rw_state;
    UrwlockFlags rw_flags;
    u32 rw_blocked_readers;
    u32 rw_blocked_writers;
    u32 rw_spare[4];
};
static_assert(sizeof(Urwlock) == 32);

struct Usem {
    u32 has_waiters;
    u32 count;
    u32 flags;
};

struct UmtxqChain {
    static constexpr s32 SharedQueue = 0;
    static constexpr s32 ExclusiveQueue = 1;

    Mtx uc_lock{};
    UmtxqList uc_queue[2];
    UmtxqList uc_spare_queue;
    std::atomic<s32> uc_busy{0};
    s32 uc_waiters{0};

    UmtxqChain() {
        MtxInit(&uc_lock, "umtxql", nullptr, MtxOpts::Def);
    }

    ~UmtxqChain() {
        MtxDestroy(&uc_lock);
    }
};

UmtxKey UmtxKeyGet(Proc& proc, const void* addr, UmtxType type) {
    UmtxKey key{};
    key.type = type;
    key.shared = false;
    key.a = reinterpret_cast<uintptr_t>(&proc);
    key.b = reinterpret_cast<uintptr_t>(addr);
    key.hash =
        ((static_cast<u32>(key.b) + static_cast<u32>(key.a)) * UmtxGoldenRatioPrime) >> UmtxShifts;
    return key;
}

bool UmtxKeyMatch(const UmtxKey& k1, const UmtxKey& k2) {
    return k1.type == k2.type && k1.a == k2.a && k1.b == k2.b;
}

UmtxqChain* UmtxqGetChain(const UmtxKey& key) {
    static std::array<std::array<UmtxqChain, UmtxChains>, 2> chains;
    const size_t table = key.type <= UmtxType::Sem ? 1 : 0;
    return &chains[table][key.hash];
}

void UmtxqLock(const UmtxKey& key) {
    MtxLock(&UmtxqGetChain(key)->uc_lock);
}

void UmtxqUnlock(const UmtxKey& key) {
    MtxUnlock(&UmtxqGetChain(key)->uc_lock);
}

void UmtxqBusy(const UmtxKey& key) {
    UmtxqChain* uc = UmtxqGetChain(key);
    if (uc->uc_busy.load(std::memory_order_acquire) != 0) {
        MtxUnlock(&uc->uc_lock);
        for (s32 spins = UmtxBusySpins;
             spins > 0 && uc->uc_busy.load(std::memory_order_relaxed) != 0; --spins) {
#if defined(__x86_64__) || defined(_M_X64)
            __builtin_ia32_pause();
#endif
        }
        MtxLock(&uc->uc_lock);
        while (uc->uc_busy.load(std::memory_order_acquire) != 0) {
            ++uc->uc_waiters;
            SleepqLock(uc);
            SleepqAdd(uc, &uc->uc_lock, "umtxqb", SleepqSleep, 0);
            MtxUnlock(&uc->uc_lock);
            SleepqWait(uc, 0);
            MtxLock(&uc->uc_lock);
            --uc->uc_waiters;
        }
    }
    uc->uc_busy.store(1, std::memory_order_release);
}

void UmtxqUnbusy(const UmtxKey& key) {
    UmtxqChain* uc = UmtxqGetChain(key);
    uc->uc_busy.store(0, std::memory_order_release);
    if (uc->uc_waiters != 0) {
        SleepqLock(uc);
        SleepqSignal(uc, SleepqSleep, 0, 0);
        SleepqRelease(uc);
    }
}

UmtxqQueue* UmtxqQueueLookup(const UmtxKey& key, s32 q) {
    UmtxqChain* uc = UmtxqGetChain(key);
    for (UmtxqQueue& uh : uc->uc_queue[q]) {
        if (UmtxKeyMatch(uh.key, key)) {
            return &uh;
        }
    }
    return nullptr;
}

void UmtxqInsertQueue(UmtxQ* uq, s32 q) {
    UmtxqChain* uc = UmtxqGetChain(uq->uq_key);
    UmtxqQueue* uh = UmtxqQueueLookup(uq->uq_key, q);
    if (uh) {
        uc->uc_spare_queue.push_front(*uq->uq_spare_queue);
    } else {
        uh = uq->uq_spare_queue;
        uh->key = uq->uq_key;
        uc->uc_queue[q].push_front(*uh);
    }
    uq->uq_spare_queue = nullptr;

    uh->head.push_back(*uq);
    ++uh->length;
    uq->uq_flags |= UqFlags::Umtxq;
    uq->uq_cur_queue = uh;
}

void UmtxqInsert(UmtxQ* uq) {
    UmtxqInsertQueue(uq, UmtxqChain::SharedQueue);
}

void UmtxqRemove(UmtxQ* uq) {
    if (False(uq->uq_flags & UqFlags::Umtxq)) {
        return;
    }
    UmtxqChain* uc = UmtxqGetChain(uq->uq_key);
    UmtxqQueue* uh = uq->uq_cur_queue;
    uh->head.remove(*uq);
    --uh->length;
    uq->uq_flags &= ~UqFlags::Umtxq;
    if (uh->head.empty()) {
        UmtxqList::remove(*uh);
    } else {
        uh = uc->uc_spare_queue.front();
        UmtxqList::remove(*uh);
    }
    uq->uq_spare_queue = uh;
    uq->uq_cur_queue = nullptr;
}

void UmtxqWakeWaiterLocked(UmtxQ& uq) {
    SleepqLock(&uq);
    SleepqBroadcast(&uq, SleepqSleep, 0, 0);
    SleepqRelease(&uq);
}

s32 UmtxqCount(const UmtxKey& key) {
    UmtxqQueue* uh = UmtxqQueueLookup(key, UmtxqChain::SharedQueue);
    return uh ? uh->length : 0;
}

UmtxQ* UmtxqFirst(const UmtxKey& key, s32 q = UmtxqChain::SharedQueue) {
    UmtxqQueue* uh = UmtxqQueueLookup(key, q);
    return uh ? uh->head.front() : nullptr;
}

s32 UmtxqSignalQueue(const UmtxKey& key, s32 n_wake, s32 q) {
    UmtxqQueue* uh = UmtxqQueueLookup(key, q);
    if (!uh) {
        return 0;
    }
    s32 woken = 0;
    while (woken < n_wake) {
        UmtxQ* uq = uh->head.front();
        if (!uq) {
            break;
        }
        const bool last = uh->length == 1;
        UmtxqRemove(uq);
        UmtxqWakeWaiterLocked(*uq);
        ++woken;
        if (last) {
            break;
        }
    }
    return woken;
}

s32 UmtxqSignal(const UmtxKey& key, s32 n_wake) {
    return UmtxqSignalQueue(key, n_wake, UmtxqChain::SharedQueue);
}

bool UmtxqSignalByTid(const UmtxKey& key, s32 tid, s32 q = UmtxqChain::SharedQueue) {
    UmtxqQueue* uh = UmtxqQueueLookup(key, q);
    if (!uh) {
        return false;
    }
    for (UmtxQ& uq : uh->head) {
        if (uq.uq_thread->td_tid == tid) {
            UmtxqRemove(&uq);
            UmtxqWakeWaiterLocked(uq);
            return true;
        }
    }
    return false;
}

template <typename T>
    requires(sizeof(T) == sizeof(u32))
T AtomicLoad32(const T* ptr) {
    return std::atomic_ref(*ptr).load(std::memory_order_seq_cst);
}

template <typename T>
    requires(sizeof(T) == sizeof(u32))
void AtomicStore32(T* ptr, T val) {
    std::atomic_ref(*ptr).store(val, std::memory_order_seq_cst);
}

template <typename T>
    requires(sizeof(T) == sizeof(u32))
T AtomicCas32(T* ptr, T expected, T desired) {
    std::atomic_ref(*ptr).compare_exchange_strong(expected, desired, std::memory_order_seq_cst);
    return expected;
}

template <typename T>
    requires(sizeof(T) == sizeof(u64))
T AtomicLoad64(const T* ptr) {
    return std::atomic_ref(*ptr).load(std::memory_order_seq_cst);
}

template <typename T>
    requires(sizeof(T) == sizeof(u64))
T AtomicCas64(T* ptr, T expected, T desired) {
    std::atomic_ref(*ptr).compare_exchange_strong(expected, desired, std::memory_order_seq_cst);
    return expected;
}

KernelError CopyTimespec(const void* uaddr, KernelTimespec& out) {
    std::memcpy(&out, uaddr, sizeof(out));
    if (out.tv_nsec < 0 || out.tv_nsec >= 1000000000LL) {
        return KernelError::Inval;
    }
    return KernelError::Ok;
}

KernelTimespec GetNanoUptime() {
    KernelTimespec now{};
    KernClockGettime(Clock::Uptime, now.tv_sec, now.tv_nsec);
    return now;
}

void AddTimespec(KernelTimespec& base, const KernelTimespec& delta) {
    if (delta.tv_sec >= 0 && delta.tv_sec > std::numeric_limits<s64>::max() - base.tv_sec) {
        base.tv_sec = std::numeric_limits<s64>::max();
        base.tv_nsec = 999999999LL;
        return;
    }
    base.tv_sec += delta.tv_sec;
    base.tv_nsec += delta.tv_nsec;
    if (base.tv_nsec >= 1000000000LL) {
        if (base.tv_sec < std::numeric_limits<s64>::max()) {
            ++base.tv_sec;
            base.tv_nsec -= 1000000000LL;
        } else {
            base.tv_nsec = 999999999LL;
        }
    }
}

bool MakeRelativeDeadline(const KernelTimespec* ts, KernelTimespec& deadline) {
    if (!ts) {
        return false;
    }
    deadline = GetNanoUptime();
    AddTimespec(deadline, *ts);
    return true;
}

KernelError UmtxqSleepDeadlineLocked(UmtxQ* uq, const char* wmesg, bool has_deadline,
                                     const KernelTimespec& deadline) {
    UmtxqChain* uc = UmtxqGetChain(uq->uq_key);
    if (!has_deadline) {
        while (True(uq->uq_flags & UqFlags::Umtxq)) {
            SleepqLock(uq);
            SleepqAdd(uq, &uc->uc_lock, wmesg, SleepqSleep | SleepqInterruptible, 0);
            MtxUnlock(&uc->uc_lock);
            const KernelError res = SleepqWaitSig(uq, 0);
            MtxLock(&uc->uc_lock);
            if (False(uq->uq_flags & UqFlags::Umtxq)) {
                return KernelError::Ok;
            }
            if (res == KernelError::Intr || res == KernelError::Restart) {
                return res;
            }
        }
        return KernelError::Ok;
    }

    while (True(uq->uq_flags & UqFlags::Umtxq)) {
        const KernelTimespec now = GetNanoUptime();
        s64 diff_sec = deadline.tv_sec - now.tv_sec;
        s64 diff_nsec = deadline.tv_nsec - now.tv_nsec;
        if (diff_nsec < 0) {
            --diff_sec;
            diff_nsec += 1000000000LL;
        }
        if (diff_sec < 0 || (diff_sec == 0 && diff_nsec <= 0)) {
            return KernelError::TimedOut;
        }
        const KernelTimeval tv{
            .tv_sec = diff_sec,
            .tv_usec = diff_nsec / 1000,
        };
        SleepqLock(uq);
        SleepqAdd(uq, &uc->uc_lock, wmesg, SleepqSleep | SleepqInterruptible, 0);
        SleepqSetTimeout(uq, TvToHz(&tv));
        MtxUnlock(&uc->uc_lock);

        const KernelError res = SleepqTimedwaitSig(uq, 0);
        MtxLock(&uc->uc_lock);
        if (False(uq->uq_flags & UqFlags::Umtxq)) {
            return KernelError::Ok;
        }
        if (res == KernelError::WouldBlock) {
            continue;
        }
        if (res == KernelError::Intr || res == KernelError::Restart) {
            return res;
        }
    }
    return KernelError::Ok;
}

KernelError UmtxqSleepLocked(UmtxQ* uq, const char* wmesg, const KernelTimespec* ts,
                             bool abs_time = false, Clock clock_id = Clock::Realtime,
                             bool use_clock = false) {
    if (!ts) {
        return UmtxqSleepDeadlineLocked(uq, wmesg, false, KernelTimespec{});
    }

    if (!abs_time && !use_clock) {
        KernelTimespec deadline{};
        MakeRelativeDeadline(ts, deadline);
        return UmtxqSleepDeadlineLocked(uq, wmesg, true, deadline);
    }

    KernelTimespec target = *ts;
    if (!abs_time) {
        KernelTimespec start{};
        if (KernClockGettime(clock_id, start.tv_sec, start.tv_nsec) !=
            KernelError::Ok) {
            return KernelError::TimedOut;
        }
        AddTimespec(start, *ts);
        target = start;
    }

    UmtxqChain* uc = UmtxqGetChain(uq->uq_key);
    KernelError out_err = KernelError::TimedOut;
    while (True(uq->uq_flags & UqFlags::Umtxq)) {
        s64 now_sec = 0;
        s64 now_nsec = 0;
        if (KernClockGettime(clock_id, now_sec, now_nsec) != KernelError::Ok) {
            break;
        }
        s64 diff_sec = target.tv_sec - now_sec;
        s64 diff_nsec = target.tv_nsec - now_nsec;
        if (diff_nsec < 0) {
            --diff_sec;
            diff_nsec += 1000000000LL;
        }
        if (diff_sec < 0 || (diff_sec == 0 && diff_nsec <= 0)) {
            break;
        }
        const KernelTimeval tv{
            .tv_sec = diff_sec,
            .tv_usec = diff_nsec / 1000,
        };
        SleepqLock(uq);
        SleepqAdd(uq, &uc->uc_lock, wmesg, SleepqSleep | SleepqInterruptible, 0);
        SleepqSetTimeout(uq, TvToHz(&tv));
        MtxUnlock(&uc->uc_lock);

        const KernelError res = SleepqTimedwaitSig(uq, 0);
        MtxLock(&uc->uc_lock);
        if (False(uq->uq_flags & UqFlags::Umtxq)) {
            return KernelError::Ok;
        }
        if (res == KernelError::Intr || res == KernelError::Restart) {
            out_err = res;
            break;
        }
    }
    if (True(uq->uq_flags & UqFlags::Umtxq)) {
        return out_err;
    }
    return KernelError::Ok;
}

KernelError MapLockSignalError(KernelError err, bool has_timeout) {
    if (!has_timeout && err == KernelError::Intr) {
        return KernelError::Restart;
    }
    if (has_timeout && err == KernelError::Restart) {
        return KernelError::Intr;
    }
    return err;
}

KernelError DoWait(Proc& proc, void* addr, u64 val, const KernelTimespec* ts, bool compat32) {
    if (!addr) {
        return KernelError::Fault;
    }
    KThread& td = CurThread(proc);
    UmtxQ* uq = td.td_umtxq;
    uq->uq_key = UmtxKeyGet(proc, addr, UmtxType::SimpleWait);

    UmtxqLock(uq->uq_key);
    UmtxqInsert(uq);
    UmtxqUnlock(uq->uq_key);

    const bool matches = compat32 ? (AtomicLoad32(reinterpret_cast<const u32*>(addr)) == val)
                                  : (AtomicLoad64(reinterpret_cast<const u64*>(addr)) == val);

    UmtxqLock(uq->uq_key);
    KernelError err = KernelError::Ok;
    if (matches) {
        err = UmtxqSleepLocked(uq, "uwait", ts);
        if (True(uq->uq_flags & UqFlags::Umtxq)) {
            UmtxqRemove(uq);
        }
        if (err == KernelError::Restart) {
            err = KernelError::Intr;
        }
    } else {
        UmtxqRemove(uq);
    }
    UmtxqUnlock(uq->uq_key);
    return err;
}

KernelError DoLockUmtx(Proc& proc, u64* addr, u64 id, const KernelTimespec* ts) {
    if (!addr) {
        return KernelError::Fault;
    }
    constexpr u64 UmtxContested = 0x8000000000000000ULL;
    KThread& td = CurThread(proc);
    UmtxQ* uq = td.td_umtxq;
    uq->uq_key = UmtxKeyGet(proc, addr, UmtxType::Umtx);
    KernelTimespec deadline{};
    const bool has_deadline = MakeRelativeDeadline(ts, deadline);
    KernelError err = KernelError::Ok;

    for (;;) {
        const u64 owner = AtomicCas64(addr, u64{0}, id);
        if (owner == 0) {
            return KernelError::Ok;
        }
        if (owner == UmtxContested) {
            if (AtomicCas64(addr, UmtxContested, id | UmtxContested) == UmtxContested) {
                return KernelError::Ok;
            }
            continue;
        }
        if (owner == UmutexDestroyed) {
            return KernelError::Inval;
        }
        if (err != KernelError::Ok) {
            return MapLockSignalError(err, has_deadline);
        }

        UmtxqLock(uq->uq_key);
        UmtxqBusy(uq->uq_key);
        UmtxqInsert(uq);
        UmtxqUnbusy(uq->uq_key);
        UmtxqUnlock(uq->uq_key);

        const bool contested = AtomicCas64(addr, owner, owner | UmtxContested) == owner;

        UmtxqLock(uq->uq_key);
        if (contested) {
            err = UmtxqSleepDeadlineLocked(uq, "umtx", has_deadline, deadline);
        }
        if (True(uq->uq_flags & UqFlags::Umtxq)) {
            UmtxqRemove(uq);
        }
        UmtxqUnlock(uq->uq_key);
    }
}

KernelError DoUnlockUmtx(Proc& proc, u64* addr, u64 id) {
    if (!addr) {
        return KernelError::Fault;
    }
    constexpr u64 UmtxContested = 0x8000000000000000ULL;
    const u64 initial = AtomicLoad64(addr);
    if (initial == UmutexDestroyed) {
        return KernelError::Inval;
    }
    if ((initial & ~UmtxContested) != id) {
        return KernelError::Perm;
    }
    u64 owner = initial;
    if ((initial & UmtxContested) == 0) {
        owner = AtomicCas64(addr, initial, u64{0});
        if (owner == initial) {
            return KernelError::Ok;
        }
    }

    const UmtxKey key = UmtxKeyGet(proc, addr, UmtxType::Umtx);
    UmtxqLock(key);
    UmtxqBusy(key);
    const s32 count = UmtxqCount(key);
    const u64 new_val = count > 1 ? UmtxContested : 0ULL;
    UmtxqUnlock(key);
    const u64 prev = AtomicCas64(addr, owner, new_val);
    UmtxqLock(key);
    UmtxqSignal(key, 1);
    UmtxqUnbusy(key);
    UmtxqUnlock(key);
    return prev == owner ? KernelError::Ok : KernelError::Inval;
}

bool TryMutexKeyType(UmutexFlags flags, UmtxType& out_type) {
    switch (flags & (UmutexFlags::PrioInherit | UmutexFlags::PrioProtect)) {
    case UmutexFlags::None:
        out_type = UmtxType::SimpleMutex;
        return true;
    case UmutexFlags::PrioInherit:
        out_type = UmtxType::PiMutex;
        return true;
    case UmutexFlags::PrioProtect:
        out_type = UmtxType::PpMutex;
        return true;
    default:
        return false;
    }
}

bool ValidatePpCeiling(UmutexFlags flags, u32 ceiling) {
    if (False(flags & UmutexFlags::KernelPrio)) {
        return ceiling <= 0x2ffu;
    }
    return ceiling - 0x100u <= 0x27fu;
}

KernelError DoLockPp(Proc& proc, Umutex* m, UmutexFlags flags, const KernelTimespec* ts, s32 mode) {
    KThread& td = CurThread(proc);
    UmtxQ* uq = td.td_umtxq;
    const u32 tid = static_cast<u32>(td.td_tid);
    const u32 desired = tid | UmutexContested;
    uq->uq_key = UmtxKeyGet(proc, m, UmtxType::PpMutex);
    KernelTimespec deadline{};
    const bool has_deadline = MakeRelativeDeadline(ts, deadline);
    KernelError err = KernelError::Ok;

    for (;;) {
        UmtxqLock(uq->uq_key);
        UmtxqBusy(uq->uq_key);
        UmtxqUnlock(uq->uq_key);

        const u32 ceiling = AtomicLoad32(&m->m_ceilings[0]);
        if (!ValidatePpCeiling(flags, ceiling)) {
            err = KernelError::Inval;
            break;
        }

        const u32 owner = AtomicCas32(&m->m_owner, UmutexContested, desired);
        if (owner == UmutexContested || owner == desired) {
            err = KernelError::Ok;
            break;
        }
        if (owner == UmutexDestroyed) {
            err = KernelError::Inval;
            break;
        }
        if ((owner & ~UmutexContested) == tid && True(flags & UmutexFlags::ErrorCheck)) {
            err = KernelError::DeadLk;
            break;
        }
        if (mode != 0) {
            err = KernelError::Busy;
            break;
        }
        if (err != KernelError::Ok) {
            err = MapLockSignalError(err, has_deadline);
            break;
        }

        UmtxqLock(uq->uq_key);
        UmtxqInsert(uq);
        UmtxqUnbusy(uq->uq_key);
        err = UmtxqSleepDeadlineLocked(uq, "umtxpp", has_deadline, deadline);
        if (True(uq->uq_flags & UqFlags::Umtxq)) {
            UmtxqRemove(uq);
        }
        UmtxqUnlock(uq->uq_key);
    }

    UmtxqLock(uq->uq_key);
    UmtxqUnbusy(uq->uq_key);
    UmtxqUnlock(uq->uq_key);
    return err;
}

KernelError DoLockUmutex(Proc& proc, Umutex* m, const KernelTimespec* ts, s32 mode) {
    if (!m) {
        return KernelError::Fault;
    }
    const auto flags = AtomicLoad32(&m->m_flags);
    auto key_type = UmtxType::SimpleMutex;
    if (!TryMutexKeyType(flags, key_type)) {
        return KernelError::Inval;
    }
    if (key_type == UmtxType::PpMutex) {
        return DoLockPp(proc, m, flags, ts, mode);
    }
    KThread& td = CurThread(proc);
    UmtxQ* uq = td.td_umtxq;
    const u32 tid = static_cast<u32>(td.td_tid);
    uq->uq_key = UmtxKeyGet(proc, m, key_type);
    KernelTimespec deadline{};
    const bool has_deadline = MakeRelativeDeadline(ts, deadline);
    KernelError err = KernelError::Ok;

    for (;;) {
        u32 owner = AtomicLoad32(&m->m_owner);
        u32 owner_tid = owner & ~UmutexContested;
        if (owner_tid == tid) {
            return KernelError::Ok;
        }
        if (owner == UmutexDestroyed) {
            return KernelError::Inval;
        }

        if (mode == 2) {
            if (owner_tid == UmutexUnowned) {
                return KernelError::Ok;
            }
        } else {
            owner = AtomicCas32(&m->m_owner, UmutexUnowned, tid);
            if (owner == UmutexUnowned) {
                return KernelError::Ok;
            }
            if (owner == UmutexContested) {
                if (AtomicCas32(&m->m_owner, UmutexContested, tid | UmutexContested) ==
                    UmutexContested) {
                    return KernelError::Ok;
                }
                continue;
            }
            owner_tid = owner & ~UmutexContested;
        }

        if (owner_tid == tid && True(flags & UmutexFlags::ErrorCheck)) {
            return KernelError::DeadLk;
        }
        if (mode == 1) {
            return KernelError::Busy;
        }
        if (err != KernelError::Ok) {
            if (mode == 2 && !has_deadline) {
                return err;
            }
            return MapLockSignalError(err, has_deadline);
        }

        UmtxqLock(uq->uq_key);
        UmtxqBusy(uq->uq_key);
        UmtxqInsert(uq);
        UmtxqUnlock(uq->uq_key);

        const bool contested = AtomicCas32(&m->m_owner, owner, owner | UmutexContested) == owner;

        UmtxqLock(uq->uq_key);
        UmtxqUnbusy(uq->uq_key);
        if (!contested) {
            UmtxqRemove(uq);
            UmtxqUnlock(uq->uq_key);
            continue;
        }

        const char* wmesg = key_type == UmtxType::PiMutex ? "umtxpi" : "umtxn";
        err = UmtxqSleepDeadlineLocked(uq, wmesg, has_deadline, deadline);
        if (True(uq->uq_flags & UqFlags::Umtxq)) {
            UmtxqRemove(uq);
        }
        UmtxqUnlock(uq->uq_key);
    }
}

KernelError DoUnlockUmutex(Proc& proc, Umutex* m) {
    if (!m) {
        return KernelError::Fault;
    }
    const auto flags = AtomicLoad32(&m->m_flags);
    auto key_type = UmtxType::SimpleMutex;
    if (!TryMutexKeyType(flags, key_type)) {
        return KernelError::Inval;
    }
    const bool is_pp = key_type == UmtxType::PpMutex;
    const u32 tid = static_cast<u32>(CurThread(proc).td_tid);

    const u32 initial = AtomicLoad32(&m->m_owner);
    if (initial == UmutexDestroyed) {
        return KernelError::Inval;
    }
    if ((initial & ~UmutexContested) != tid) {
        return KernelError::Perm;
    }
    if (is_pp) {
        const u32 rceiling = AtomicLoad32(&m->m_ceilings[1]);
        if (rceiling != 0xffffffffu && rceiling > 767u) {
            return KernelError::Inval;
        }
    }

    u32 owner = initial;
    if (!is_pp && (initial & UmutexContested) == 0) {
        owner = AtomicCas32(&m->m_owner, initial, UmutexUnowned);
        if (owner == initial) {
            return KernelError::Ok;
        }
    }

    const UmtxKey key = UmtxKeyGet(proc, m, key_type);
    UmtxqLock(key);
    UmtxqBusy(key);

    const s32 count = UmtxqCount(key);
    u32 prev = owner;
    if (True(flags & UmutexFlags::Handoff)) {
        UmtxQ* head = UmtxqFirst(key);
        const s32 head_tid = head != nullptr ? head->uq_thread->td_tid : -1;
        u32 next_owner = is_pp ? UmutexContested : UmutexUnowned;
        if (head_tid >= 0) {
            next_owner = static_cast<u32>(head_tid);
            if (is_pp || count > 1) {
                next_owner |= UmutexContested;
            }
        }
        UmtxqUnlock(key);
        prev = is_pp ? (AtomicStore32(&m->m_owner, next_owner), owner)
                     : AtomicCas32(&m->m_owner, owner, next_owner);
        UmtxqLock(key);
        if (head_tid >= 0) {
            UmtxqSignalByTid(key, head_tid);
        }
    } else {
        const u32 next_owner = (is_pp || count > 1) ? UmutexContested : UmutexUnowned;
        UmtxqUnlock(key);
        prev = is_pp ? (AtomicStore32(&m->m_owner, next_owner), owner)
                     : AtomicCas32(&m->m_owner, owner, next_owner);
        UmtxqLock(key);
        UmtxqSignal(key, 1);
    }
    UmtxqUnbusy(key);
    UmtxqUnlock(key);
    return prev == owner ? KernelError::Ok : KernelError::Inval;
}

KernelError DoWakeUmutex(Proc& proc, Umutex* m) {
    if (!m) {
        return KernelError::Fault;
    }
    const u32 cur_owner = AtomicLoad32(&m->m_owner);
    if ((cur_owner & ~UmutexContested) != UmutexUnowned) {
        return KernelError::Ok;
    }
    const auto flags = std::atomic_ref(m->m_flags).load(std::memory_order_acquire);

    const UmtxKey key = UmtxKeyGet(proc, m, UmtxType::SimpleMutex);
    UmtxqLock(key);
    UmtxqBusy(key);

    const s32 count = UmtxqCount(key);
    if (True(flags & UmutexFlags::Handoff)) {
        UmtxQ* head = UmtxqFirst(key);
        const s32 head_tid = head != nullptr ? head->uq_thread->td_tid : -1;
        u32 next_owner = UmutexUnowned;
        if (count > 0 && head_tid >= 0) {
            next_owner = static_cast<u32>(head_tid);
            if (count > 1) {
                next_owner |= UmutexContested;
            }
        }
        UmtxqUnlock(key);
        const u32 prev = AtomicCas32(&m->m_owner, UmutexContested, next_owner);
        UmtxqLock(key);
        if (prev == UmutexContested && count > 0 && head_tid >= 0) {
            UmtxqSignalByTid(key, head_tid);
        }
    } else {
        UmtxqUnlock(key);
        u32 cur = cur_owner;
        if (count <= 1) {
            cur = AtomicCas32(&m->m_owner, UmutexContested, UmutexUnowned);
        }
        UmtxqLock(key);
        if (count > 0 && (cur & ~UmutexContested) == UmutexUnowned) {
            UmtxqSignal(key, 1);
        }
    }
    UmtxqUnbusy(key);
    UmtxqUnlock(key);
    return KernelError::Ok;
}

KernelError DoWake2Umutex(Proc& proc, Umutex* m, UmutexFlags flags) {
    if (!m) {
        return KernelError::Fault;
    }
    auto key_type = UmtxType::SimpleMutex;
    if (!TryMutexKeyType(flags, key_type)) {
        return KernelError::Inval;
    }

    const UmtxKey key = UmtxKeyGet(proc, m, key_type);
    UmtxqLock(key);
    UmtxqBusy(key);

    const s32 count = UmtxqCount(key);
    if (count == 0) {
        UmtxqUnbusy(key);
        UmtxqUnlock(key);
        return KernelError::Ok;
    }

    const bool handoff = True(flags & UmutexFlags::Handoff);
    UmtxQ* head = UmtxqFirst(key);
    const s32 head_tid = head != nullptr ? head->uq_thread->td_tid : -1;

    UmtxqUnlock(key);
    bool handoff_won = false;
    u32 owner = 0;

    if (count == 1) {
        if (handoff && head_tid >= 0) {
            owner = AtomicCas32(&m->m_owner, UmutexUnowned, static_cast<u32>(head_tid));
            if (owner == UmutexUnowned) {
                handoff_won = true;
            }
        } else {
            owner = AtomicLoad32(&m->m_owner);
        }
        if (!handoff_won) {
            while ((owner & UmutexContested) == 0 && (owner & ~UmutexContested) != UmutexUnowned) {
                const u32 prev = AtomicCas32(&m->m_owner, owner, owner | UmutexContested);
                if (prev == owner) {
                    break;
                }
                owner = prev;
            }
        }
    } else {
        if (handoff && head_tid >= 0) {
            owner = AtomicCas32(&m->m_owner, UmutexUnowned,
                                static_cast<u32>(head_tid) | UmutexContested);
            if (owner == UmutexUnowned) {
                handoff_won = true;
            }
        } else {
            owner = AtomicLoad32(&m->m_owner);
        }
        if (!handoff_won) {
            while ((owner & UmutexContested) == 0) {
                const u32 prev = AtomicCas32(&m->m_owner, owner, owner | UmutexContested);
                if (prev == owner) {
                    break;
                }
                owner = prev;
            }
        }
    }

    UmtxqLock(key);
    if (handoff_won && head_tid >= 0) {
        UmtxqSignalByTid(key, head_tid);
    } else if ((owner & ~UmutexContested) == UmutexUnowned) {
        UmtxqSignal(key, 1);
    }
    UmtxqUnbusy(key);
    UmtxqUnlock(key);
    return KernelError::Ok;
}

KernelError DoSetCeiling(Proc& proc, Umutex* m, u32 ceiling, u32* old_ceiling) {
    if (!m) {
        return KernelError::Fault;
    }
    const auto flags = AtomicLoad32(&m->m_flags);
    if (False(flags & UmutexFlags::PrioProtect)) {
        return KernelError::Inval;
    }
    if (!ValidatePpCeiling(flags, ceiling)) {
        return KernelError::Inval;
    }
    KThread& td = CurThread(proc);
    const u32 tid = static_cast<u32>(td.td_tid);
    UmtxQ* uq = td.td_umtxq;
    uq->uq_key = UmtxKeyGet(proc, m, UmtxType::PpMutex);
    u32 save_ceiling = 0;
    KernelError err = KernelError::Ok;

    for (;;) {
        UmtxqLock(uq->uq_key);
        UmtxqBusy(uq->uq_key);
        UmtxqUnlock(uq->uq_key);

        save_ceiling = AtomicLoad32(&m->m_ceilings[0]);
        const u32 owner = AtomicCas32(&m->m_owner, UmutexContested, tid | UmutexContested);
        if (owner == UmutexDestroyed) {
            err = KernelError::Inval;
            break;
        }
        if (owner == UmutexContested) {
            AtomicStore32(&m->m_ceilings[0], ceiling);
            AtomicStore32(&m->m_owner, UmutexContested);
            err = KernelError::Ok;
            break;
        }
        if ((owner & ~UmutexContested) == tid) {
            AtomicStore32(&m->m_ceilings[0], ceiling);
            err = KernelError::Ok;
            break;
        }
        if (err != KernelError::Ok) {
            break;
        }

        UmtxqLock(uq->uq_key);
        UmtxqInsert(uq);
        UmtxqUnbusy(uq->uq_key);
        err = UmtxqSleepLocked(uq, "umtxpp", nullptr);
        UmtxqRemove(uq);
        UmtxqUnlock(uq->uq_key);
    }

    UmtxqLock(uq->uq_key);
    if (err == KernelError::Ok) {
        UmtxqSignal(uq->uq_key, std::numeric_limits<s32>::max());
    }
    UmtxqUnbusy(uq->uq_key);
    UmtxqUnlock(uq->uq_key);

    if (err == KernelError::Ok && old_ceiling) {
        *old_ceiling = save_ceiling;
    }
    return err;
}

KernelError DoCvWait(Proc& proc, Ucond* cv, Umutex* m, const KernelTimespec* ts,
                     CvWaitFlags wflags) {
    if (!cv || !m) {
        return KernelError::Fault;
    }
    const bool abs_time = True(wflags & CvWaitFlags::AbsTime);
    Clock clock_id = Clock::Realtime;
    if (True(wflags & CvWaitFlags::ClockId)) {
        clock_id = AtomicLoad32(&cv->c_clockid);
        if (clock_id > Clock::Second) {
            return KernelError::Inval;
        }
    } else if (!abs_time) {
        clock_id = Clock::Proctime;
    }

    KThread& td = CurThread(proc);
    UmtxQ* uq = td.td_umtxq;
    uq->uq_key = UmtxKeyGet(proc, cv, UmtxType::Cv);

    UmtxqLock(uq->uq_key);
    UmtxqBusy(uq->uq_key);
    UmtxqInsert(uq);
    UmtxqUnlock(uq->uq_key);

    if (AtomicLoad32(&cv->c_has_waiters) == 0) {
        AtomicStore32(&cv->c_has_waiters, 1u);
    }

    UmtxqLock(uq->uq_key);
    UmtxqUnbusy(uq->uq_key);
    UmtxqUnlock(uq->uq_key);

    KernelError err = DoUnlockUmutex(proc, m);

    UmtxqLock(uq->uq_key);
    if (err == KernelError::Ok) {
        err = UmtxqSleepLocked(uq, "ucond", ts, abs_time, clock_id, true);
    }

    KernelError result = KernelError::Ok;
    if (True(uq->uq_flags & UqFlags::Umtxq)) {
        UmtxqBusy(uq->uq_key);
        if (True(uq->uq_flags & UqFlags::Umtxq)) {
            const s32 oldlen = uq->uq_cur_queue->length;
            UmtxqRemove(uq);
            if (oldlen == 1) {
                UmtxqUnlock(uq->uq_key);
                AtomicStore32(&cv->c_has_waiters, 0u);
                UmtxqLock(uq->uq_key);
            }
        }
        UmtxqUnbusy(uq->uq_key);
        result = (err == KernelError::Restart) ? KernelError::Intr : err;
    }
    UmtxqUnlock(uq->uq_key);
    return result;
}

KernelError DoCvSignal(Proc& proc, Ucond* cv, bool broadcast) {
    if (!cv) {
        return KernelError::Fault;
    }
    const UmtxKey key = UmtxKeyGet(proc, cv, UmtxType::Cv);
    UmtxqLock(key);
    UmtxqBusy(key);
    if (broadcast) {
        UmtxqSignal(key, std::numeric_limits<s32>::max());
        UmtxqUnlock(key);
        AtomicStore32(&cv->c_has_waiters, 0u);
        UmtxqLock(key);
    } else {
        const s32 count = UmtxqCount(key);
        const s32 nwake = UmtxqSignal(key, 1);
        if (count <= nwake) {
            UmtxqUnlock(key);
            AtomicStore32(&cv->c_has_waiters, 0u);
            UmtxqLock(key);
        }
    }
    UmtxqUnbusy(key);
    UmtxqUnlock(key);
    return KernelError::Ok;
}

KernelError DoCvWakeTid(Proc& proc, Ucond* cv, s32 target_tid) {
    if (!cv) {
        return KernelError::Fault;
    }
    const UmtxKey key = UmtxKeyGet(proc, cv, UmtxType::Cv);
    UmtxqLock(key);
    UmtxqBusy(key);
    const s32 total = UmtxqCount(key);
    const bool found = UmtxqSignalByTid(key, target_tid);
    if (found && total == 1) {
        UmtxqUnlock(key);
        AtomicStore32(&cv->c_has_waiters, 0u);
        UmtxqLock(key);
    }
    UmtxqUnbusy(key);
    UmtxqUnlock(key);
    return found ? KernelError::Ok : KernelError::Perm;
}

KernelError DoRwRdlock(Proc& proc, Urwlock* rw, UrwlockFlags fflags, const KernelTimespec* ts) {
    if (!rw) {
        return KernelError::Fault;
    }
    const auto flags = AtomicLoad32(&rw->rw_flags);
    const auto wrflags = True((flags | fflags) & UrwlockFlags::PreferReader)
                             ? UrwlockState::WriteOwner
                             : (UrwlockState::WriteOwner | UrwlockState::WriteWaiters);
    KThread& td = CurThread(proc);
    UmtxQ* uq = td.td_umtxq;
    uq->uq_key = UmtxKeyGet(proc, rw, UmtxType::Rwlock);
    KernelTimespec deadline{};
    const bool has_deadline = MakeRelativeDeadline(ts, deadline);
    KernelError err = KernelError::Ok;

    for (;;) {
        auto state = AtomicLoad32(&rw->rw_state);
        while (False(state & wrflags)) {
            if ((state & UrwlockState::MaxReaders) == UrwlockState::MaxReaders) {
                return KernelError::Again;
            }
            const auto old = AtomicCas32(&rw->rw_state, state, IncReaders(state));
            if (old == state) {
                return KernelError::Ok;
            }
            state = old;
        }
        if (err != KernelError::Ok) {
            return (has_deadline && err == KernelError::Restart) ? KernelError::Intr : err;
        }

        UmtxqLock(uq->uq_key);
        UmtxqBusy(uq->uq_key);
        UmtxqUnlock(uq->uq_key);

        state = AtomicLoad32(&rw->rw_state);
        while (True(state & wrflags) && False(state & UrwlockState::ReadWaiters)) {
            const auto old = AtomicCas32(&rw->rw_state, state, state | UrwlockState::ReadWaiters);
            if (old == state) {
                state |= UrwlockState::ReadWaiters;
                break;
            }
            state = old;
        }
        if (False(state & wrflags)) {
            UmtxqLock(uq->uq_key);
            UmtxqUnbusy(uq->uq_key);
            UmtxqUnlock(uq->uq_key);
            continue;
        }
        AtomicStore32(&rw->rw_blocked_readers, AtomicLoad32(&rw->rw_blocked_readers) + 1);

        do {
            UmtxqLock(uq->uq_key);
            UmtxqInsertQueue(uq, UmtxqChain::SharedQueue);
            UmtxqUnbusy(uq->uq_key);

            err = UmtxqSleepDeadlineLocked(uq, "urdlck", has_deadline, deadline);

            UmtxqBusy(uq->uq_key);
            UmtxqRemove(uq);
            UmtxqUnlock(uq->uq_key);

            if (err != KernelError::Ok) {
                break;
            }
            state = AtomicLoad32(&rw->rw_state);
        } while (True(state & wrflags));

        const u32 blocked = AtomicLoad32(&rw->rw_blocked_readers);
        AtomicStore32(&rw->rw_blocked_readers, blocked > 0 ? blocked - 1 : 0);
        if (blocked == 1) {
            auto cur = AtomicLoad32(&rw->rw_state);
            for (;;) {
                const auto old = AtomicCas32(&rw->rw_state, cur, cur & ~UrwlockState::ReadWaiters);
                if (old == cur) {
                    break;
                }
                cur = old;
            }
        }
        UmtxqLock(uq->uq_key);
        UmtxqUnbusy(uq->uq_key);
        UmtxqUnlock(uq->uq_key);
    }
}

KernelError DoRwWrlock(Proc& proc, Urwlock* rw, const KernelTimespec* ts) {
    if (!rw) {
        return KernelError::Fault;
    }
    KThread& td = CurThread(proc);
    UmtxQ* uq = td.td_umtxq;
    uq->uq_key = UmtxKeyGet(proc, rw, UmtxType::Rwlock);
    KernelTimespec deadline{};
    const bool has_deadline = MakeRelativeDeadline(ts, deadline);
    KernelError err = KernelError::Ok;
    u32 blocked_readers = 0;

    for (;;) {
        auto state = AtomicLoad32(&rw->rw_state);
        while (False(state & (UrwlockState::WriteOwner | UrwlockState::MaxReaders))) {
            const auto old = AtomicCas32(&rw->rw_state, state, state | UrwlockState::WriteOwner);
            if (old == state) {
                return KernelError::Ok;
            }
            state = old;
        }
        if (err != KernelError::Ok) {
            if (blocked_readers != 0 &&
                False(state & (UrwlockState::WriteOwner | UrwlockState::WriteWaiters))) {
                UmtxqLock(uq->uq_key);
                UmtxqBusy(uq->uq_key);
                UmtxqSignalQueue(uq->uq_key, std::numeric_limits<s32>::max(),
                                 UmtxqChain::SharedQueue);
                UmtxqUnbusy(uq->uq_key);
                UmtxqUnlock(uq->uq_key);
            }
            return (has_deadline && err == KernelError::Restart) ? KernelError::Intr : err;
        }

        UmtxqLock(uq->uq_key);
        UmtxqBusy(uq->uq_key);
        UmtxqUnlock(uq->uq_key);

        state = AtomicLoad32(&rw->rw_state);
        while (True(state & (UrwlockState::WriteOwner | UrwlockState::MaxReaders)) &&
               False(state & UrwlockState::WriteWaiters)) {
            const auto old = AtomicCas32(&rw->rw_state, state, state | UrwlockState::WriteWaiters);
            if (old == state) {
                state |= UrwlockState::WriteWaiters;
                break;
            }
            state = old;
        }
        if (False(state & (UrwlockState::WriteOwner | UrwlockState::MaxReaders))) {
            UmtxqLock(uq->uq_key);
            UmtxqUnbusy(uq->uq_key);
            UmtxqUnlock(uq->uq_key);
            continue;
        }
        AtomicStore32(&rw->rw_blocked_writers, AtomicLoad32(&rw->rw_blocked_writers) + 1);

        while (True(state & (UrwlockState::WriteOwner | UrwlockState::MaxReaders))) {
            UmtxqLock(uq->uq_key);
            UmtxqInsertQueue(uq, UmtxqChain::ExclusiveQueue);
            UmtxqUnbusy(uq->uq_key);

            err = UmtxqSleepDeadlineLocked(uq, "uwrlck", has_deadline, deadline);

            UmtxqBusy(uq->uq_key);
            UmtxqRemove(uq);
            UmtxqUnlock(uq->uq_key);

            if (err != KernelError::Ok) {
                break;
            }
            state = AtomicLoad32(&rw->rw_state);
        }

        blocked_readers = 0;
        const u32 blocked = AtomicLoad32(&rw->rw_blocked_writers);
        AtomicStore32(&rw->rw_blocked_writers, blocked > 0 ? blocked - 1 : 0);
        if (blocked == 1) {
            auto cur = AtomicLoad32(&rw->rw_state);
            for (;;) {
                const auto old = AtomicCas32(&rw->rw_state, cur, cur & ~UrwlockState::WriteWaiters);
                if (old == cur) {
                    break;
                }
                cur = old;
            }
            blocked_readers = AtomicLoad32(&rw->rw_blocked_readers);
        }
        UmtxqLock(uq->uq_key);
        UmtxqUnbusy(uq->uq_key);
        UmtxqUnlock(uq->uq_key);
    }
}

KernelError DoRwUnlock(Proc& proc, Urwlock* rw) {
    if (!rw) {
        return KernelError::Fault;
    }
    const auto flags = AtomicLoad32(&rw->rw_flags);
    const UmtxKey key = UmtxKeyGet(proc, rw, UmtxType::Rwlock);

    auto state = AtomicLoad32(&rw->rw_state);
    if (True(state & UrwlockState::WriteOwner)) {
        for (;;) {
            if (False(state & UrwlockState::WriteOwner)) {
                return KernelError::Perm;
            }
            const auto old = AtomicCas32(&rw->rw_state, state, state & ~UrwlockState::WriteOwner);
            if (old == state) {
                break;
            }
            state = old;
        }
    } else {
        for (;;) {
            if (False(state & UrwlockState::MaxReaders)) {
                return KernelError::Perm;
            }
            const auto old = AtomicCas32(&rw->rw_state, state, DecReaders(state));
            if (old == state) {
                break;
            }
            state = old;
        }
    }

    s32 wake_q = UmtxqChain::SharedQueue;
    s32 wake_count = 0;
    if (True(flags & UrwlockFlags::PreferReader)) {
        if (True(state & UrwlockState::ReadWaiters)) {
            wake_q = UmtxqChain::SharedQueue;
            wake_count = std::numeric_limits<s32>::max();
        } else if (True(state & UrwlockState::WriteWaiters)) {
            wake_q = UmtxqChain::ExclusiveQueue;
            wake_count = 1;
        }
    } else {
        if (True(state & UrwlockState::WriteWaiters)) {
            wake_q = UmtxqChain::ExclusiveQueue;
            wake_count = 1;
        } else if (True(state & UrwlockState::ReadWaiters)) {
            wake_q = UmtxqChain::SharedQueue;
            wake_count = std::numeric_limits<s32>::max();
        }
    }

    if (wake_count > 0) {
        UmtxqLock(key);
        UmtxqBusy(key);
        UmtxqSignalQueue(key, wake_count, wake_q);
        UmtxqUnbusy(key);
        UmtxqUnlock(key);
    }
    return KernelError::Ok;
}

KernelError DoSemWait(Proc& proc, Usem* sem, const KernelTimespec* ts) {
    if (!sem) {
        return KernelError::Fault;
    }
    KThread& td = CurThread(proc);
    UmtxQ* uq = td.td_umtxq;
    uq->uq_key = UmtxKeyGet(proc, sem, UmtxType::Sem);

    UmtxqLock(uq->uq_key);
    UmtxqBusy(uq->uq_key);
    UmtxqInsert(uq);
    UmtxqUnlock(uq->uq_key);

    AtomicCas32(&sem->has_waiters, 0u, 1u);
    const u32 count = AtomicLoad32(&sem->count);

    UmtxqLock(uq->uq_key);
    UmtxqUnbusy(uq->uq_key);
    KernelError err = KernelError::Ok;
    if (count == 0) {
        err = UmtxqSleepLocked(uq, "usem", ts);
        if (True(uq->uq_flags & UqFlags::Umtxq)) {
            UmtxqRemove(uq);
        }
        if (err == KernelError::Restart) {
            err = KernelError::Intr;
        }
    } else {
        UmtxqRemove(uq);
    }
    UmtxqUnlock(uq->uq_key);
    return err;
}

KernelError DoSemWake(Proc& proc, Usem* sem) {
    if (!sem) {
        return KernelError::Fault;
    }
    const UmtxKey key = UmtxKeyGet(proc, sem, UmtxType::Sem);
    UmtxqLock(key);
    UmtxqBusy(key);

    const s32 count = UmtxqCount(key);
    if (count > 0) {
        if (count == 1) {
            UmtxqUnlock(key);
            AtomicStore32(&sem->has_waiters, 0u);
            UmtxqLock(key);
        }
        UmtxqSignal(key, 1);
    }
    UmtxqUnbusy(key);
    UmtxqUnlock(key);
    return KernelError::Ok;
}

} // namespace

void UmtxThreadInit(KThread& td) {
    auto* uq = new UmtxQ();
    uq->uq_spare_queue = new UmtxqQueue();
    uq->uq_inherited_pri = 0x3ff;
    uq->uq_thread = &td;
    td.td_umtxq = uq;
}

void UmtxThreadFini(KThread& td) {
    if (td.td_umtxq) {
        delete td.td_umtxq->uq_spare_queue;
        delete td.td_umtxq;
        td.td_umtxq = nullptr;
    }
}

KernelError KernUmtxWake(Proc& proc, void* addr, s32 count, bool) {
    if (!addr) {
        return KernelError::Fault;
    }
    if (count <= 0) {
        return KernelError::Ok;
    }
    const UmtxKey key = UmtxKeyGet(proc, addr, UmtxType::SimpleWait);
    UmtxqLock(key);
    UmtxqSignal(key, count);
    UmtxqUnlock(key);
    return KernelError::Ok;
}

KernelError SysUmtxOp(KThread& td, void* obj, UmtxOp op, u64 val, void* uaddr1, void* uaddr2) {
    auto& proc = *td.td_proc;
    KernelTimespec ts{};
    const KernelTimespec* ts_ptr{};
    auto parse_timeout = [&]() -> KernelError {
        if (!uaddr2) {
            return KernelError::Ok;
        }
        const KernelError err = CopyTimespec(uaddr2, ts);
        if (err == KernelError::Ok) {
            ts_ptr = &ts;
        }
        return err;
    };

    switch (op) {
    case UmtxOp::Lock:
        if (const auto err = parse_timeout(); err != KernelError::Ok) {
            return err;
        }
        return DoLockUmtx(proc, static_cast<u64*>(obj), val, ts_ptr);
    case UmtxOp::Unlock:
        return DoUnlockUmtx(proc, static_cast<u64*>(obj), val);
    case UmtxOp::Wait:
        if (const auto err = parse_timeout(); err != KernelError::Ok) {
            return err;
        }
        return DoWait(proc, obj, val, ts_ptr, false);
    case UmtxOp::Wake:
        return KernUmtxWake(proc, obj, static_cast<s32>(val), false);
    case UmtxOp::MutexTrylock:
        return DoLockUmutex(proc, static_cast<Umutex*>(obj), nullptr, 1);
    case UmtxOp::MutexLock:
        if (const auto err = parse_timeout(); err != KernelError::Ok) {
            return err;
        }
        return DoLockUmutex(proc, static_cast<Umutex*>(obj), ts_ptr, 0);
    case UmtxOp::MutexUnlock:
        return DoUnlockUmutex(proc, static_cast<Umutex*>(obj));
    case UmtxOp::SetCeiling:
        return DoSetCeiling(proc, static_cast<Umutex*>(obj), static_cast<u32>(val),
                            static_cast<u32*>(uaddr1));
    case UmtxOp::CvWait:
        if (const auto err = parse_timeout(); err != KernelError::Ok) {
            return err;
        }
        return DoCvWait(proc, static_cast<Ucond*>(obj), static_cast<Umutex*>(uaddr1), ts_ptr,
                        static_cast<CvWaitFlags>(val));
    case UmtxOp::CvSignal:
        return DoCvSignal(proc, static_cast<Ucond*>(obj), false);
    case UmtxOp::CvBroadcast:
        return DoCvSignal(proc, static_cast<Ucond*>(obj), true);
    case UmtxOp::WaitUint:
    case UmtxOp::WaitUintPrivate:
        if (const auto err = parse_timeout(); err != KernelError::Ok) {
            return err;
        }
        return DoWait(proc, obj, val, ts_ptr, true);
    case UmtxOp::RwRdlock:
        if (const auto err = parse_timeout(); err != KernelError::Ok) {
            return err;
        }
        return DoRwRdlock(proc, static_cast<Urwlock*>(obj), static_cast<UrwlockFlags>(val), ts_ptr);
    case UmtxOp::RwWrlock:
        if (const auto err = parse_timeout(); err != KernelError::Ok) {
            return err;
        }
        return DoRwWrlock(proc, static_cast<Urwlock*>(obj), ts_ptr);
    case UmtxOp::RwUnlock:
        return DoRwUnlock(proc, static_cast<Urwlock*>(obj));
    case UmtxOp::WakePrivate:
        return KernUmtxWake(proc, obj, static_cast<s32>(val), true);
    case UmtxOp::MutexWait:
        if (const auto err = parse_timeout(); err != KernelError::Ok) {
            return err;
        }
        return DoLockUmutex(proc, static_cast<Umutex*>(obj), ts_ptr, 2);
    case UmtxOp::MutexWake:
        return DoWakeUmutex(proc, static_cast<Umutex*>(obj));
    case UmtxOp::SemWait:
        if (const auto err = parse_timeout(); err != KernelError::Ok) {
            return err;
        }
        return DoSemWait(proc, static_cast<Usem*>(obj), ts_ptr);
    case UmtxOp::SemWake:
        return DoSemWake(proc, static_cast<Usem*>(obj));
    case UmtxOp::NwakePrivate: {
        const s32 count = static_cast<s32>(val);
        if (count <= 0) {
            return KernelError::Ok;
        }
        auto** addrs = static_cast<void**>(obj);
        if (!addrs) {
            return KernelError::Fault;
        }
        for (s32 i = 0; i < count; ++i) {
            KernUmtxWake(proc, addrs[i], std::numeric_limits<s32>::max(), true);
        }
        return KernelError::Ok;
    }
    case UmtxOp::CvWakeTid:
        return DoCvWakeTid(proc, static_cast<Ucond*>(obj), static_cast<s32>(val));
    case UmtxOp::MutexWake2:
        return DoWake2Umutex(proc, static_cast<Umutex*>(obj), static_cast<UmutexFlags>(val));
    default:
        LOG_WARNING(Core, "Unsupported op {}", u32(op));
        return KernelError::Inval;
    }
}

} // namespace Core
