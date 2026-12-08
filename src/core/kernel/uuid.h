// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <cstddef>
#include "common/types.h"
#include "core/kernel/errno.h"

namespace Core {

struct KThread;

struct KernelUuid {
    u32 time_low;
    u16 time_mid;
    u16 time_hi_and_version;
    u8 clock_seq_hi_and_reserved;
    u8 clock_seq_low;
    u8 node[6];
};
static_assert(sizeof(KernelUuid) == 16);

void KernUuidgen(KernelUuid* store, size_t count);
KernelError SysUuidgen(KThread& td, KernelUuid* store, s32 count);

} // namespace Core
