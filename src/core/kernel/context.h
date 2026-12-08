// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include "common/types.h"
#include "core/kernel/errno.h"
#include "core/kernel/thr.h"

namespace Core {

constexpr size_t UcCopySize = offsetof(Ucontext, uc_link);
static_assert(UcCopySize == 0x4c0);

KernelError GetMcontext(KThread& td, Mcontext* mcp, u32 flags);
KernelError SetMcontext(KThread& td, Mcontext* ctx);
KernelError SysGetcontext(KThread& td, Ucontext* ucp);
KernelError SysSetcontext(KThread& td, const Ucontext* ucp);
KernelError SysSwapcontext(KThread& td, Ucontext* oucp, const Ucontext* ucp);

} // namespace Core
