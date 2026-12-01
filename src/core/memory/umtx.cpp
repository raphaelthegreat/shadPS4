// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include <array>
#include <atomic>
#include <chrono>
#include <cstring>
#include <limits>

#include "common/logging/log.h"
#include "core/memory/dynlib.h"
#include "core/memory/thr.h"
#include "core/memory/umtx.h"
#include "core/memory/mutex.h"
#include "core/memory/queue.h"
#include "core/memory/sleepqueue.h"
#include "core/memory/syscalls.h"

namespace Core {

struct UmtxKey {
    uintptr_t a{};
    uintptr_t b{};
    u32 type{};
    u32 hash{};
    bool shared{false};
};

struct UmtxqQueue;

// Per-thread waiter node matching FreeBSD / kernel.c struct umtx_q (td->td_umtxq)
struct UmtxQ : TailqEntry<UmtxQ> {
    UmtxKey uq_key{};
    u32 uq_flags{0};
    s32 uq_inherited_pri{0x3ff};
    KThread* uq_thread{nullptr};
    UmtxqQueue* uq_spare_queue{nullptr};
    UmtxqQueue* uq_cur_queue{nullptr};
};

// Per-key wait queue matching FreeBSD / kernel.c struct umtxq_queue
struct UmtxqQueue : ListEntry<UmtxqQueue> {
    Tailq<UmtxQ> head;
    UmtxKey key{};
    s32 length{0};
};

using UmtxqList = List<UmtxqQueue>;

namespace {

constexpr size_t UmtxChains = 512; // FreeBSD UMTX_CHAINS (power of 2)
constexpr u32 UmtxGoldenRatioPrime = 0x9e370001u; // -0x61c8ffff in kernel.c:473382
constexpr u32 UmtxShifts = 23;                    // >> 0x17 in kernel.c:473382
constexpr s32 UmtxBusySpins = 200;                // count = -200 in kernel.c

// Queue indices in umtxq_chain::uc_queue[2]
constexpr s32 UmtxSharedQueue = 0;
constexpr s32 UmtxExclusiveQueue = 1;

// uq_flags bits
constexpr u32 UqfUmtxq = 0x0001u;

// Key types matching kernel.c umtx_key_get
constexpr u32 TypeSimpleWait = 0;
constexpr u32 TypeCv = 1;
constexpr u32 TypeSem = 2;
constexpr u32 TypeUmtx = 3;
constexpr u32 TypeSimpleMutex = 4;
constexpr u32 TypePiMutex = 5;
constexpr u32 TypePpMutex = 6;
constexpr u32 TypeRwlock = 7;

// umutex flags & owner bits (kernel.c kern_umtx.c)
constexpr u32 UmutexUnowned = 0x0;
constexpr u32 UmutexDestroyed = 0x40000000u;
constexpr u32 UmutexContested = 0x80000000u;

constexpr u32 UmutexErrorCheck = 0x02u;
constexpr u32 UmutexPrioInherit = 0x04u;
constexpr u32 UmutexPrioProtect = 0x08u;
constexpr u32 UmutexHandoff = 0x80u; // Sony custom FIFO ownership handoff bit

// urwlock state bits
constexpr u32 UrwlockWriteOwner = 0x80000000u;
constexpr u32 UrwlockWriteWaiters = 0x40000000u;
constexpr u32 UrwlockReadWaiters = 0x20000000u;
constexpr u32 UrwlockMaxReaders = 0x1fffffffu;
constexpr u32 UrwlockPreferReader = 0x02u;

// ucond wait flags
constexpr u64 CvWaitCheckUnparking = 0x01ULL;
constexpr u64 CvWaitAbsTime = 0x02ULL;
constexpr u64 CvWaitClockId = 0x04ULL;

// umtx_op codes (0x00..0x17, matching kernel.c sys__umtx_op)
constexpr s32 UmtxOpLock = 0;
constexpr s32 UmtxOpUnlock = 1;
constexpr s32 UmtxOpWait = 2;
constexpr s32 UmtxOpWake = 3;
constexpr s32 UmtxOpMutexTrylock = 4;
constexpr s32 UmtxOpMutexLock = 5;
constexpr s32 UmtxOpMutexUnlock = 6;
constexpr s32 UmtxOpSetCeiling = 7;
constexpr s32 UmtxOpCvWait = 8;
constexpr s32 UmtxOpCvSignal = 9;
constexpr s32 UmtxOpCvBroadcast = 10;
constexpr s32 UmtxOpWaitUint = 11;
constexpr s32 UmtxOpRwRdlock = 12;
constexpr s32 UmtxOpRwWrlock = 13;
constexpr s32 UmtxOpRwUnlock = 14;
constexpr s32 UmtxOpWaitUintPrivate = 15;
constexpr s32 UmtxOpWakePrivate = 16;
constexpr s32 UmtxOpMutexWait = 17;
constexpr s32 UmtxOpMutexWake = 18;
constexpr s32 UmtxOpSemWait = 19;
constexpr s32 UmtxOpSemWake = 20;
constexpr s32 UmtxOpNwakePrivate = 21;
constexpr s32 UmtxOpCvWakeTid = 22;   // Sony custom 0x16
constexpr s32 UmtxOpMutexWake2 = 23;  // Sony custom 0x17

struct Umutex {
    u32 m_owner;
    u32 m_flags;
    u32 m_ceilings[2];
    u32 m_spare[4];
};
static_assert(sizeof(Umutex) == 32);

struct Ucond {
    u32 c_has_waiters;
    u32 c_flags;
    u32 c_clockid;
    u32 c_spare[1];
};
static_assert(sizeof(Ucond) == 16);

struct Urwlock {
    u32 rw_state;
    u32 rw_flags;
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

// Bucketed chain matching FreeBSD / kernel.c struct umtxq_chain
struct UmtxqChain {
    Mtx uc_lock{};
    UmtxqList uc_queue[2];
    UmtxqList uc_spare_queue;
    std::atomic<s32> uc_busy{0};
    s32 uc_waiters{0};

