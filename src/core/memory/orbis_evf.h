// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include "common/types.h"
#include "core/memory/errno.h"
#include "core/memory/syscalls.h"

namespace Core {

struct KThread;

// Matches kernel.c orbis_evf.c syscalls 538..546
SyscallResult SysEvfCreate(KThread& td, const char* name, u32 attr, u64 init_pattern);
KernelError SysEvfDelete(KThread& td, s32 id);
SyscallResult SysEvfOpen(KThread& td, const char* name);
KernelError SysEvfClose(KThread& td, s32 id);
KernelError SysEvfWait(KThread& td, s32 id, u64 bit_pattern, u32 wait_mode, u64* p_res,
                       u32* p_timeout);
KernelError SysEvfTrywait(KThread& td, s32 id, u64 bit_pattern, u32 wait_mode, u64* p_res);
KernelError SysEvfSet(KThread& td, s32 id, u64 bit_pattern);
KernelError SysEvfClear(KThread& td, s32 id, u64 bit_pattern);
KernelError SysEvfCancel(KThread& td, s32 id, u64 set_pattern, s32* p_num_wait);

} // namespace Core
