// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include "common/enum.h"
#include "common/types.h"
#include "core/kernel/mutex.h"
#include "core/kernel/queue.h"
#include "core/kernel/time.h"

namespace Core {

enum class CalloutFlags : u32 {
    None = 0x0,
    LocalAlloc = 0x0001,
    Active = 0x0002,
    Pending = 0x0004,
    Mpsafe = 0x0008,
    ReturnUnlocked = 0x0010,
    SharedLock = 0x0020,
    Deferred = 0x0040,
};
DECLARE_ENUM_FLAG_OPERATORS(CalloutFlags)

using CalloutFunc = void (*)(void*);

struct Callout : TailqEntry<Callout> {
    KernelBintime c_deadline{};
    void* c_arg{nullptr};
    CalloutFunc c_func{nullptr};
    Mtx* c_lock{nullptr};
    CalloutFlags c_flags{CalloutFlags::None};
};

void CalloutInit(Callout* c, bool mpsafe = true);
void CalloutInitMtx(Callout* c, Mtx* mtx, u32 flags = 0);

bool CalloutReset(Callout* c, s32 ticks, CalloutFunc func, void* arg);
bool CalloutResetNs(Callout* c, u64 delay_ns, CalloutFunc func, void* arg);

bool CalloutStopSafe(Callout* c, bool safe);

inline bool CalloutStop(Callout* c) {
    return CalloutStopSafe(c, false);
}

inline bool CalloutDrain(Callout* c) {
    return CalloutStopSafe(c, true);
}

inline bool CalloutIsPending(const Callout* c) {
    return True(c->c_flags & CalloutFlags::Pending);
}

inline bool CalloutIsActive(const Callout* c) {
    return True(c->c_flags & CalloutFlags::Active);
}

} // namespace Core
