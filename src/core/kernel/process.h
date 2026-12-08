// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include "common/types.h"
#include "core/kernel/errno.h"

namespace Core {

struct KThread;

KernelError SysRandomizedPath(KThread& td, const char* p_src, char* p_dst, u64* p_len);

} // namespace Core
