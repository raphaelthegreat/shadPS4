// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include "common/types.h"
#include "core/memory/errno.h"
#include "core/memory/syscalls.h"

namespace Core {

struct KThread;

// Matches kernel.c orbis_sem.c syscalls 549..556
SyscallResult SysOsemCreate(KThread& td, const char* name, u32 attr, s32 init_count, s32 max_count);
KernelError SysOsemDelete(KThread& td, s32 id);
SyscallResult SysOsemOpen(KThread& td, const char* name);
KernelError SysOsemClose(KThread& td, s32 id);
KernelError SysOsemWait(KThread& td, s32 id, s32 need_count, u32* p_timeout);
KernelError SysOsemTrywait(KThread& td, s32 id, s32 need_count);
KernelError SysOsemPost(KThread& td, s32 id, s32 signal_count);
KernelError SysOsemCancel(KThread& td, s32 id, s32 set_count, s32* p_num_wait_threads);

} // namespace Core
