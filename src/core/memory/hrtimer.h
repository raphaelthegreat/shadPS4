// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include "common/types.h"
#include "core/memory/errno.h"
#include "core/memory/queue.h"

namespace Core {

struct KernelBintime {
    s64 sec;
    u64 frac;
};
static_assert(sizeof(KernelBintime) == 16);

// Matches kernel.c t_hr_callout flags (hrt_start / hrt_stop / hrt_processed)
constexpr u32 HrtOneshot = 0x01;
constexpr u32 HrtPeriodic = 0x02;
constexpr u32 HrtPending = 0x04;
constexpr u32 HrtFired = 0x08;
constexpr u32 HrtStopping = 0x10;

using HrTimerCallback = void (*)(void*);

// Matches kernel.c struct t_hr_callout (609578..609875)
struct HrCallout : TailqEntry<HrCallout> {
    KernelBintime deadline{};
    KernelBintime period{};
    u32 flags{0};
    HrTimerCallback callback{nullptr};
    void* arg{nullptr};
};

// Matches kernel.c hrt_start / hrt_stop / hrt_processed (0xffffffff82314de0..0xffffffff823151e0)
KernelError HrtStart(HrCallout* hr_callout, const KernelBintime* hr_time);
s32 HrtStop(HrCallout* hr_callout);
u32 HrtProcessed(HrCallout* hr_callout);
bool HrtIsFired(const HrCallout* hr_callout);

} // namespace Core
