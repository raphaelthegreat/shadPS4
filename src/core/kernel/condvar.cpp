// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include <limits>
#include "core/kernel/condvar.h"
#include "core/kernel/mutex.h"
#include "core/kernel/sleepqueue.h"

namespace Core {

constexpr s32 CvWaitersMax = std::numeric_limits<s32>::max();

void CvInit(Cv* cvp, const char* desc) {
    cvp->cv_description = desc;
    cvp->cv_waiters = 0;
}

void CvDestroy(Cv*) {}

void CvWait(Cv* cvp, Mtx* lock) {
    SleepqLock(cvp);
    if (cvp->cv_waiters != CvWaitersMax) {
        ++cvp->cv_waiters;
    }
    SleepqAdd(cvp, lock, cvp->cv_description, SleepqCondvar, 0);
    if (lock) {
        MtxUnlock(lock);
    }
    SleepqWait(cvp, 0);
    if (lock) {
        MtxLock(lock);
    }
}

void CvWaitUnlock(Cv* cvp, Mtx* lock) {
    SleepqLock(cvp);
    if (cvp->cv_waiters != CvWaitersMax) {
        ++cvp->cv_waiters;
    }
    SleepqAdd(cvp, lock, cvp->cv_description, SleepqCondvar, 0);
    if (lock) {
        MtxUnlock(lock);
    }
    SleepqWait(cvp, 0);
}

KernelError CvWaitSig(Cv* cvp, Mtx* lock) {
    SleepqLock(cvp);
    if (cvp->cv_waiters != CvWaitersMax) {
        ++cvp->cv_waiters;
    }
    SleepqAdd(cvp, lock, cvp->cv_description, SleepqCondvar | SleepqInterruptible, 0);
    if (lock) {
        MtxUnlock(lock);
    }
    const KernelError rval = SleepqWaitSig(cvp, 0);
    if (lock) {
        MtxLock(lock);
    }
    return rval;
}

KernelError CvTimedwait(Cv* cvp, Mtx* lock, s32 timo) {
    SleepqLock(cvp);
    if (cvp->cv_waiters != CvWaitersMax) {
        ++cvp->cv_waiters;
    }
    SleepqAdd(cvp, lock, cvp->cv_description, SleepqCondvar, 0);
    SleepqSetTimeout(cvp, timo);
    if (lock) {
        MtxUnlock(lock);
    }
    const KernelError rval = SleepqTimedwait(cvp, 0);
    if (lock) {
        MtxLock(lock);
    }
    return rval;
}

KernelError CvTimedwaitSigProctime(Cv* cvp, Mtx* lock, s32 timo) {
    SleepqLock(cvp);
    if (cvp->cv_waiters != CvWaitersMax) {
        ++cvp->cv_waiters;
    }
    SleepqAdd(cvp, lock, cvp->cv_description, SleepqCondvar | SleepqInterruptible, 0);
    SleepqSetTimeout(cvp, timo);
    if (lock) {
        MtxUnlock(lock);
    }
    const KernelError rval = SleepqTimedwaitSig(cvp, 0);
    if (lock) {
        MtxLock(lock);
    }
    return rval;
}

void CvSignal(Cv* cvp) {
    SleepqLock(cvp);
    if (cvp->cv_waiters < 1) {
        SleepqRelease(cvp);
        return;
    }
    if (cvp->cv_waiters == CvWaitersMax) {
        if (!SleepqLookup(cvp)) {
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

void CvSignalTo(Cv* cvp, KThread* td) {
    SleepqLock(cvp);
    if (cvp->cv_waiters < 1) {
        SleepqRelease(cvp);
        return;
    }
    if (cvp->cv_waiters == CvWaitersMax) {
        if (!SleepqLookup(cvp)) {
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
