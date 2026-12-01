// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include "common/types.h"
#include "core/memory/errno.h"
#include "core/memory/syscalls.h"

namespace Core {

struct KThread;

KernelError SysRandomizedPath(KThread& td, const char* p_src, char* p_dst, u64* p_len);
KernelError SysRegMgrCall(KThread& td, u32 op, u32 key, s32* uresult, void* pvalue, u64 vlen);
KernelError SysMdbgService(KThread& td, u32 op, void* arg1, u64 size);
SyscallResult SysWorkaround8849(KThread& td, u32 key);
SyscallResult SysBudgetGetPtype(KThread& td, s32 pid);

} // namespace Core
