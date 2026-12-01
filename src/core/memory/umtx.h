// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include "common/types.h"
#include "core/memory/errno.h"

namespace Core {

struct KThread;
struct Proc;

// Matches kernel.c umtx_thread_init / umtx_thread_fini
void UmtxThreadInit(KThread& td);
void UmtxThreadFini(KThread& td);

// Matches kernel.c kern_umtx_wake
KernelError KernUmtxWake(Proc& proc, void* addr, s32 count, bool is_private);

// Matches kernel.c sys__umtx_op (454, ops 0x00..0x17)
KernelError SysUmtxOp(KThread& td, void* obj, s32 op, u64 val, void* uaddr1, void* uaddr2);

} // namespace Core
