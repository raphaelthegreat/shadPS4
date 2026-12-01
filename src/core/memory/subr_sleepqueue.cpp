// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include "core/memory/sleepqueue.h"

#include <array>
#include <bit>
#include <cstdint>

#include "common/assert.h"
#include "core/memory/dynlib.h"
#include "core/memory/time.h"
#include "core/memory/mutex.h"
#include "core/memory/platform.h"

namespace Core {

namespace {

constexpr size_t ScTableSize = 128;

// Matches kernel.c: (ulong)((uint)wchan >> 8 & 0x7f)
size_t ScHash(const void* wchan) {
    return (reinterpret_cast<uintptr_t>(wchan) >> 8) & (ScTableSize - 1);
}

struct SleepQueueChain {
    List<SleepQueue> sc_queues;
    Mtx sc_lock;

    SleepQueueChain() {
        MtxInit(&sc_lock, "sleepq chain", nullptr, MtxSpin);
    }
};

std::array<SleepQueueChain, ScTableSize>& SleepqChains() {
    static std::array<SleepQueueChain, ScTableSize> chains;
    return chains;
}

SleepQueueChain& ChainFor(const void* wchan) {
    return SleepqChains()[ScHash(wchan)];
}

// Matches kernel.c sleepq_resume_thread (0xffffffff823d0fd0)
s32 SleepqResumeThread(SleepQueue* sq, KThread* td, s32 /*pri*/) {
    ASSERT(sq != nullptr);
    ASSERT(td != nullptr);

    --sq->sq_blockedcnt[td->td_sqqueue];
    sq->sq_blocked[td->td_sqqueue].remove(*td);

    SleepQueue* reclaimed = sq->sq_free.front();
    if (reclaimed == nullptr) {
        reclaimed = sq;
    }
    List<SleepQueue>::remove(*reclaimed);
    td->td_sleepqueue = reclaimed;

    td->td_wmesg = nullptr;
    td->td_wchan.store(nullptr, std::memory_order_release);
    td->td_flags.fetch_and(~(TdfSintr | TdfSbdry), std::memory_order_acq_rel);

    if ((td->td_inhibitors & TdiSleeping) != 0) {
        td->td_inhibitors &= ~TdiSleeping;
        Platform::SetRunnable(&td->td_park_state);
        return 1;
    }
    return 0;
}

// Matches kernel.c sleepq_switch (0xffffffff823d0950)
void SleepqSwitch(const void* wchan, s32 /*pri*/, bool timed) {
    KThread& td = CurThread();
    SleepQueueChain& sc = ChainFor(wchan);

    if (td.td_sleepqueue == nullptr) {
        if ((td.td_flags.load(std::memory_order_acquire) & (TdfTimeout | TdfSleepAbort)) == 0) {
            td.td_inhibitors |= TdiSleeping;
            td.td_park_state.store(1, std::memory_order_release);
            MtxUnlockSpin(&sc.sc_lock);

            const u64* p_timeout = timed ? &td.td_timeout_ns : nullptr;
            const Platform::WaitResult res = Platform::MiSwitch(&td.td_park_state, p_timeout);
            if (res == Platform::WaitResult::TimedOut) {
                MtxLockSpin(&sc.sc_lock);
                if (td.td_wchan.load(std::memory_order_acquire) == wchan) {
                    td.td_flags.fetch_or(TdfTimeout, std::memory_order_acq_rel);
                    SleepQueue* sq = SleepqLookup(wchan);
                    if (sq != nullptr) {
                        SleepqResumeThread(sq, &td, 0);
                    }
                }
                MtxUnlockSpin(&sc.sc_lock);
            }
            return;
        }
        SleepQueue* sq = SleepqLookup(wchan);
        if (sq != nullptr) {
            SleepqResumeThread(sq, &td, 0);
        }
    }
    MtxUnlockSpin(&sc.sc_lock);
}

// Checks pending unmasked signals on td and returns KernelError::Restart (if SA_RESTART)
// or KernelError::Intr, matching kernel.c sleepq_catch_signals (0xffffffff823d0ac0).
KernelError CheckPendingSignal(KThread& td) {
    Proc* proc = td.td_proc;
    if (proc == nullptr) {
        return KernelError::Ok;
    }

    s32 sig = 0;
    {
        std::scoped_lock lk{td.td_lock};
        for (size_t word = 0; word < 4; ++word) {
            const u32 deliverable = td.td_sigpending.bits[word] & ~td.td_sigmask.bits[word];
            if (deliverable != 0) {
                const u32 bit = static_cast<u32>(std::countr_zero(deliverable));
                sig = static_cast<s32>(word * 32 + bit + 1);
                break;
            }
        }
    }
    if (sig == 0) {
        return KernelError::Ok;
    }

    std::scoped_lock lk{proc->p_sigacts_mtx};
    const u32 flags = proc->p_sigacts[static_cast<size_t>(sig - 1)].flags;
    return (flags & SaRestart) != 0 ? KernelError::Restart : KernelError::Intr;
}

// Matches kernel.c sleepq_catch_signals (0xffffffff823d0ac0)
KernelError SleepqCatchSignals(const void* wchan, s32 pri, bool timed) {
    KThread& td = CurThread();
    SleepQueueChain& sc = ChainFor(wchan);

    if ((td.td_pflags.load(std::memory_order_acquire) & TdpWakeup) != 0) {
        td.td_pflags.fetch_and(~TdpWakeup, std::memory_order_acq_rel);
        if (td.td_wchan.load(std::memory_order_acquire) != nullptr) {
            SleepQueue* sq = SleepqLookup(wchan);
            if (sq != nullptr) {
                SleepqResumeThread(sq, &td, 0);
            }
        }
        MtxUnlockSpin(&sc.sc_lock);
        return KernelError::Intr;
    }

    if ((td.td_flags.load(std::memory_order_seq_cst) & (TdfNeedSigChk | TdfNeedSuspChk)) != 0) {
        MtxUnlockSpin(&sc.sc_lock);
        const KernelError sig_err = CheckPendingSignal(td);
        MtxLockSpin(&sc.sc_lock);
        if (sig_err != KernelError::Ok) {
            if (td.td_wchan.load(std::memory_order_acquire) != nullptr) {
                SleepQueue* sq = SleepqLookup(wchan);
                if (sq != nullptr) {
                    SleepqResumeThread(sq, &td, 0);
                }
            }
            MtxUnlockSpin(&sc.sc_lock);
            return sig_err;
        }
    }

    SleepqSwitch(wchan, pri, timed);
    return KernelError::Ok;
}

} // namespace

SleepQueue* SleepqAlloc() {
    return new SleepQueue();
}

void SleepqFree(SleepQueue* sq) {
    delete sq;
}

// Matches kernel.c sleepq_lock (0xffffffff823d03f0)
void SleepqLock(const void* wchan) {
    MtxLockSpin(&ChainFor(wchan).sc_lock);
}

// Matches kernel.c sleepq_lookup (0xffffffff823d0410)
SleepQueue* SleepqLookup(const void* wchan) {
    for (SleepQueue& sq : ChainFor(wchan).sc_queues) {
        if (sq.sq_wchan == wchan) {
            return &sq;
        }
    }
    return nullptr;
}

// Matches kernel.c sleepq_release (0xffffffff823d0450)
void SleepqRelease(const void* wchan) {
    MtxUnlockSpin(&ChainFor(wchan).sc_lock);
}

// Matches kernel.c sleepq_add (0xffffffff823d0470)
void SleepqAdd(const void* wchan, Mtx* /*lock*/, const char* wmesg, u32 flags, s32 queue) {
    KThread& td = CurThread();
    if (td.td_sleepqueue == nullptr) {
        td.td_sleepqueue = SleepqAlloc();
    }

    SleepQueueChain& sc = ChainFor(wchan);
    SleepQueue* sq = SleepqLookup(wchan);
    if (sq == nullptr) {
        sq = td.td_sleepqueue;
        sc.sc_queues.push_front(*sq);
        sq->sq_wchan = wchan;
        sq->sq_type = flags & SleepqType;
    } else {
        sq->sq_free.push_front(*td.td_sleepqueue);
    }

    sq->sq_blocked[queue].push_back(td);
    ++sq->sq_blockedcnt[queue];
    td.td_sleepqueue = nullptr;
    td.td_sqqueue = queue;
    td.td_wchan.store(wchan, std::memory_order_seq_cst);
    td.td_wmesg = wmesg;
    if ((flags & SleepqInterruptible) != 0) {
        u32 set_bits = TdfSintr;
        if ((flags & SleepqStopOnBdry) != 0) {
            set_bits |= TdfSbdry;
        }
        td.td_flags.fetch_and(~(TdfSintr | TdfSleepAbort), std::memory_order_acq_rel);
        td.td_flags.fetch_or(set_bits, std::memory_order_acq_rel);
    }
}

// Matches kernel.c sleepq_set_timeout (0xffffffff823d06e0)
void SleepqSetTimeout(const void* /*wchan*/, s32 timo) {
    const s32 ticks = timo <= 0 ? 1 : timo;
    CurThread().td_timeout_ns =
        static_cast<u64>(ticks) * static_cast<u64>(KernelTickUs) * 1000ULL;
}

void SleepqSetTimeoutNs(const void* /*wchan*/, u64 timeout_ns) {
    CurThread().td_timeout_ns = timeout_ns == 0 ? 1ULL : timeout_ns;
}

// Matches kernel.c sleepq_wait (0xffffffff823d0900)
void SleepqWait(const void* wchan, s32 pri) {
    SleepqSwitch(wchan, pri, false);
}

// Matches kernel.c sleepq_wait_sig (0xffffffff823d0a10)
KernelError SleepqWaitSig(const void* wchan, s32 pri) {
    const KernelError rcatch = SleepqCatchSignals(wchan, pri, false);
    KThread& td = CurThread();

    u32 flags = td.td_flags.load(std::memory_order_acquire);
    if ((flags & TdfSintr) != 0) {
        flags = td.td_flags.fetch_and(~(TdfSintr | TdfSbdry), std::memory_order_acq_rel);
    }
    KernelError rval = KernelError::Ok;
    if ((flags & TdfSleepAbort) != 0) {
        td.td_flags.fetch_and(~TdfSleepAbort, std::memory_order_acq_rel);
        rval = static_cast<KernelError>(td.td_intrval);
    }
    if (rcatch != KernelError::Ok) {
        rval = rcatch;
    }
    return rval;
}

// Matches kernel.c sleepq_timedwait (0xffffffff823d0ce0)
KernelError SleepqTimedwait(const void* wchan, s32 pri) {
    SleepqSwitch(wchan, pri, true);
    KThread& td = CurThread();

    KernelError rval = KernelError::Ok;
    const u32 flags = td.td_flags.load(std::memory_order_acquire);
    if ((flags & TdfTimeout) != 0) {
        td.td_flags.fetch_and(~TdfTimeout, std::memory_order_acq_rel);
        rval = KernelError::WouldBlock;
    } else if ((flags & TdfTimofail) != 0) {
        td.td_flags.fetch_and(~TdfTimofail, std::memory_order_acq_rel);
    }
    return rval;
}

// Matches kernel.c sleepq_timedwait_sig (0xffffffff823d0dc0)
KernelError SleepqTimedwaitSig(const void* wchan, s32 pri) {
    const KernelError rcatch = SleepqCatchSignals(wchan, pri, true);
    KThread& td = CurThread();

    KernelError rval = KernelError::Ok;
    u32 flags = td.td_flags.load(std::memory_order_acquire);
    if ((flags & TdfTimeout) != 0) {
        td.td_flags.fetch_and(~TdfTimeout, std::memory_order_acq_rel);
        rval = KernelError::WouldBlock;
    } else if ((flags & TdfTimofail) != 0) {
        td.td_flags.fetch_and(~TdfTimofail, std::memory_order_acq_rel);
    }

    flags = td.td_flags.load(std::memory_order_acquire);
    if ((flags & TdfSintr) != 0) {
        flags = td.td_flags.fetch_and(~(TdfSintr | TdfSbdry), std::memory_order_acq_rel);
    }
    if ((flags & TdfSleepAbort) != 0) {
        td.td_flags.fetch_and(~TdfSleepAbort, std::memory_order_acq_rel);
        const auto intr = static_cast<KernelError>(td.td_intrval);
        if (intr != KernelError::Ok) {
            rval = intr;
        }
    }
    if (rcatch != KernelError::Ok) {
        rval = rcatch;
    }
    return rval;
}

// Matches kernel.c sleepq_signal (0xffffffff823d0f40)
s32 SleepqSignal(const void* wchan, u32 /*flags*/, s32 pri, s32 queue) {
    SleepQueue* sq = SleepqLookup(wchan);
    if (sq == nullptr) {
        return 0;
    }

    KThread* best = nullptr;
    for (KThread& td : sq->sq_blocked[queue]) {
        if (best == nullptr || td.td_priority < best->td_priority) {
            best = &td;
        }
    }
    if (best == nullptr) {
        return 0;
    }
    return SleepqResumeThread(sq, best, pri);
}

// Matches kernel.c sleepq_signalto (0xffffffff823d1200) — Sony extension
s32 SleepqSignalTo(const void* wchan, u32 /*flags*/, s32 pri, s32 queue, KThread* std) {
    SleepQueue* sq = SleepqLookup(wchan);
    if (sq == nullptr) {
        return -1;
    }

    KThread* found = nullptr;
    for (KThread& td : sq->sq_blocked[queue]) {
        if (&td == std) {
            found = &td;
            break;
        }
    }
    if (found == nullptr) {
        return -1;
    }
    return SleepqResumeThread(sq, found, pri);
}

// Matches kernel.c sleepq_broadcast (0xffffffff823d1290)
s32 SleepqBroadcast(const void* wchan, u32 /*flags*/, s32 pri, s32 queue) {
    SleepQueue* sq = SleepqLookup(wchan);
    if (sq == nullptr) {
        return 0;
    }

    s32 wakeup_swapper = 0;
    for (KThread* td = sq->sq_blocked[queue].front(); td != nullptr;) {
        KThread* next = td->tqe_next;
        if (SleepqResumeThread(sq, td, pri) != 0) {
            wakeup_swapper = 1;
        }
        td = next;
    }
    return wakeup_swapper;
}

// Matches kernel.c sleepq_remove (0xffffffff823d1370)
void SleepqRemove(KThread* td, const void* wchan) {
    SleepqLock(wchan);
    SleepQueue* sq = SleepqLookup(wchan);
    if (td->td_wchan.load(std::memory_order_acquire) == wchan && sq != nullptr) {
        SleepqResumeThread(sq, td, 0);
    }
    SleepqRelease(wchan);
}

// Matches kernel.c sleepq_abort (0xffffffff823d1490)
s32 SleepqAbort(KThread* td, KernelError intrval) {
    const void* wchan = td->td_wchan.load(std::memory_order_acquire);
    if (wchan == nullptr) {
        return 0;
    }

    SleepqLock(wchan);
    s32 rval = 0;
    const u32 flags = td->td_flags.load(std::memory_order_acquire);
    if (td->td_wchan.load(std::memory_order_acquire) == wchan && (flags & TdfSintr) != 0 &&
        (flags & TdfTimeout) == 0) {
        td->td_intrval = ToErrno(intrval);
        td->td_flags.fetch_or(TdfSleepAbort, std::memory_order_acq_rel);
        if ((td->td_inhibitors & TdiSleeping) != 0) {
            SleepQueue* sq = SleepqLookup(wchan);
            if (sq != nullptr) {
                rval = SleepqResumeThread(sq, td, 0);
            }
        }
    }
    SleepqRelease(wchan);
    return rval;
}

} // namespace Core
