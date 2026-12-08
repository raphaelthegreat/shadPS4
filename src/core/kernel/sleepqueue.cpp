// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include "core/kernel/sleepqueue.h"

#include <array>
#include <bit>
#include <cstdint>

#include "common/assert.h"
#include "core/kernel/dynlib.h"
#include "core/kernel/mutex.h"
#include "core/kernel/platform.h"
#include "core/kernel/time.h"

namespace Core {

namespace {

constexpr size_t ScTableSize = 128;

size_t ScHash(const void* wchan) {
    return (reinterpret_cast<uintptr_t>(wchan) >> 8) & (ScTableSize - 1);
}

struct SleepQueueChain {
    List<SleepQueue> sc_queues;
    Mtx sc_lock;

    SleepQueueChain() {
        MtxInit(&sc_lock, "sleepq chain", nullptr, MtxOpts::Spin);
    }
};

std::array<SleepQueueChain, ScTableSize>& SleepqChains() {
    static std::array<SleepQueueChain, ScTableSize> chains;
    return chains;
}

SleepQueueChain& ChainFor(const void* wchan) {
    return SleepqChains()[ScHash(wchan)];
}

s32 SleepqResumeThread(SleepQueue* sq, KThread* td, s32 /*pri*/) {
    ASSERT(sq && td);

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
    td->td_flags.fetch_and(~(TdFlags::Sintr | TdFlags::Sbdry), std::memory_order_acq_rel);

    if (True(td->td_inhibitors & TdInhibitors::Sleeping)) {
        td->td_inhibitors &= ~TdInhibitors::Sleeping;
        Platform::SetRunnable(&td->td_park_state);
        return 1;
    }
    return 0;
}

void SleepqSwitch(const void* wchan, s32 /*pri*/, bool timed) {
    KThread& td = CurThread();
    SleepQueueChain& sc = ChainFor(wchan);

    if (!td.td_sleepqueue) {
        if (False(td.td_flags.load(std::memory_order_acquire) &
                  (TdFlags::Timeout | TdFlags::SleepAbort))) {
            td.td_inhibitors |= TdInhibitors::Sleeping;
            td.td_park_state.store(1, std::memory_order_release);
            MtxUnlockSpin(&sc.sc_lock);

            const u64* p_timeout = timed ? &td.td_timeout_ns : nullptr;
            const Platform::WaitResult res = Platform::MiSwitch(&td.td_park_state, p_timeout);
            if (res == Platform::WaitResult::TimedOut) {
                MtxLockSpin(&sc.sc_lock);
                if (td.td_wchan.load(std::memory_order_acquire) == wchan) {
                    td.td_flags.fetch_or(TdFlags::Timeout, std::memory_order_acq_rel);
                    if (SleepQueue* sq = SleepqLookup(wchan)) {
                        SleepqResumeThread(sq, &td, 0);
                    }
                }
                MtxUnlockSpin(&sc.sc_lock);
            }
            return;
        }
        if (SleepQueue* sq = SleepqLookup(wchan)) {
            SleepqResumeThread(sq, &td, 0);
        }
    }
    MtxUnlockSpin(&sc.sc_lock);
}

KernelError CheckPendingSignal(KThread& td) {
    Proc* proc = td.td_proc;
    if (!proc) {
        return KernelError::Ok;
    }

    s32 sig = 0;
    {
        std::scoped_lock lk{td.td_lock, proc->p_sigqueue_mtx};
        for (size_t word = 0; word < 4; ++word) {
            const u32 pending =
                td.td_sigqueue.sq_signals.bits[word] | proc->p_sigqueue.sq_signals.bits[word];
            const u32 deliverable = pending & ~td.td_sigmask.bits[word];
            if (deliverable != 0) {
                sig = word * 32 + std::countr_zero(deliverable) + 1;
                break;
            }
        }
    }
    if (sig == 0) {
        return KernelError::Ok;
    }

    std::scoped_lock lk{proc->p_sigacts_mtx};
    const SigActionFlags flags = proc->p_sigacts[sig - 1].flags;
    return True(flags & SigActionFlags::Restart) ? KernelError::Restart : KernelError::Intr;
}

KernelError SleepqCatchSignals(const void* wchan, s32 pri, bool timed) {
    KThread& td = CurThread();
    SleepQueueChain& sc = ChainFor(wchan);

    if (True(td.td_pflags.load(std::memory_order_acquire) & TdPFlags::Wakeup)) {
        td.td_pflags.fetch_and(~TdPFlags::Wakeup, std::memory_order_acq_rel);
        if (td.td_wchan.load(std::memory_order_acquire)) {
            if (SleepQueue* sq = SleepqLookup(wchan)) {
                SleepqResumeThread(sq, &td, 0);
            }
        }
        MtxUnlockSpin(&sc.sc_lock);
        return KernelError::Intr;
    }

    if (True(td.td_flags.load(std::memory_order_seq_cst) &
             (TdFlags::NeedSigChk | TdFlags::NeedSuspChk))) {
        MtxUnlockSpin(&sc.sc_lock);
        const KernelError sig_err = CheckPendingSignal(td);
        MtxLockSpin(&sc.sc_lock);
        if (sig_err != KernelError::Ok) {
            if (td.td_wchan.load(std::memory_order_acquire) != nullptr) {
                if (SleepQueue* sq = SleepqLookup(wchan)) {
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

void SleepqLock(const void* wchan) {
    MtxLockSpin(&ChainFor(wchan).sc_lock);
}

SleepQueue* SleepqLookup(const void* wchan) {
    for (SleepQueue& sq : ChainFor(wchan).sc_queues) {
        if (sq.sq_wchan == wchan) {
            return &sq;
        }
    }
    return nullptr;
}

void SleepqRelease(const void* wchan) {
    MtxUnlockSpin(&ChainFor(wchan).sc_lock);
}

void SleepqAdd(const void* wchan, Mtx* /*lock*/, const char* wmesg, u32 flags, s32 queue) {
    KThread& td = CurThread();
    if (!td.td_sleepqueue) {
        td.td_sleepqueue = SleepqAlloc();
    }

    SleepQueueChain& sc = ChainFor(wchan);
    SleepQueue* sq = SleepqLookup(wchan);
    if (!sq) {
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
        TdFlags set_bits = TdFlags::Sintr;
        if ((flags & SleepqStopOnBdry) != 0) {
            set_bits |= TdFlags::Sbdry;
        }
        td.td_flags.fetch_and(~(TdFlags::Sintr | TdFlags::SleepAbort), std::memory_order_acq_rel);
        td.td_flags.fetch_or(set_bits, std::memory_order_acq_rel);
    }
}

void SleepqSetTimeout(const void* /*wchan*/, s32 timo) {
    const s32 ticks = timo <= 0 ? 1 : timo;
    CurThread().td_timeout_ns = static_cast<u64>(ticks) * static_cast<u64>(KernelTickUs) * 1000ULL;
}

void SleepqSetTimeoutNs(const void* /*wchan*/, u64 timeout_ns) {
    CurThread().td_timeout_ns = timeout_ns == 0 ? 1ULL : timeout_ns;
}

void SleepqWait(const void* wchan, s32 pri) {
    SleepqSwitch(wchan, pri, false);
}

KernelError SleepqWaitSig(const void* wchan, s32 pri) {
    const KernelError rcatch = SleepqCatchSignals(wchan, pri, false);
    KThread& td = CurThread();

    TdFlags flags = td.td_flags.load(std::memory_order_acquire);
    if (True(flags & TdFlags::Sintr)) {
        flags =
            td.td_flags.fetch_and(~(TdFlags::Sintr | TdFlags::Sbdry), std::memory_order_acq_rel);
    }
    KernelError rval = KernelError::Ok;
    if (True(flags & TdFlags::SleepAbort)) {
        td.td_flags.fetch_and(~TdFlags::SleepAbort, std::memory_order_acq_rel);
        rval = static_cast<KernelError>(td.td_intrval);
    }
    if (rcatch != KernelError::Ok) {
        rval = rcatch;
    }
    return rval;
}

KernelError SleepqTimedwait(const void* wchan, s32 pri) {
    SleepqSwitch(wchan, pri, true);
    KThread& td = CurThread();

    KernelError rval = KernelError::Ok;
    const TdFlags flags = td.td_flags.load(std::memory_order_acquire);
    if (True(flags & TdFlags::Timeout)) {
        td.td_flags.fetch_and(~TdFlags::Timeout, std::memory_order_acq_rel);
        rval = KernelError::WouldBlock;
    } else if (True(flags & TdFlags::Timofail)) {
        td.td_flags.fetch_and(~TdFlags::Timofail, std::memory_order_acq_rel);
    }
    return rval;
}

KernelError SleepqTimedwaitSig(const void* wchan, s32 pri) {
    const KernelError rcatch = SleepqCatchSignals(wchan, pri, true);
    KThread& td = CurThread();

    KernelError rval = KernelError::Ok;
    TdFlags flags = td.td_flags.load(std::memory_order_acquire);
    if (True(flags & TdFlags::Timeout)) {
        td.td_flags.fetch_and(~TdFlags::Timeout, std::memory_order_acq_rel);
        rval = KernelError::WouldBlock;
    } else if (True(flags & TdFlags::Timofail)) {
        td.td_flags.fetch_and(~TdFlags::Timofail, std::memory_order_acq_rel);
    }

    flags = td.td_flags.load(std::memory_order_acquire);
    if (True(flags & TdFlags::Sintr)) {
        flags =
            td.td_flags.fetch_and(~(TdFlags::Sintr | TdFlags::Sbdry), std::memory_order_acq_rel);
    }
    if (True(flags & TdFlags::SleepAbort)) {
        td.td_flags.fetch_and(~TdFlags::SleepAbort, std::memory_order_acq_rel);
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

s32 SleepqSignal(const void* wchan, u32 /*flags*/, s32 pri, s32 queue) {
    SleepQueue* sq = SleepqLookup(wchan);
    if (!sq) {
        return 0;
    }

    KThread* best{};
    for (KThread& td : sq->sq_blocked[queue]) {
        if (!best || td.td_priority < best->td_priority) {
            best = &td;
        }
    }
    if (!best) {
        return 0;
    }
    return SleepqResumeThread(sq, best, pri);
}

s32 SleepqSignalTo(const void* wchan, u32 /*flags*/, s32 pri, s32 queue, KThread* std) {
    SleepQueue* sq = SleepqLookup(wchan);
    if (!sq) {
        return -1;
    }

    KThread* found{};
    for (KThread& td : sq->sq_blocked[queue]) {
        if (&td == std) {
            found = &td;
            break;
        }
    }
    if (!found) {
        return -1;
    }
    return SleepqResumeThread(sq, found, pri);
}

s32 SleepqBroadcast(const void* wchan, u32 /*flags*/, s32 pri, s32 queue) {
    SleepQueue* sq = SleepqLookup(wchan);
    if (!sq) {
        return 0;
    }

    s32 wakeup_swapper{};
    for (KThread* td = sq->sq_blocked[queue].front(); td;) {
        KThread* next = td->tqe_next;
        if (SleepqResumeThread(sq, td, pri) != 0) {
            wakeup_swapper = 1;
        }
        td = next;
    }
    return wakeup_swapper;
}

void SleepqRemove(KThread* td, const void* wchan) {
    SleepqLock(wchan);
    SleepQueue* sq = SleepqLookup(wchan);
    if (td->td_wchan.load(std::memory_order_acquire) == wchan && sq != nullptr) {
        SleepqResumeThread(sq, td, 0);
    }
    SleepqRelease(wchan);
}

s32 SleepqAbort(KThread* td, KernelError intrval) {
    const void* wchan = td->td_wchan.load(std::memory_order_acquire);
    if (!wchan) {
        return 0;
    }

    SleepqLock(wchan);
    s32 rval{};
    const TdFlags flags = td->td_flags.load(std::memory_order_acquire);
    if (td->td_wchan.load(std::memory_order_acquire) == wchan && True(flags & TdFlags::Sintr) &&
        False(flags & TdFlags::Timeout)) {
        td->td_intrval = ToErrno(intrval);
        td->td_flags.fetch_or(TdFlags::SleepAbort, std::memory_order_acq_rel);
        if (True(td->td_inhibitors & TdInhibitors::Sleeping)) {
            if (SleepQueue* sq = SleepqLookup(wchan)) {
                rval = SleepqResumeThread(sq, td, 0);
            }
        }
    }
    SleepqRelease(wchan);
    return rval;
}

} // namespace Core
