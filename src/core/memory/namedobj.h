// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include "common/types.h"
#include "core/memory/errno.h"
#include "core/memory/syscalls.h"

namespace Core {

struct KThread;

SyscallResult SysNamedObjCreate(KThread& td, const char* name, void* obj, u32 otype);
KernelError SysNamedObjDelete(KThread& td, s32 id, u32 otype);

} // namespace Core
