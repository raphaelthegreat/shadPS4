// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include "common/types.h"
#include "core/memory/errno.h"
#include "core/memory/thr.h"

namespace Core {

// Matches FreeBSD / kernel.c GET_MC_CLEAR_RET flag passed to get_mcontext()
constexpr u32 GetMcClearRet = 1;

// Matches FreeBSD / kernel.c _MC_HASSEGS and _MC_HASBASES flags in mc_flags
constexpr u32 McHasSegs = 1;
constexpr u32 McHasBases = 2;

// Matches FreeBSD / kernel.c UC_COPY_SIZE (offsetof(ucontext_t, uc_link) == 0x4c0 == 1216)
constexpr size_t UcCopySize = offsetof(Ucontext, uc_link);
static_assert(UcCopySize == 0x4c0);

// Matches kernel.c get_mcontext (amd64/machdep.c)
KernelError GetMcontext(KThread& td, Mcontext* mcp, u32 flags);

// Matches kernel.c set_mcontext (amd64/machdep.c)
KernelError SetMcontext(KThread& td, Mcontext* ctx);

// Matches kernel.c sys_getcontext (421)
KernelError SysGetcontext(KThread& td, Ucontext* ucp);

// Matches kernel.c sys_setcontext (422)
KernelError SysSetcontext(KThread& td, const Ucontext* ucp);

// Matches kernel.c sys_swapcontext (423)
KernelError SysSwapcontext(KThread& td, Ucontext* oucp, const Ucontext* ucp);

} // namespace Core
