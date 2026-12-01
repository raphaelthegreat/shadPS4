// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include "common/types.h"
#include "core/memory/errno.h"

namespace Core {

struct KThread;
struct Mtx;

// Matches FreeBSD struct cv (kernel.c kern_condvar.c).
// POD layout suitable for placement in shared kernel memory.
struct Cv {
    const char* cv_description{};
    s32 cv_waiters{};
};

// Matches kernel.c kern_condvar.c functions
void CvInit(Cv* cvp, const char* desc);
void CvDestroy(Cv* cvp);
void CvWait(Cv* cvp, Mtx* lock);
void CvWaitUnlock(Cv* cvp, Mtx* lock);
KernelError CvWaitSig(Cv* cvp, Mtx* lock);
KernelError CvTimedwait(Cv* cvp, Mtx* lock, s32 timo);
// Sony extension (kernel.c:760372): interruptible timed wait using process time.
KernelError CvTimedwaitSigProctime(Cv* cvp, Mtx* lock, s32 timo);
void CvSignal(Cv* cvp);
// Sony extension (kernel.c:760471): wake a specific thread waiting on cvp.
void CvSignalTo(Cv* cvp, KThread* td);
void CvBroadcast(Cv* cvp);
void CvBroadcastPri(Cv* cvp, s32 pri);

} // namespace Core
