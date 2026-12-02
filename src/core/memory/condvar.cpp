// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include "core/memory/condvar.h"

#include <limits>

#include "core/memory/mutex.h"
#include "core/memory/sleepqueue.h"

namespace Core {

namespace {

constexpr s32 CvWaitersMax = std::numeric_limits<s32>::max();

} // namespace

// Matches kernel.c cv_init (0xffffffff823fbbb0)
void CvInit(Cv* cvp, const char* desc) {
    cvp->cv_description = desc;
    cvp->cv_waiters = 0;
}

// Matches kernel.c cv_destroy (0xffffffff823fbbd0)
void CvDestroy(Cv*) {}

// Matches kernel.c _cv_wait (0xffffffff823fbbe0)
void CvWait(Cv* cvp, Mtx* lock) {
    SleepqLock(cvp);
    if (cvp->cv_waiters != CvWaitersMax) {
        ++cvp->cv_waiters;
    }
    SleepqAdd(cvp, lock, cvp->cv_description, SleepqCondvar, 0);
    if (lock != nullptr) {
        MtxUnlock(lock);
    }
    SleepqWait(cvp, 0);
    if (lock != nullptr) {
        MtxLock(lock);
    }
}

// Matches kernel.c _cv_wait_unlock (0xffffffff823fbd90)
void CvWaitUnlock(Cv* cvp, Mtx* lock) {
    SleepqLock(cvp);
    if (cvp->cv_waiters != CvWaitersMax) {
        ++cvp->cv_waiters;
    }
    SleepqAdd(cvp, lock, cvp->cv_description, SleepqCondvar, 0);
    if (lock != nullptr) {
        MtxUnlock(lock);
    }
    SleepqWait(cvp, 0);
}

// Matches kernel.c _cv_wait_sig (0xffffffff823fbf70)
KernelError CvWaitSig(Cv* cvp, Mtx* lock) {
    SleepqLock(cvp);
    if (cvp->cv_waiters != CvWaitersMax) {
        ++cvp->cv_waiters;
    }
    SleepqAdd(cvp, lock, cvp->cv_description, SleepqCondvar | SleepqInterruptible, 0);
    if (lock != nullptr) {
        MtxUnlock(lock);
    }
    const KernelError rval = SleepqWaitSig(cvp, 0);
    if (lock != nullptr) {
        MtxLock(lock);
    }
    return rval;
}

// Matches kernel.c _cv_timedwait (0xffffffff823fc140)
KernelError CvTimedwait(Cv* cvp, Mtx* lock, s32 timo) {
    SleepqLock(cvp);
    if (cvp->cv_waiters != CvWaitersMax) {
        ++cvp->cv_waiters;
    }
    SleepqAdd(cvp, lock, cvp->cv_description, SleepqCondvar, 0);
    SleepqSetTimeout(cvp, timo);
    if (lock != nullptr) {
        MtxUnlock(lock);
    }
    const KernelError rval = SleepqTimedwait(cvp, 0);
    if (lock != nullptr) {
        MtxLock(lock);
    }
    return rval;
}

// Matches kernel.c _cv_timedwait_sig_proctime (0xffffffff823fc330)
KernelError CvTimedwaitSigProctime(Cv* cvp, Mtx* lock, s32 timo) {
    SleepqLock(cvp);
    if (cvp->cv_waiters != CvWaitersMax) {
        ++cvp->cv_waiters;
    }
    SleepqAdd(cvp, lock, cvp->cv_description, SleepqCondvar | SleepqInterruptible, 0);
    SleepqSetTimeout(cvp, timo);
    if (lock != nullptr) {
        MtxUnlock(lock);
    }
    const KernelError rval = SleepqTimedwaitSig(cvp, 0);
    if (lock != nullptr) {
        MtxLock(lock);
    }
    return rval;
}

// Matches kernel.c cv_signal (0xffffffff823fc520)
void CvSignal(Cv* cvp) {
    SleepqLock(cvp);
    if (cvp->cv_waiters < 1) {
        SleepqRelease(cvp);
        return;
    }
    if (cvp->cv_waiters == CvWaitersMax) {
        if (SleepqLookup(cvp) == nullptr) {
            cvp->cv_waiters = 0;
            SleepqRelease(cvp);
            return;
        }
    } else {
        --cvp->cv_waiters;
    }
    SleepqSignal(cvp, SleepqCondvar, 0, 0);
    SleepqRelease(cvp);
}

// Matches kernel.c cv_signalto (0xffffffff823fc5b0) — Sony extension
void CvSignalTo(Cv* cvp, KThread* td) {
    SleepqLock(cvp);
    if (cvp->cv_waiters < 1) {
        SleepqRelease(cvp);
        return;
    }
    if (cvp->cv_waiters == CvWaitersMax) {
        if (SleepqLookup(cvp) == nullptr) {
            cvp->cv_waiters = 0;
            SleepqRelease(cvp);
            return;
        }
    } else {
        --cvp->cv_waiters;
    }
    SleepqSignalTo(cvp, SleepqCondvar, 0, 0, td);
    SleepqRelease(cvp);
}

// Matches kernel.c cv_broadcastpri (0xffffffff823fc640)
void CvBroadcastPri(Cv* cvp, s32 pri) {
    SleepqLock(cvp);
    if (cvp->cv_waiters < 1) {
        SleepqRelease(cvp);
        return;
    }
    cvp->cv_waiters = 0;
    if (pri == -1) {
        pri = 0;
    }
    SleepqBroadcast(cvp, SleepqCondvar, pri, 0);
    SleepqRelease(cvp);
}

void CvBroadcast(Cv* cvp) {
    CvBroadcastPri(cvp, 0);
}

} // namespace Core
