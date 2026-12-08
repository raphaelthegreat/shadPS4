// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include "common/types.h"
#include "core/kernel/errno.h"

namespace Core {

struct KThread;

KernelError KernIoctl(KThread& td, s32 fd, u64 com, void* data);
KernelError SysIoctl(KThread& td, s32 fd, u64 com, void* data);

} // namespace Core
