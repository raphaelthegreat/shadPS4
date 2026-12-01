// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <atomic>
#include <cstdint>

#include "common/types.h"

namespace Core {

struct KThread;

// Matches FreeBSD <sys/mutex.h> / kernel.c kern_mutex.c flags
constexpr u32 MtxDef = 0x00000000;
constexpr u32 MtxSpin = 0x00000001;
constexpr u32 MtxRecurse = 0x00000004;
constexpr u32 MtxNowitness = 0x00000008;
constexpr u32 MtxNoprofile = 0x00000010;
constexpr u32 MtxQuiet = 0x00000020;

// Matches FreeBSD <sys/lock.h> lo_flags bits set by mtx_init (kernel.c:742396)
constexpr u32 LoInitialized = 0x00010000;
constexpr u32 LoWitness = 0x00020000;
constexpr u32 LoQuiet = 0x00040000;
constexpr u32 LoRecursable = 0x00080000;
constexpr u32 LoSleepable = 0x00100000;
constexpr u32 LoSpin = 0x01000000;

// Matches kernel.c mtx_lock sentinel/flag bits
constexpr uintptr_t MtxRecursed = 0x1;
constexpr uintptr_t MtxContested = 0x2;
constexpr uintptr_t MtxUnowned = 0x4;
constexpr uintptr_t MtxDestroyed = 0x6;
constexpr uintptr_t MtxFlagMask = 0x7;

// Matches FreeBSD struct mtx (kernel.c kern_mutex.c).
// POD layout suitable for placement in shared kernel memory.
struct Mtx {
    const char* lo_name{};
    u32 lo_flags{};
    u32 mtx_recurse{};
    std::atomic<u32> mtx_futex{0};
    u32 pad{};
    std::atomic<uintptr_t> mtx_lock{MtxUnowned};
};

// Matches kernel.c mtx_init / mtx_destroy / _mtx_lock_flags / _mtx_unlock_flags / mtx_trylock
void MtxInit(Mtx* m, const char* name, const char* type = nullptr, u32 opts = MtxDef);
void MtxDestroy(Mtx* m);
void MtxLock(Mtx* m);
void MtxUnlock(Mtx* m);
bool MtxTrylock(Mtx* m);
bool MtxOwned(const Mtx* m);

// Spin-mutex variants (kernel.c _mutex_lock_flags / _mutex_unlock_flags)
void MtxLockSpin(Mtx* m);
void MtxUnlockSpin(Mtx* m);

} // namespace Core
