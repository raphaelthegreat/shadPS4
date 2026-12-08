// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include <thread>

#include "common/assert.h"
#include "core/kernel/sleepqueue.h"
#include "core/kernel/sx.h"
#include "core/kernel/thr.h"

namespace Core {

static_assert(alignof(KThread) >= 16, "KThread must be 16-byte aligned for sx_lock flag bits");

namespace {

constexpr u32 SxSpinRetries = 10;
constexpr u32 SxSpinLoops = 64;

uintptr_t CurrentOwnerWord(KThread& td) {
    return reinterpret_cast<uintptr_t>(&td);
}

bool IsOwnedExclusive(uintptr_t v, KThread& td) {
    // Masks out SharedWaiters | ExclusiveWaiters | Recursed, keeping Shared bit to reject shared
    // lock states.
    return (v & ~(SxLockFlagMask & ~SxLockShared)) == CurrentOwnerWord(td);
}

uintptr_t SharersCount(uintptr_t v) {
    return (v & ~SxLockFlagMask) >> SxSharersShift;
}

KernelError SxXLockHard(Sx* sx, KThread& td, SxOpts opts) {
    const uintptr_t tid = CurrentOwnerWord(td);

    if (IsOwnedExclusive(sx->sx_lock.load(std::memory_order_relaxed), td)) {
        ASSERT(True(sx->lo_flags & LoFlags::Recursable));
        ++sx->sx_recurse;
        sx->sx_lock.fetch_or(SxLockRecursed, std::memory_order_relaxed);
        return KernelError::Ok;
    }

    const bool interruptible = True(opts & SxOpts::Interruptible);
    const bool no_adaptive = True(sx->lo_flags & LoFlags::NoAdaptive);
    u32 spintries = 0;

    for (;;) {
        uintptr_t expected = SxLockUnlocked;
        if (sx->sx_lock.compare_exchange_strong(expected, tid, std::memory_order_acquire,
                                                std::memory_order_relaxed)) {
            return KernelError::Ok;
        }

        uintptr_t x = sx->sx_lock.load(std::memory_order_acquire);
        if (!no_adaptive && spintries < SxSpinRetries) {
            ++spintries;
            if ((x & SxLockShared) != 0 && SharersCount(x) > 0) {
                for (u32 i = 0; i < SxSpinLoops; ++i) {
                    x = sx->sx_lock.load(std::memory_order_relaxed);
                    if ((x & SxLockShared) == 0 || SharersCount(x) == 0) {
                        break;
                    }
                    std::this_thread::yield();
                }
                continue;
            }
        }

        SleepqLock(sx);
        x = sx->sx_lock.load(std::memory_order_acquire);

        if (x == SxLockUnlocked) {
            SleepqRelease(sx);
            continue;
        }

        if (x == (SxLockUnlocked | SxLockExclusiveWaiters)) {
            expected = SxLockUnlocked | SxLockExclusiveWaiters;
            const bool ok = sx->sx_lock.compare_exchange_strong(
                expected, tid | SxLockExclusiveWaiters, std::memory_order_acquire,
                std::memory_order_relaxed);
            SleepqRelease(sx);
            if (ok) {
                return KernelError::Ok;
            }
            continue;
        }

        if ((x & SxLockExclusiveWaiters) == 0) {
            if (!sx->sx_lock.compare_exchange_strong(x, x | SxLockExclusiveWaiters,
                                                     std::memory_order_acq_rel,
                                                     std::memory_order_relaxed)) {
                SleepqRelease(sx);
                continue;
            }
        }

        const u32 sq_flags = SleepqSx | (interruptible ? SleepqInterruptible : 0u);
        SleepqAdd(sx, nullptr, sx->lo_name, sq_flags, 0);
        if (interruptible) {
            const KernelError err = SleepqWaitSig(sx, 0);
            if (err != KernelError::Ok) {
                return err;
            }
        } else {
            SleepqWait(sx, 0);
        }
    }
}

void SxXUnlockHard(Sx* sx, KThread& td) {
    if (IsOwnedExclusive(sx->sx_lock.load(std::memory_order_relaxed), td) && sx->sx_recurse != 0) {
        if (--sx->sx_recurse == 0) {
            sx->sx_lock.fetch_and(~SxLockRecursed, std::memory_order_relaxed);
        }
        return;
    }

    SleepqLock(sx);
    s32 queue = 0;
    uintptr_t x = SxLockUnlocked;
    const uintptr_t cur = sx->sx_lock.load(std::memory_order_relaxed);
    if ((cur & SxLockSharedWaiters) != 0) {
        if (SleepQueue* sq = SleepqLookup(sx); sq && sq->sq_blockedcnt[1] != 0) {
            queue = 1;
            x |= (cur & SxLockExclusiveWaiters);
        }
    }
    sx->sx_lock.store(x, std::memory_order_release);
    SleepqBroadcast(sx, SleepqSx, 0, queue);
    SleepqRelease(sx);
}

KernelError SxSLockHard(Sx* sx, SxOpts opts) {
    const bool interruptible = True(opts & SxOpts::Interruptible);
    const bool no_adaptive = True(sx->lo_flags & LoFlags::NoAdaptive);
    u32 spintries = 0;

    for (;;) {
        uintptr_t x = sx->sx_lock.load(std::memory_order_acquire);
        if ((x & SxLockShared) != 0) {
            if (sx->sx_lock.compare_exchange_strong(x, x + SxOneSharer, std::memory_order_acquire,
                                                    std::memory_order_relaxed)) {
                return KernelError::Ok;
            }
            continue;
        }

        if (!no_adaptive && spintries < SxSpinRetries) {
            ++spintries;
            const uintptr_t owner = x & ~SxLockFlagMask;
            for (u32 i = 0; i < SxSpinLoops; ++i) {
                x = sx->sx_lock.load(std::memory_order_relaxed);
                if ((x & SxLockShared) != 0 || (x & ~SxLockFlagMask) != owner) {
                    break;
                }
                std::this_thread::yield();
            }
            continue;
        }

        SleepqLock(sx);
        x = sx->sx_lock.load(std::memory_order_acquire);
        if ((x & SxLockShared) != 0) {
            SleepqRelease(sx);
            continue;
        }

        if ((x & SxLockSharedWaiters) == 0) {
            if (!sx->sx_lock.compare_exchange_strong(x, x | SxLockSharedWaiters,
                                                     std::memory_order_acq_rel,
                                                     std::memory_order_relaxed)) {
                SleepqRelease(sx);
                continue;
            }
        }

        const u32 sq_flags = SleepqSx | (interruptible ? SleepqInterruptible : 0u);
        SleepqAdd(sx, nullptr, sx->lo_name, sq_flags, 1);
        if (interruptible) {
            const KernelError err = SleepqWaitSig(sx, 0);
            if (err != KernelError::Ok) {
                return err;
            }
        } else {
            SleepqWait(sx, 0);
        }
    }
}

void SxSUnlockHard(Sx* sx) {
    for (;;) {
        uintptr_t x = sx->sx_lock.load(std::memory_order_acquire);
        if (SharersCount(x) > 1) {
            if (sx->sx_lock.compare_exchange_strong(x, x - SxOneSharer, std::memory_order_release,
                                                    std::memory_order_relaxed)) {
                return;
            }
            continue;
        }

        if ((x & SxLockExclusiveWaiters) == 0) {
            uintptr_t expected = SxOneSharer | SxLockShared;
            if (sx->sx_lock.compare_exchange_strong(expected, SxLockUnlocked,
                                                    std::memory_order_release,
                                                    std::memory_order_relaxed)) {
                return;
            }
            continue;
        }

        SleepqLock(sx);
        uintptr_t expected = SxOneSharer | SxLockShared | SxLockExclusiveWaiters;
        if (sx->sx_lock.compare_exchange_strong(expected, SxLockUnlocked, std::memory_order_release,
                                                std::memory_order_relaxed)) {
            SleepqBroadcast(sx, SleepqSx, 0, 0);
            SleepqRelease(sx);
            return;
        }
        SleepqRelease(sx);
    }
}

} // namespace

void SxInitFlags(Sx* sx, const char* description, SxOpts opts) {
    sx->lo_name = description;
    sx->sx_recurse = 0;
    sx->sx_lock.store(SxLockUnlocked, std::memory_order_relaxed);

    LoFlags flags = LoFlags::Initialized | LoFlags::Sleepable;
    if (True(opts & SxOpts::DupOk)) {
        flags |= LoFlags::DupOk;
    }
    if (True(opts & SxOpts::NoProfile)) {
        flags |= LoFlags::NoProfile;
    }
    if (False(opts & SxOpts::NoWitness)) {
        flags |= LoFlags::Witness;
    }
    if (True(opts & SxOpts::Quiet)) {
        flags |= LoFlags::Quiet;
    }
    if (True(opts & SxOpts::NoAdaptive)) {
        flags |= LoFlags::NoAdaptive;
    }
    if (True(opts & SxOpts::Recurse)) {
        flags |= LoFlags::Recursable;
    }
    sx->lo_flags = flags;
}

void SxInit(Sx* sx, const char* description) {
    SxInitFlags(sx, description, SxOpts::Default);
}

void SxDestroy(Sx* sx) {
    sx->sx_lock.store(SxLockDestroyed, std::memory_order_relaxed);
    sx->lo_flags &= ~LoFlags::Initialized;
}

KernelError SxSLock(Sx* sx, SxOpts opts) {
    uintptr_t x = sx->sx_lock.load(std::memory_order_acquire);
    if ((x & SxLockShared) == 0 ||
        !sx->sx_lock.compare_exchange_strong(x, x + SxOneSharer, std::memory_order_acquire,
                                             std::memory_order_relaxed)) {
        const KernelError err = SxSLockHard(sx, opts);
        if (err != KernelError::Ok) {
            return err;
        }
    }
    ++CurThread().td_slp_locks;
    return KernelError::Ok;
}

bool SxTrySLock(Sx* sx) {
    for (;;) {
        uintptr_t x = sx->sx_lock.load(std::memory_order_acquire);
        if ((x & SxLockShared) == 0) {
            return false;
        }
        if (sx->sx_lock.compare_exchange_strong(x, x + SxOneSharer, std::memory_order_acquire,
                                                std::memory_order_relaxed)) {
            ++CurThread().td_slp_locks;
            return true;
        }
    }
}

KernelError SxXLock(Sx* sx, SxOpts opts) {
    KThread& td = CurThread();
    const uintptr_t tid = CurrentOwnerWord(td);
    uintptr_t expected = SxLockUnlocked;
    if (!sx->sx_lock.compare_exchange_strong(expected, tid, std::memory_order_acquire,
                                             std::memory_order_relaxed)) {
        const KernelError err = SxXLockHard(sx, td, opts);
        if (err != KernelError::Ok) {
            return err;
        }
    }
    ++td.td_slp_locks;
    return KernelError::Ok;
}

bool SxTryXLock(Sx* sx) {
    KThread& td = CurThread();
    const uintptr_t tid = CurrentOwnerWord(td);
    if (IsOwnedExclusive(sx->sx_lock.load(std::memory_order_relaxed), td) &&
        True(sx->lo_flags & LoFlags::Recursable)) {
        ++sx->sx_recurse;
        sx->sx_lock.fetch_or(SxLockRecursed, std::memory_order_relaxed);
        ++td.td_slp_locks;
        return true;
    }

    uintptr_t expected = SxLockUnlocked;
    if (!sx->sx_lock.compare_exchange_strong(expected, tid, std::memory_order_acquire,
                                             std::memory_order_relaxed)) {
        return false;
    }
    ++td.td_slp_locks;
    return true;
}

void SxSUnlock(Sx* sx) {
    KThread& td = CurThread();
    --td.td_slp_locks;
    ASSERT(td.td_slp_locks >= 0);

    uintptr_t x = sx->sx_lock.load(std::memory_order_acquire);
    if (x == (SxOneSharer | SxLockShared | SxLockExclusiveWaiters) ||
        !sx->sx_lock.compare_exchange_strong(x, x - SxOneSharer, std::memory_order_release,
                                             std::memory_order_relaxed)) {
        SxSUnlockHard(sx);
    }
}

void SxXUnlock(Sx* sx) {
    KThread& td = CurThread();
    --td.td_slp_locks;
    ASSERT(td.td_slp_locks >= 0);

    uintptr_t expected = CurrentOwnerWord(td);
    if (!sx->sx_lock.compare_exchange_strong(expected, SxLockUnlocked, std::memory_order_release,
                                             std::memory_order_relaxed)) {
        SxXUnlockHard(sx, td);
    }
}

void SxUnlock(Sx* sx) {
    if (SxXLocked(sx)) {
        SxXUnlock(sx);
    } else {
        SxSUnlock(sx);
    }
}

bool SxTryUpgrade(Sx* sx) {
    KThread& td = CurThread();
    const uintptr_t excl_waiters =
        sx->sx_lock.load(std::memory_order_relaxed) & SxLockExclusiveWaiters;
    uintptr_t expected = SxOneSharer | SxLockShared | excl_waiters;
    return sx->sx_lock.compare_exchange_strong(expected, CurrentOwnerWord(td) | excl_waiters,
                                               std::memory_order_acq_rel,
                                               std::memory_order_relaxed);
}

void SxDowngrade(Sx* sx) {
    ASSERT(sx->sx_recurse == 0);

    uintptr_t x = sx->sx_lock.load(std::memory_order_relaxed);
    if ((x & SxLockSharedWaiters) == 0) {
        const uintptr_t downgraded = SxOneSharer | SxLockShared | (x & SxLockExclusiveWaiters);
        if (sx->sx_lock.compare_exchange_strong(x, downgraded, std::memory_order_release,
                                                std::memory_order_relaxed)) {
            return;
        }
    }

    SleepqLock(sx);
    x = sx->sx_lock.load(std::memory_order_relaxed);
    sx->sx_lock.store(SxOneSharer | SxLockShared | (x & SxLockExclusiveWaiters),
                      std::memory_order_release);
    if ((x & SxLockSharedWaiters) != 0) {
        SleepqBroadcast(sx, SleepqSx, 0, 1);
    }
    SleepqRelease(sx);
}

bool SxXLocked(const Sx* sx) {
    return IsOwnedExclusive(sx->sx_lock.load(std::memory_order_relaxed), CurThread());
}

} // namespace Core
