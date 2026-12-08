// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include "common/enum.h"
#include "common/types.h"
#include "core/kernel/errno.h"
#include "core/kernel/queue.h"
#include "core/kernel/time.h"

namespace Core {

enum class HrtFlags : u32 {
    None = 0x0,
    Oneshot = 0x01,
    Periodic = 0x02,
    Pending = 0x04,
    Fired = 0x08,
    Stopping = 0x10,
};
DECLARE_ENUM_FLAG_OPERATORS(HrtFlags)

using HrTimerCallback = void (*)(void*);

struct HrCallout : TailqEntry<HrCallout> {
    KernelBintime deadline{};
    KernelBintime period{};
    HrtFlags flags{HrtFlags::None};
    HrTimerCallback callback{nullptr};
    void* arg{nullptr};
};

KernelError HrtStart(HrCallout* hr_callout, const KernelBintime* hr_time);
s32 HrtStop(HrCallout* hr_callout);
u32 HrtProcessed(HrCallout* hr_callout);
bool HrtIsFired(const HrCallout* hr_callout);

} // namespace Core
