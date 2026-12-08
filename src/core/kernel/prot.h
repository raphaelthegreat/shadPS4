// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include "common/types.h"
#include "core/kernel/errno.h"
#include "core/kernel/syscalls.h"

namespace Core {

struct KThread;

SyscallResult SysGetPid(KThread& td);
SyscallResult SysIsInSandbox(KThread& td);
KernelError SysGetAuthInfo(KThread& td, s32 pid, void* info);

} // namespace Core
