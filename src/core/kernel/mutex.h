// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <atomic>
#include <cstdint>

#include "common/enum.h"
#include "common/types.h"

namespace Core {

struct KThread;

enum class MtxOpts : u32 {
    Def = 0x00000000u,
    Spin = 0x00000001u,
    Recurse = 0x00000004u,
    Nowitness = 0x00000008u,
    Noprofile = 0x00000010u,
    Quiet = 0x00000020u,
};
DECLARE_ENUM_FLAG_OPERATORS(MtxOpts)

enum class LoFlags : u32 {
    None = 0x00000000u,
    NoAdaptive = 0x00000010u,
    Initialized = 0x00010000u,
    Witness = 0x00020000u,
    Quiet = 0x00040000u,
    Recursable = 0x00080000u,
    Sleepable = 0x00100000u,
    DupOk = 0x00400000u,
    Spin = 0x01000000u,
    NoProfile = 0x10000000u,
};
DECLARE_ENUM_FLAG_OPERATORS(LoFlags)

constexpr uintptr_t MtxRecursed = 0x1;
constexpr uintptr_t MtxContested = 0x2;
constexpr uintptr_t MtxUnowned = 0x4;
constexpr uintptr_t MtxDestroyed = 0x6;
constexpr uintptr_t MtxFlagMask = 0x7;

struct Mtx {
    const char* lo_name{};
    LoFlags lo_flags{LoFlags::None};
    u32 mtx_recurse{};
    std::atomic<u32> mtx_futex{0};
    u32 pad{};
    std::atomic<uintptr_t> mtx_lock{MtxUnowned};
};

void MtxInit(Mtx* m, const char* name, const char* type = nullptr, MtxOpts opts = MtxOpts::Def);
void MtxDestroy(Mtx* m);
void MtxLock(Mtx* m);
void MtxUnlock(Mtx* m);
bool MtxTrylock(Mtx* m);
bool MtxOwned(const Mtx* m);

void MtxLockSpin(Mtx* m);
void MtxUnlockSpin(Mtx* m);

} // namespace Core
