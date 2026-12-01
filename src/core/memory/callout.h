// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include "common/types.h"
#include "core/memory/mutex.h"
#include "core/memory/queue.h"

namespace Core {

// Matches FreeBSD <sys/callout.h> / kernel.c kern_timeout.c flags
constexpr u32 CalloutLocalAlloc = 0x0001;
constexpr u32 CalloutActive = 0x0002;
constexpr u32 CalloutPending = 0x0004;
constexpr u32 CalloutMpsafe = 0x0008;
constexpr u32 CalloutReturnUnlocked = 0x0010;
constexpr u32 CalloutSharedLock = 0x0020;
constexpr u32 CalloutDeferred = 0x0040;

using CalloutFunc = void (*)(void*);

// Matches FreeBSD struct callout (kernel.c t_callout).
struct Callout : TailqEntry<Callout> {
    u64 c_deadline_ns{0};
    void* c_arg{nullptr};
    CalloutFunc c_func{nullptr};
    Mtx* c_lock{nullptr};
    u32 c_flags{0};
};

// Matches kernel.c callout_init / _callout_init_lock
void CalloutInit(Callout* c, bool mpsafe = true);
void CalloutInitMtx(Callout* c, Mtx* mtx, u32 flags = 0);

// Matches kernel.c callout_reset_on (tick-based and nanosecond precision)
bool CalloutReset(Callout* c, s32 ticks, CalloutFunc func, void* arg);
bool CalloutResetNs(Callout* c, u64 delay_ns, CalloutFunc func, void* arg);

// Matches kernel.c _callout_stop_safe / callout_drain (0xffffffff82549650)
bool CalloutStopSafe(Callout* c, bool safe);

inline bool CalloutStop(Callout* c) {
    return CalloutStopSafe(c, false);
}

inline bool CalloutDrain(Callout* c) {
    return CalloutStopSafe(c, true);
}

inline bool CalloutIsPending(const Callout* c) {
    return (c->c_flags & CalloutPending) != 0;
}

inline bool CalloutIsActive(const Callout* c) {
    return (c->c_flags & CalloutActive) != 0;
}

} // namespace Core
