// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include "common/types.h"
#include "core/kernel/errno.h"

namespace Core {

struct KThread;
struct Proc;

enum class UmtxOp : s32 {
    Lock = 0,
    Unlock = 1,
    Wait = 2,
    Wake = 3,
    MutexTrylock = 4,
    MutexLock = 5,
    MutexUnlock = 6,
    SetCeiling = 7,
    CvWait = 8,
    CvSignal = 9,
    CvBroadcast = 10,
    WaitUint = 11,
    RwRdlock = 12,
    RwWrlock = 13,
    RwUnlock = 14,
    WaitUintPrivate = 15,
    WakePrivate = 16,
    MutexWait = 17,
    MutexWake = 18,
    SemWait = 19,
    SemWake = 20,
    NwakePrivate = 21,
    CvWakeTid = 22,     // Orbis
    MutexWake2 = 23,    // Orbis
};

void UmtxThreadInit(KThread& td);
void UmtxThreadFini(KThread& td);

KernelError KernUmtxWake(Proc& proc, void* addr, s32 count, bool is_private);

KernelError SysUmtxOp(KThread& td, void* obj, UmtxOp op, u64 val, void* uaddr1, void* uaddr2);

} // namespace Core
