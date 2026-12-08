// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <atomic>
#include <cstdint>

#include "common/enum.h"
#include "common/types.h"
#include "core/kernel/errno.h"
#include "core/kernel/mutex.h"

namespace Core {

enum class SxOpts : u32 {
    Default = 0x00000000u,
    DupOk = 0x00000001u,
    NoProfile = 0x00000002u,
    NoWitness = 0x00000004u,
    Quiet = 0x00000008u,
    NoAdaptive = 0x00000010u,
    Recurse = 0x00000020u,
    Interruptible = 0x00000040u,
};
DECLARE_ENUM_FLAG_OPERATORS(SxOpts)

constexpr uintptr_t SxLockShared = 0x01;
constexpr uintptr_t SxLockSharedWaiters = 0x02;
constexpr uintptr_t SxLockExclusiveWaiters = 0x04;
constexpr uintptr_t SxLockRecursed = 0x08;
constexpr uintptr_t SxLockFlagMask =
    SxLockShared | SxLockSharedWaiters | SxLockExclusiveWaiters | SxLockRecursed;

constexpr u32 SxSharersShift = 4;
constexpr uintptr_t SxOneSharer = uintptr_t{1} << SxSharersShift;
constexpr uintptr_t SxLockUnlocked = SxLockShared;
constexpr uintptr_t SxLockDestroyed = SxLockSharedWaiters | SxLockExclusiveWaiters;

struct Sx {
    const char* lo_name{};
    LoFlags lo_flags{LoFlags::None};
    u32 sx_recurse{};
    std::atomic<uintptr_t> sx_lock{SxLockUnlocked};
};

void SxInitFlags(Sx* sx, const char* description, SxOpts opts = SxOpts::Default);
void SxInit(Sx* sx, const char* description);
void SxDestroy(Sx* sx);

KernelError SxSLock(Sx* sx, SxOpts opts = SxOpts::Default);
bool SxTrySLock(Sx* sx);
KernelError SxXLock(Sx* sx, SxOpts opts = SxOpts::Default);
bool SxTryXLock(Sx* sx);

void SxSUnlock(Sx* sx);
void SxXUnlock(Sx* sx);
void SxUnlock(Sx* sx);

bool SxTryUpgrade(Sx* sx);
void SxDowngrade(Sx* sx);
bool SxXLocked(const Sx* sx);

} // namespace Core
