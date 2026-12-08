// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include "common/types.h"
#include "core/kernel/errno.h"

namespace Core {

struct KThread;
struct Mtx;

struct Cv {
    const char* cv_description{};
    s32 cv_waiters{};
};

void CvInit(Cv* cvp, const char* desc);
void CvDestroy(Cv* cvp);
void CvWait(Cv* cvp, Mtx* lock);
void CvWaitUnlock(Cv* cvp, Mtx* lock);
KernelError CvWaitSig(Cv* cvp, Mtx* lock);
KernelError CvTimedwait(Cv* cvp, Mtx* lock, s32 timo);
KernelError CvTimedwaitSigProctime(Cv* cvp, Mtx* lock, s32 timo);
void CvSignal(Cv* cvp);
void CvSignalTo(Cv* cvp, KThread* td);
void CvBroadcast(Cv* cvp);
void CvBroadcastPri(Cv* cvp, s32 pri);

} // namespace Core