    UmtxqChain() {
        MtxInit(&uc_lock, "umtxql", nullptr, MtxDef);
    }

    ~UmtxqChain() {
        MtxDestroy(&uc_lock);
    }
};

// Matches kernel.c umtx_key_get (0xffffffff8224d390)
UmtxKey UmtxKeyGet(Proc& proc, const void* addr, u32 type) {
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

// Matches kernel.c umtxq_getchain (0xffffffff8224d600):
// type <= TypeSem uses chains[1] (+0xa000), mutex/rwlock types use chains[0].
UmtxqChain* UmtxqGetChain(const UmtxKey& key) {
    static std::array<std::array<UmtxqChain, UmtxChains>, 2> chains;
    const size_t table = key.type <= TypeSem ? 1 : 0;
    return &chains[table][key.hash];
}

void UmtxqLock(const UmtxKey& key) {
    MtxLock(&UmtxqGetChain(key)->uc_lock);
}

void UmtxqUnlock(const UmtxKey& key) {
    MtxUnlock(&UmtxqGetChain(key)->uc_lock);
}

// Matches kernel.c umtxq_busy (spin 200 iterations unlocked, then _sleep "umtxqb")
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

// Matches kernel.c umtxq_unbusy (clears uc_busy, wakeup_one if uc_waiters != 0)
void UmtxqUnbusy(const UmtxKey& key) {
    UmtxqChain* uc = UmtxqGetChain(key);
    uc->uc_busy.store(0, std::memory_order_release);
    if (uc->uc_waiters != 0) {
        SleepqLock(uc);
        SleepqSignal(uc, SleepqSleep, 0, 0);
        SleepqRelease(uc);
    }
}

// Matches kernel.c umtxq_queue_lookup (caller holds uc_lock)
UmtxqQueue* UmtxqQueueLookup(const UmtxKey& key, s32 q) {
    UmtxqChain* uc = UmtxqGetChain(key);
    for (UmtxqQueue& uh : uc->uc_queue[q]) {
        if (UmtxKeyMatch(uh.key, key)) {
            return &uh;
        }
    }
    return nullptr;
}

// Matches kernel.c umtxq_insert_queue (caller holds uc_lock)
void UmtxqInsertQueue(UmtxQ* uq, s32 q) {
    UmtxqChain* uc = UmtxqGetChain(uq->uq_key);
    UmtxqQueue* uh = UmtxqQueueLookup(uq->uq_key, q);
    if (uh != nullptr) {
        uc->uc_spare_queue.push_front(*uq->uq_spare_queue);
    } else {
        uh = uq->uq_spare_queue;
        uh->key = uq->uq_key;
        uc->uc_queue[q].push_front(*uh);
    }
    uq->uq_spare_queue = nullptr;

    uh->head.push_back(*uq);
    ++uh->length;
    uq->uq_flags |= UqfUmtxq;
    uq->uq_cur_queue = uh;
}

void UmtxqInsert(UmtxQ* uq) {
    UmtxqInsertQueue(uq, UmtxSharedQueue);
}

// Matches kernel.c umtxq_remove (0xffffffff8224ebc0, caller holds uc_lock)
void UmtxqRemove(UmtxQ* uq) {
    if ((uq->uq_flags & UqfUmtxq) == 0) {
        return;
    }
    UmtxqChain* uc = UmtxqGetChain(uq->uq_key);
    UmtxqQueue* uh = uq->uq_cur_queue;
    uh->head.remove(*uq);
    --uh->length;
    uq->uq_flags &= ~UqfUmtxq;
    if (uh->head.empty()) {
        UmtxqList::remove(*uh);
    } else {
        uh = uc->uc_spare_queue.front();
        UmtxqList::remove(*uh);
    }
    uq->uq_spare_queue = uh;
    uq->uq_cur_queue = nullptr;
}

// Wakes a popped waiter while holding uc_lock (lock order: uc_lock (MtxDef) -> sleepq sc_lock (MtxSpin)).
void UmtxqWakeWaiterLocked(UmtxQ& uq) {
    SleepqLock(&uq);
    SleepqBroadcast(&uq, SleepqSleep, 0, 0);
    SleepqRelease(&uq);
}

// Matches kernel.c umtxq_count (caller holds uc_lock)
s32 UmtxqCount(const UmtxKey& key) {
    UmtxqQueue* uh = UmtxqQueueLookup(key, UmtxSharedQueue);
    return uh != nullptr ? uh->length : 0;
}

UmtxQ* UmtxqFirst(const UmtxKey& key, s32 q = UmtxSharedQueue) {
    UmtxqQueue* uh = UmtxqQueueLookup(key, q);
    return uh != nullptr ? uh->head.front() : nullptr;
}

// Matches kernel.c umtxq_signal_queue (caller holds uc_lock)
s32 UmtxqSignalQueue(const UmtxKey& key, s32 n_wake, s32 q) {
    UmtxqQueue* uh = UmtxqQueueLookup(key, q);
    if (uh == nullptr) {
        return 0;
    }
    s32 woken = 0;
    while (woken < n_wake) {
        UmtxQ* uq = uh->head.front();
        if (uq == nullptr) {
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
    return UmtxqSignalQueue(key, n_wake, UmtxSharedQueue);
}

bool UmtxqSignalByTid(const UmtxKey& key, s32 tid, s32 q = UmtxSharedQueue) {
    UmtxqQueue* uh = UmtxqQueueLookup(key, q);
    if (uh == nullptr) {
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

u32 AtomicLoad32(const u32* ptr) {
    return std::atomic_ref<u32>(*const_cast<u32*>(ptr)).load(std::memory_order_seq_cst);
}

void AtomicStore32(u32* ptr, u32 val) {
    std::atomic_ref<u32>(*ptr).store(val, std::memory_order_seq_cst);
}

u32 AtomicCas32(u32* ptr, u32 expected, u32 desired) {
    std::atomic_ref<u32>(*ptr).compare_exchange_strong(expected, desired,
                                                       std::memory_order_seq_cst);
    return expected;
}

u64 AtomicLoad64(const u64* ptr) {
    return std::atomic_ref<u64>(*const_cast<u64*>(ptr)).load(std::memory_order_seq_cst);
}

u64 AtomicCas64(u64* ptr, u64 expected, u64 desired) {
    std::atomic_ref<u64>(*ptr).compare_exchange_strong(expected, desired,
                                                       std::memory_order_seq_cst);
    return expected;
}

KernelError CopyTimespec(const void* uaddr, KernelTimespec& out) {
    std::memcpy(&out, uaddr, sizeof(out));
    if (out.tv_nsec < 0 || out.tv_nsec >= 1000000000LL) {
        return KernelError::Inval;
    }
    return KernelError::Ok;
}

using SteadyClock = std::chrono::steady_clock;
using SteadyTimePoint = SteadyClock::time_point;

// Clamp a (sec, nsec) duration to a safe nanoseconds value that will not overflow
// signed 64-bit nanoseconds or steady_clock::now() + dur.
constexpr s64 MaxSafeSleepSec = 365LL * 24 * 3600; // 1 year

std::chrono::nanoseconds ClampDuration(s64 sec, s64 nsec) {
    if (sec < 0 || (sec == 0 && nsec <= 0)) {
        return std::chrono::nanoseconds{0};
    }
    if (sec >= MaxSafeSleepSec) {
        return std::chrono::seconds{MaxSafeSleepSec};
    }
    return std::chrono::seconds{sec} + std::chrono::nanoseconds{nsec};
}

// Compute a single steady_clock deadline for relative-timeout retry loops
// (matches kernel.c getnanouptime() + ts before the retry loop).
bool MakeRelativeDeadline(const KernelTimespec* ts, SteadyTimePoint& deadline) {
    if (ts == nullptr) {
        return false;
    }
    deadline = SteadyClock::now() + ClampDuration(ts->tv_sec, ts->tv_nsec);
    return true;
}

// Matches kernel.c umtxq_sleep: interruptible sleep via Core::Sleepq on uq (PCATCH / 0x1000).
// Lock order: uc_lock (MtxDef) -> sleepq sc_lock (MtxSpin).
// Caller MUST hold uc_lock on entry; returns with uc_lock STILL HELD.
KernelError UmtxqSleepDeadlineLocked(UmtxQ* uq, const char* wmesg, bool has_deadline,
                                     SteadyTimePoint deadline) {
    UmtxqChain* uc = UmtxqGetChain(uq->uq_key);
    if (!has_deadline) {
        while ((uq->uq_flags & UqfUmtxq) != 0) {
            SleepqLock(uq);
            SleepqAdd(uq, &uc->uc_lock, wmesg, SleepqSleep | SleepqInterruptible, 0);
            MtxUnlock(&uc->uc_lock);
            const KernelError res = SleepqWaitSig(uq, 0);
            MtxLock(&uc->uc_lock);
            if ((uq->uq_flags & UqfUmtxq) == 0) {
                return KernelError::Ok;
            }
            if (res == KernelError::Intr || res == KernelError::Restart) {
                return res;
            }
        }
        return KernelError::Ok;
    }

    while ((uq->uq_flags & UqfUmtxq) != 0) {
        const auto now = SteadyClock::now();
        if (deadline <= now) {
            return KernelError::TimedOut;
        }
        const u64 wait_ns = static_cast<u64>(
            std::chrono::duration_cast<std::chrono::nanoseconds>(deadline - now).count());
        SleepqLock(uq);
        SleepqAdd(uq, &uc->uc_lock, wmesg, SleepqSleep | SleepqInterruptible, 0);
        SleepqSetTimeoutNs(uq, wait_ns);
        MtxUnlock(&uc->uc_lock);

        const KernelError res = SleepqTimedwaitSig(uq, 0);
        MtxLock(&uc->uc_lock);
        if ((uq->uq_flags & UqfUmtxq) == 0) {
            return KernelError::Ok;
        }
        if (res == KernelError::WouldBlock) {
            return KernelError::TimedOut;
        }
        if (res == KernelError::Intr || res == KernelError::Restart) {
            return res;
        }
    }
    return KernelError::Ok;
}

KernelError UmtxqSleepLocked(UmtxQ* uq, const char* wmesg, const KernelTimespec* ts,
                             bool abs_time = false, u32 clock_id = 0, bool use_clock = false) {
    if (ts == nullptr) {
        return UmtxqSleepDeadlineLocked(uq, wmesg, false, SteadyTimePoint{});
    }

    if (!abs_time && !use_clock) {
        SteadyTimePoint deadline{};
        MakeRelativeDeadline(ts, deadline);
        return UmtxqSleepDeadlineLocked(uq, wmesg, true, deadline);
    }

    s64 target_sec = ts->tv_sec;
    s64 target_nsec = ts->tv_nsec;
    if (!abs_time) {
        s64 start_sec = 0;
        s64 start_nsec = 0;
        if (KernClockGettime(static_cast<s32>(clock_id), start_sec, start_nsec) !=
            KernelError::Ok) {
            return KernelError::TimedOut;
        }
        target_sec += start_sec;
        target_nsec += start_nsec;
        if (target_nsec >= 1000000000LL) {
            ++target_sec;
            target_nsec -= 1000000000LL;
        }
    }

    UmtxqChain* uc = UmtxqGetChain(uq->uq_key);
    KernelError out_err = KernelError::TimedOut;
    while ((uq->uq_flags & UqfUmtxq) != 0) {
        s64 now_sec = 0;
        s64 now_nsec = 0;
        if (KernClockGettime(static_cast<s32>(clock_id), now_sec, now_nsec) != KernelError::Ok) {
            break;
        }
        s64 diff_sec = target_sec - now_sec;
        s64 diff_nsec = target_nsec - now_nsec;
        if (diff_nsec < 0) {
            --diff_sec;
            diff_nsec += 1000000000LL;
        }
        if (diff_sec < 0 || (diff_sec == 0 && diff_nsec <= 0)) {
            break;
        }
        const bool clamped = diff_sec >= MaxSafeSleepSec;
        const u64 wait_ns = static_cast<u64>(ClampDuration(diff_sec, diff_nsec).count());
        SleepqLock(uq);
        SleepqAdd(uq, &uc->uc_lock, wmesg, SleepqSleep | SleepqInterruptible, 0);
        SleepqSetTimeoutNs(uq, wait_ns);
        MtxUnlock(&uc->uc_lock);

        const KernelError res = SleepqTimedwaitSig(uq, 0);
        MtxLock(&uc->uc_lock);
        if ((uq->uq_flags & UqfUmtxq) == 0) {
            return KernelError::Ok;
        }
        if (res == KernelError::Intr || res == KernelError::Restart) {
            out_err = res;
            break;
        }
        if (res == KernelError::WouldBlock && !clamped) {
            out_err = KernelError::TimedOut;
            break;
        }
    }
    if ((uq->uq_flags & UqfUmtxq) != 0) {
        return out_err;
    }
    return KernelError::Ok;
}

// Matches kernel.c sys__umtx_op signal return mapping:
// Untimed lock ops restart on signals (EINTR -> ERESTART); timed lock ops return EINTR (ERESTART -> EINTR).
KernelError MapLockSignalError(KernelError err, bool has_timeout) {
    if (!has_timeout && err == KernelError::Intr) {
        return KernelError::Restart;
    }
    if (has_timeout && err == KernelError::Restart) {
        return KernelError::Intr;
    }
    return err;
}

// Matches kernel.c do_wait (ops 2, 11, 15)
KernelError DoWait(Proc& proc, void* addr, u64 val, const KernelTimespec* ts, bool compat32) {
    if (addr == nullptr) {
        return KernelError::Fault;
    }
    KThread& td = CurThread(proc);
    UmtxQ* uq = td.td_umtxq;
    uq->uq_key = UmtxKeyGet(proc, addr, TypeSimpleWait);

    UmtxqLock(uq->uq_key);
    UmtxqInsert(uq);
    UmtxqUnlock(uq->uq_key);

    const bool matches = compat32
                             ? (static_cast<u64>(AtomicLoad32(static_cast<u32*>(addr))) == val)
                             : (AtomicLoad64(static_cast<u64*>(addr)) == val);

    UmtxqLock(uq->uq_key);
    KernelError err = KernelError::Ok;
    if (matches) {
        err = UmtxqSleepLocked(uq, "uwait", ts);
        if ((uq->uq_flags & UqfUmtxq) != 0) {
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

// Matches kernel.c _do_lock_umtx (op 0)
KernelError DoLockUmtx(Proc& proc, u64* addr, u64 id, const KernelTimespec* ts) {
    if (addr == nullptr) {
        return KernelError::Fault;
    }
    constexpr u64 UmtxContested = 0x8000000000000000ULL;
    KThread& td = CurThread(proc);
    UmtxQ* uq = td.td_umtxq;
    uq->uq_key = UmtxKeyGet(proc, addr, TypeUmtx);
    SteadyTimePoint deadline{};
    const bool has_deadline = MakeRelativeDeadline(ts, deadline);
    KernelError err = KernelError::Ok;

    for (;;) {
        const u64 owner = AtomicCas64(addr, 0, id);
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
        if ((uq->uq_flags & UqfUmtxq) != 0) {
            UmtxqRemove(uq);
        }
        UmtxqUnlock(uq->uq_key);
    }
}

// Matches kernel.c do_unlock_umtx (op 1)
KernelError DoUnlockUmtx(Proc& proc, u64* addr, u64 id) {
    if (addr == nullptr) {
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
        owner = AtomicCas64(addr, initial, 0);
        if (owner == initial) {
            return KernelError::Ok;
        }
    }

    const UmtxKey key = UmtxKeyGet(proc, addr, TypeUmtx);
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

bool TryMutexKeyType(u32 flags, u32& out_type) {
    switch (flags & (UmutexPrioInherit | UmutexPrioProtect)) {
    case 0:
        out_type = TypeSimpleMutex;
        return true;
    case UmutexPrioInherit:
        out_type = TypePiMutex;
        return true;
    case UmutexPrioProtect:
        out_type = TypePpMutex;
        return true;
    default:
        return false;
    }
}

// Matches kernel.c do_lock_umutex (ops 4=trylock, 5=lock, 17=wait)
KernelError DoLockUmutex(Proc& proc, Umutex* m, const KernelTimespec* ts, s32 mode) {
    if (m == nullptr) {
        return KernelError::Fault;
    }
    const u32 flags = AtomicLoad32(&m->m_flags);
    u32 key_type = TypeSimpleMutex;
    if (!TryMutexKeyType(flags, key_type)) {
        return KernelError::Inval;
    }
    const bool is_pp = key_type == TypePpMutex;
    KThread& td = CurThread(proc);
    UmtxQ* uq = td.td_umtxq;
    const u32 tid = static_cast<u32>(td.td_tid);
    const u32 desired_tid = is_pp ? (tid | UmutexContested) : tid;
    uq->uq_key = UmtxKeyGet(proc, m, key_type);
    SteadyTimePoint deadline{};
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
            // UMTX_OP_MUTEX_WAIT: return immediately if unowned
            if (owner_tid == UmutexUnowned) {
                return KernelError::Ok;
            }
        } else {
            owner = AtomicCas32(&m->m_owner, UmutexUnowned, desired_tid);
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

        if (owner_tid == tid && (flags & UmutexErrorCheck) != 0) {
            return KernelError::DeadLk;
        }
        if (mode == 1) {
            return KernelError::Busy;
        }
        if (err != KernelError::Ok) {
            // Matches kernel.c:479416: untimed UMTX_OP_MUTEX_WAIT (mode == 2) preserves EINTR.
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

        const char* wmesg =
            key_type == TypePiMutex ? "umtxpi" : (is_pp ? "umtxpp" : "umtxn");
        err = UmtxqSleepDeadlineLocked(uq, wmesg, has_deadline, deadline);
        if ((uq->uq_flags & UqfUmtxq) != 0) {
            UmtxqRemove(uq);
        }
        UmtxqUnlock(uq->uq_key);
    }
}

// Matches kernel.c do_unlock_umutex (op 6)
KernelError DoUnlockUmutex(Proc& proc, Umutex* m) {
    if (m == nullptr) {
        return KernelError::Fault;
    }
    const u32 flags = AtomicLoad32(&m->m_flags);
    u32 key_type = TypeSimpleMutex;
    if (!TryMutexKeyType(flags, key_type)) {
        return KernelError::Inval;
    }
    const bool is_pp = key_type == TypePpMutex;
    if (is_pp) {
        const u32 rceiling = AtomicLoad32(&m->m_ceilings[1]);
        if (rceiling != 0xffffffffu && rceiling > 767u) {
            return KernelError::Inval;
        }
    }
    const u32 tid = static_cast<u32>(CurThread(proc).td_tid);

    const u32 initial = AtomicLoad32(&m->m_owner);
    if (initial == UmutexDestroyed) {
        return KernelError::Inval;
    }
    if ((initial & ~UmutexContested) != tid) {
        return KernelError::Perm;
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
    if ((flags & UmutexHandoff) != 0) {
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

// Matches kernel.c UMTX_OP_MUTEX_WAKE (op 0x12, 0xffffffff82250be0)
KernelError DoWakeUmutex(Proc& proc, Umutex* m) {
    if (m == nullptr) {
        return KernelError::Fault;
    }
    const u32 cur_owner = AtomicLoad32(&m->m_owner);
    if ((cur_owner & ~UmutexContested) != UmutexUnowned) {
        return KernelError::Ok;
    }
    const u32 flags = AtomicLoad32(&m->m_flags);

    const UmtxKey key = UmtxKeyGet(proc, m, TypeSimpleMutex);
    UmtxqLock(key);
    UmtxqBusy(key);

    const s32 count = UmtxqCount(key);
    if ((flags & UmutexHandoff) != 0) {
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

// Matches kernel.c Sony UMTX_OP_MUTEX_WAKE2 (op 0x17, 0xffffffff82251c80)
KernelError DoWake2Umutex(Proc& proc, Umutex* m, u32 flags) {
    if (m == nullptr) {
        return KernelError::Fault;
    }
    u32 key_type = TypeSimpleMutex;
    switch (flags & (UmutexPrioInherit | UmutexPrioProtect)) {
    case 0:
        key_type = TypeSimpleMutex;
        break;
    case UmutexPrioInherit:
        key_type = TypePiMutex;
        break;
    case UmutexPrioProtect:
        key_type = TypePpMutex;
        break;
    default:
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

    const bool handoff = (flags & UmutexHandoff) != 0;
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

// Matches kernel.c UMTX_OP_CV_WAIT (op 8)
KernelError DoCvWait(Proc& proc, Ucond* cv, Umutex* m, const KernelTimespec* ts, u64 wflags) {
    if (cv == nullptr || m == nullptr) {
        return KernelError::Fault;
    }
    const bool abs_time = (wflags & CvWaitAbsTime) != 0;
    u32 clock_id = 0;
    if ((wflags & CvWaitClockId) != 0) {
        clock_id = AtomicLoad32(&cv->c_clockid);
        if (clock_id > 13 /* CLOCK_SECOND */) {
            return KernelError::Inval;
        }
    } else if (!abs_time) {
        clock_id = 15; // CLOCK_PROCTIME
    }

    KThread& td = CurThread(proc);
    UmtxQ* uq = td.td_umtxq;
    uq->uq_key = UmtxKeyGet(proc, cv, TypeCv);

    UmtxqLock(uq->uq_key);
    UmtxqBusy(uq->uq_key);
    UmtxqInsert(uq);
    UmtxqUnlock(uq->uq_key);

    if (AtomicLoad32(&cv->c_has_waiters) == 0) {
        AtomicStore32(&cv->c_has_waiters, 1);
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
    if ((uq->uq_flags & UqfUmtxq) != 0) {
        UmtxqBusy(uq->uq_key);
        if ((uq->uq_flags & UqfUmtxq) != 0) {
            const s32 oldlen = uq->uq_cur_queue->length;
            UmtxqRemove(uq);
            if (oldlen == 1) {
                UmtxqUnlock(uq->uq_key);
                AtomicStore32(&cv->c_has_waiters, 0);
                UmtxqLock(uq->uq_key);
            }
        }
        UmtxqUnbusy(uq->uq_key);
        result = (err == KernelError::Restart) ? KernelError::Intr : err;
    }
    UmtxqUnlock(uq->uq_key);
    return result;
}

// Matches kernel.c UMTX_OP_CV_SIGNAL (op 9) and UMTX_OP_CV_BROADCAST (op 10)
KernelError DoCvSignal(Proc& proc, Ucond* cv, bool broadcast) {
    if (cv == nullptr) {
        return KernelError::Fault;
    }
    const UmtxKey key = UmtxKeyGet(proc, cv, TypeCv);
    UmtxqLock(key);
    UmtxqBusy(key);
    if (broadcast) {
        UmtxqSignal(key, std::numeric_limits<s32>::max());
        UmtxqUnlock(key);
        AtomicStore32(&cv->c_has_waiters, 0);
        UmtxqLock(key);
    } else {
        const s32 count = UmtxqCount(key);
        const s32 nwake = UmtxqSignal(key, 1);
        if (count <= nwake) {
            UmtxqUnlock(key);
            AtomicStore32(&cv->c_has_waiters, 0);
            UmtxqLock(key);
        }
    }
    UmtxqUnbusy(key);
    UmtxqUnlock(key);
    return KernelError::Ok;
}

// Matches kernel.c Sony custom op 0x16 (UMTX_OP_CV_WAKE_TID)
KernelError DoCvWakeTid(Proc& proc, Ucond* cv, s32 target_tid) {
    if (cv == nullptr) {
        return KernelError::Fault;
    }
    const UmtxKey key = UmtxKeyGet(proc, cv, TypeCv);
    UmtxqLock(key);
    UmtxqBusy(key);
    const s32 total = UmtxqCount(key);
    const bool found = UmtxqSignalByTid(key, target_tid);
    if (found && total == 1) {
        UmtxqUnlock(key);
        AtomicStore32(&cv->c_has_waiters, 0);
        UmtxqLock(key);
    }
    UmtxqUnbusy(key);
    UmtxqUnlock(key);
    return found ? KernelError::Ok : KernelError::Perm;
}

// Matches kernel.c do_rw_rdlock (op 12)
KernelError DoRwRdlock(Proc& proc, Urwlock* rw, u64 fflags, const KernelTimespec* ts) {
    if (rw == nullptr) {
        return KernelError::Fault;
    }
    const u32 flags = AtomicLoad32(&rw->rw_flags);
    const u32 wrflags = (((flags | static_cast<u32>(fflags)) & UrwlockPreferReader) != 0)
                            ? UrwlockWriteOwner
                            : (UrwlockWriteOwner | UrwlockWriteWaiters);
    KThread& td = CurThread(proc);
    UmtxQ* uq = td.td_umtxq;
    uq->uq_key = UmtxKeyGet(proc, rw, TypeRwlock);
    SteadyTimePoint deadline{};
    const bool has_deadline = MakeRelativeDeadline(ts, deadline);
    KernelError err = KernelError::Ok;

    for (;;) {
        u32 state = AtomicLoad32(&rw->rw_state);
        while ((state & wrflags) == 0) {
            if ((state & UrwlockMaxReaders) == UrwlockMaxReaders) {
                return KernelError::Again;
            }
            const u32 old = AtomicCas32(&rw->rw_state, state, state + 1);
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
        while ((state & wrflags) != 0 && (state & UrwlockReadWaiters) == 0) {
            const u32 old = AtomicCas32(&rw->rw_state, state, state | UrwlockReadWaiters);
            if (old == state) {
                state |= UrwlockReadWaiters;
                break;
            }
            state = old;
        }
        if ((state & wrflags) == 0) {
            UmtxqLock(uq->uq_key);
            UmtxqUnbusy(uq->uq_key);
            UmtxqUnlock(uq->uq_key);
            continue;
        }
        AtomicStore32(&rw->rw_blocked_readers, AtomicLoad32(&rw->rw_blocked_readers) + 1);

        do {
            UmtxqLock(uq->uq_key);
            UmtxqInsertQueue(uq, UmtxSharedQueue);
            UmtxqUnbusy(uq->uq_key);

            err = UmtxqSleepDeadlineLocked(uq, "urdlck", has_deadline, deadline);

            UmtxqBusy(uq->uq_key);
            UmtxqRemove(uq);
            UmtxqUnlock(uq->uq_key);

            if (err != KernelError::Ok) {
                break;
            }
            state = AtomicLoad32(&rw->rw_state);
        } while ((state & wrflags) != 0);

        const u32 blocked = AtomicLoad32(&rw->rw_blocked_readers);
        AtomicStore32(&rw->rw_blocked_readers, blocked > 0 ? blocked - 1 : 0);
        if (blocked == 1) {
            u32 cur = AtomicLoad32(&rw->rw_state);
            for (;;) {
                const u32 old = AtomicCas32(&rw->rw_state, cur, cur & ~UrwlockReadWaiters);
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

// Matches kernel.c do_rw_wrlock (op 13)
KernelError DoRwWrlock(Proc& proc, Urwlock* rw, const KernelTimespec* ts) {
    if (rw == nullptr) {
        return KernelError::Fault;
    }
    KThread& td = CurThread(proc);
    UmtxQ* uq = td.td_umtxq;
    uq->uq_key = UmtxKeyGet(proc, rw, TypeRwlock);
    SteadyTimePoint deadline{};
    const bool has_deadline = MakeRelativeDeadline(ts, deadline);
    KernelError err = KernelError::Ok;
    u32 blocked_readers = 0;

    for (;;) {
        u32 state = AtomicLoad32(&rw->rw_state);
        while ((state & (UrwlockWriteOwner | UrwlockMaxReaders)) == 0) {
            const u32 old = AtomicCas32(&rw->rw_state, state, state | UrwlockWriteOwner);
            if (old == state) {
                return KernelError::Ok;
            }
            state = old;
        }
        if (err != KernelError::Ok) {
            if (blocked_readers != 0 &&
                (state & (UrwlockWriteOwner | UrwlockWriteWaiters)) == 0) {
                UmtxqLock(uq->uq_key);
                UmtxqBusy(uq->uq_key);
                UmtxqSignalQueue(uq->uq_key, std::numeric_limits<s32>::max(), UmtxSharedQueue);
                UmtxqUnbusy(uq->uq_key);
                UmtxqUnlock(uq->uq_key);
            }
            return (has_deadline && err == KernelError::Restart) ? KernelError::Intr : err;
        }

        UmtxqLock(uq->uq_key);
        UmtxqBusy(uq->uq_key);
        UmtxqUnlock(uq->uq_key);

        state = AtomicLoad32(&rw->rw_state);
        while ((state & (UrwlockWriteOwner | UrwlockMaxReaders)) != 0 &&
               (state & UrwlockWriteWaiters) == 0) {
            const u32 old = AtomicCas32(&rw->rw_state, state, state | UrwlockWriteWaiters);
            if (old == state) {
                state |= UrwlockWriteWaiters;
                break;
            }
            state = old;
        }
        if ((state & (UrwlockWriteOwner | UrwlockMaxReaders)) == 0) {
            UmtxqLock(uq->uq_key);
            UmtxqUnbusy(uq->uq_key);
            UmtxqUnlock(uq->uq_key);
            continue;
        }
        AtomicStore32(&rw->rw_blocked_writers, AtomicLoad32(&rw->rw_blocked_writers) + 1);

        while ((state & (UrwlockWriteOwner | UrwlockMaxReaders)) != 0) {
            UmtxqLock(uq->uq_key);
            UmtxqInsertQueue(uq, UmtxExclusiveQueue);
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
            u32 cur = AtomicLoad32(&rw->rw_state);
            for (;;) {
                const u32 old = AtomicCas32(&rw->rw_state, cur, cur & ~UrwlockWriteWaiters);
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

// Matches kernel.c do_rw_unlock (op 14)
KernelError DoRwUnlock(Proc& proc, Urwlock* rw) {
    if (rw == nullptr) {
        return KernelError::Fault;
    }
    const u32 flags = AtomicLoad32(&rw->rw_flags);
    const UmtxKey key = UmtxKeyGet(proc, rw, TypeRwlock);

    u32 state = AtomicLoad32(&rw->rw_state);
    if ((state & UrwlockWriteOwner) != 0) {
        for (;;) {
            if ((state & UrwlockWriteOwner) == 0) {
                return KernelError::Perm;
            }
            const u32 old = AtomicCas32(&rw->rw_state, state, state & ~UrwlockWriteOwner);
            if (old == state) {
                break;
            }
            state = old;
        }
    } else {
        for (;;) {
            if ((state & UrwlockMaxReaders) == 0) {
                return KernelError::Perm;
            }
            const u32 old = AtomicCas32(&rw->rw_state, state, state - 1);
            if (old == state) {
                break;
            }
            state = old;
        }
    }

    s32 wake_q = UmtxSharedQueue;
    s32 wake_count = 0;
    if ((flags & UrwlockPreferReader) != 0) {
        if ((state & UrwlockReadWaiters) != 0) {
            wake_q = UmtxSharedQueue;
            wake_count = std::numeric_limits<s32>::max();
        } else if ((state & UrwlockWriteWaiters) != 0) {
            wake_q = UmtxExclusiveQueue;
            wake_count = 1;
        }
    } else {
        if ((state & UrwlockWriteWaiters) != 0) {
            wake_q = UmtxExclusiveQueue;
            wake_count = 1;
        } else if ((state & UrwlockReadWaiters) != 0) {
            wake_q = UmtxSharedQueue;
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

// Matches kernel.c __umtx_op_sem_wait (op 19, 0xffffffff82251130)
KernelError DoSemWait(Proc& proc, Usem* sem, const KernelTimespec* ts) {
    if (sem == nullptr) {
        return KernelError::Fault;
    }
    KThread& td = CurThread(proc);
    UmtxQ* uq = td.td_umtxq;
    uq->uq_key = UmtxKeyGet(proc, sem, TypeSem);

    UmtxqLock(uq->uq_key);
    UmtxqBusy(uq->uq_key);
    UmtxqInsert(uq);
    UmtxqUnlock(uq->uq_key);

    AtomicCas32(&sem->has_waiters, 0, 1);
    const u32 count = AtomicLoad32(&sem->count);

    UmtxqLock(uq->uq_key);
    UmtxqUnbusy(uq->uq_key);
    KernelError err = KernelError::Ok;
    if (count == 0) {
        err = UmtxqSleepLocked(uq, "usem", ts);
        if ((uq->uq_flags & UqfUmtxq) != 0) {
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

// Matches kernel.c __umtx_op_sem_wake (op 20, 0xffffffff822515c0)
KernelError DoSemWake(Proc& proc, Usem* sem) {
    if (sem == nullptr) {
        return KernelError::Fault;
    }
    const UmtxKey key = UmtxKeyGet(proc, sem, TypeSem);
    UmtxqLock(key);
    UmtxqBusy(key);

    const s32 count = UmtxqCount(key);
    if (count > 0) {
        if (count == 1) {
            UmtxqUnlock(key);
            AtomicStore32(&sem->has_waiters, 0);
            UmtxqLock(key);
        }
        UmtxqSignal(key, 1);
    }
    UmtxqUnbusy(key);
    UmtxqUnlock(key);
    return KernelError::Ok;
}

} // namespace

// Matches kernel.c umtx_thread_init (0xffffffff8224e680)
void UmtxThreadInit(KThread& td) {
    auto* uq = new UmtxQ();
    uq->uq_spare_queue = new UmtxqQueue();
    uq->uq_inherited_pri = 0x3ff;
    uq->uq_thread = &td;
    td.td_umtxq = uq;
}

// Matches kernel.c umtx_thread_fini (0xffffffff8224e6d0)
void UmtxThreadFini(KThread& td) {
    if (td.td_umtxq != nullptr) {
        delete td.td_umtxq->uq_spare_queue;
        delete td.td_umtxq;
        td.td_umtxq = nullptr;
    }
}

// Matches kernel.c kern_umtx_wake (ops 3, 16)
KernelError KernUmtxWake(Proc& proc, void* addr, s32 count, bool) {
    if (addr == nullptr) {
        return KernelError::Fault;
    }
    if (count <= 0) {
        return KernelError::Ok;
    }
    const UmtxKey key = UmtxKeyGet(proc, addr, TypeSimpleWait);
    UmtxqLock(key);
    UmtxqSignal(key, count);
    UmtxqUnlock(key);
    return KernelError::Ok;
}

// Matches kernel.c sys__umtx_op (0xffffffff8224e630)
KernelError SysUmtxOp(KThread& td, void* obj, s32 op, u64 val, void* uaddr1, void* uaddr2) {
    auto& proc = *td.td_proc;
    KernelTimespec ts{};
    const KernelTimespec* ts_ptr = nullptr;
    auto parse_timeout = [&]() -> KernelError {
        if (uaddr2 == nullptr) {
            return KernelError::Ok;
        }
        const KernelError err = CopyTimespec(uaddr2, ts);
        if (err == KernelError::Ok) {
            ts_ptr = &ts;
        }
        return err;
    };

    switch (op) {
    case UmtxOpLock:
        if (const auto err = parse_timeout(); err != KernelError::Ok) {
            return err;
        }
        return DoLockUmtx(proc, static_cast<u64*>(obj), val, ts_ptr);
    case UmtxOpUnlock:
        return DoUnlockUmtx(proc, static_cast<u64*>(obj), val);
    case UmtxOpWait:
        if (const auto err = parse_timeout(); err != KernelError::Ok) {
            return err;
        }
        return DoWait(proc, obj, val, ts_ptr, false);
    case UmtxOpWake:
        return KernUmtxWake(proc, obj, static_cast<s32>(val), false);
    case UmtxOpMutexTrylock:
        return DoLockUmutex(proc, static_cast<Umutex*>(obj), nullptr, 1);
    case UmtxOpMutexLock:
        if (const auto err = parse_timeout(); err != KernelError::Ok) {
            return err;
        }
        return DoLockUmutex(proc, static_cast<Umutex*>(obj), ts_ptr, 0);
    case UmtxOpMutexUnlock:
        return DoUnlockUmutex(proc, static_cast<Umutex*>(obj));
    case UmtxOpSetCeiling: {
        auto* m = static_cast<Umutex*>(obj);
        if (m == nullptr) {
            return KernelError::Fault;
        }
        const u32 flags = AtomicLoad32(&m->m_flags);
        const u32 ceiling = static_cast<u32>(val);
        if ((flags & UmutexPrioProtect) == 0) {
            return KernelError::Inval;
        }
        if ((flags & 0x400u) == 0) {
            if (ceiling > 0x2ffu) {
                return KernelError::Inval;
            }
        } else if (ceiling - 0x100u > 0x27fu) {
            return KernelError::Inval;
        }
        KThread& td = CurThread(proc);
        const u32 tid = static_cast<u32>(td.td_tid);
        UmtxQ* uq = td.td_umtxq;
        uq->uq_key = UmtxKeyGet(proc, m, TypePpMutex);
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

        if (err == KernelError::Ok && uaddr1 != nullptr) {
            *static_cast<u32*>(uaddr1) = save_ceiling;
        }
        return err;
    }
    case UmtxOpCvWait:
        if (const auto err = parse_timeout(); err != KernelError::Ok) {
            return err;
        }
        return DoCvWait(proc, static_cast<Ucond*>(obj), static_cast<Umutex*>(uaddr1), ts_ptr, val);
    case UmtxOpCvSignal:
        return DoCvSignal(proc, static_cast<Ucond*>(obj), false);
    case UmtxOpCvBroadcast:
        return DoCvSignal(proc, static_cast<Ucond*>(obj), true);
    case UmtxOpWaitUint:
    case UmtxOpWaitUintPrivate:
        if (const auto err = parse_timeout(); err != KernelError::Ok) {
            return err;
        }
        return DoWait(proc, obj, val, ts_ptr, true);
    case UmtxOpRwRdlock:
        if (const auto err = parse_timeout(); err != KernelError::Ok) {
            return err;
        }
        return DoRwRdlock(proc, static_cast<Urwlock*>(obj), val, ts_ptr);
    case UmtxOpRwWrlock:
        if (const auto err = parse_timeout(); err != KernelError::Ok) {
            return err;
        }
        return DoRwWrlock(proc, static_cast<Urwlock*>(obj), ts_ptr);
    case UmtxOpRwUnlock:
        return DoRwUnlock(proc, static_cast<Urwlock*>(obj));
    case UmtxOpWakePrivate:
        return KernUmtxWake(proc, obj, static_cast<s32>(val), true);
    case UmtxOpMutexWait:
        if (const auto err = parse_timeout(); err != KernelError::Ok) {
            return err;
        }
        return DoLockUmutex(proc, static_cast<Umutex*>(obj), ts_ptr, 2);
    case UmtxOpMutexWake:
        return DoWakeUmutex(proc, static_cast<Umutex*>(obj));
    case UmtxOpSemWait:
        if (const auto err = parse_timeout(); err != KernelError::Ok) {
            return err;
        }
        return DoSemWait(proc, static_cast<Usem*>(obj), ts_ptr);
    case UmtxOpSemWake:
        return DoSemWake(proc, static_cast<Usem*>(obj));
    case UmtxOpNwakePrivate: {
        const s32 count = static_cast<s32>(val);
        if (count <= 0) {
            return KernelError::Ok;
        }
        auto** addrs = static_cast<void**>(obj);
        if (addrs == nullptr) {
            return KernelError::Fault;
        }
        for (s32 i = 0; i < count; ++i) {
            KernUmtxWake(proc, addrs[i], std::numeric_limits<s32>::max(), true);
        }
        return KernelError::Ok;
    }
    case UmtxOpCvWakeTid:
        return DoCvWakeTid(proc, static_cast<Ucond*>(obj), static_cast<s32>(val));
    case UmtxOpMutexWake2:
        return DoWake2Umutex(proc, static_cast<Umutex*>(obj), static_cast<u32>(val));
    default:
        LOG_WARNING(Core, "sys__umtx_op: unsupported op {}", op);
        return KernelError::Inval;
    }
}

} // namespace Core
