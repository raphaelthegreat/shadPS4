// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include "core/memory/mutex.h"

#include "common/assert.h"
#include "core/memory/thr.h"
#include "core/memory/platform.h"

namespace Core {

namespace {

uintptr_t CurrentOwnerWord(KThread& td) {
    return reinterpret_cast<uintptr_t>(&td);
}

KThread* LockOwner(uintptr_t v) {
    return reinterpret_cast<KThread*>(v & ~MtxFlagMask);
}

void MtxLockSleep(Mtx* m, KThread& td) {
    const uintptr_t tid = CurrentOwnerWord(td);
    uintptr_t v = m->mtx_lock.load(std::memory_order_acquire);

    // Recursive lock by current owner (kernel.c:741848)
    if (LockOwner(v) == &td) {
        ASSERT((m->lo_flags & LoRecursable) != 0);
        ++m->mtx_recurse;
        m->mtx_lock.fetch_or(MtxRecursed, std::memory_order_relaxed);
        return;
    }

    uintptr_t expected = MtxUnowned;
    if (m->mtx_lock.compare_exchange_strong(expected, tid, std::memory_order_acquire,
                                            std::memory_order_relaxed)) {
        return;
    }

    for (;;) {
        // Brief adaptive spin before blocking (mirrors kernel.c:741868..741890)
        for (int spin = 0; spin < 40; ++spin) {
            v = m->mtx_lock.load(std::memory_order_acquire);
            if (v == MtxUnowned) {
                expected = MtxUnowned;
                if (m->mtx_lock.compare_exchange_strong(expected, tid, std::memory_order_acquire,
                                                        std::memory_order_relaxed)) {
                    return;
                }
            }
        }

        const u32 token = Platform::TurnstileTrywait(&m->mtx_futex);
        v = m->mtx_lock.load(std::memory_order_acquire);
        if (v == MtxUnowned) {
            Platform::TurnstileCancel(&m->mtx_futex);
            expected = MtxUnowned;
            if (m->mtx_lock.compare_exchange_strong(expected, tid, std::memory_order_acquire,
                                                    std::memory_order_relaxed)) {
                return;
            }
            continue;
        }

        if ((v & MtxContested) == 0) {
            if (!m->mtx_lock.compare_exchange_strong(v, v | MtxContested,
                                                     std::memory_order_acq_rel,
                                                     std::memory_order_acquire)) {
                Platform::TurnstileCancel(&m->mtx_futex);
                continue;
            }
        }

        Platform::TurnstileWait(&m->mtx_futex, token);

        expected = MtxUnowned;
        if (m->mtx_lock.compare_exchange_strong(expected, tid, std::memory_order_acquire,
                                                std::memory_order_relaxed)) {
            return;
        }
    }
}

void MtxUnlockSleep(Mtx* m) {
    // Recursive unlock (kernel.c:741990)
    if (m->mtx_recurse != 0) {
        --m->mtx_recurse;
        if (m->mtx_recurse == 0) {
            m->mtx_lock.fetch_and(~MtxRecursed, std::memory_order_relaxed);
        }
        return;
    }

    // Contended unlock: mark unowned and wake waiters (kernel.c:741980..741988)
    m->mtx_lock.store(MtxUnowned, std::memory_order_release);
    Platform::TurnstileUnpend(&m->mtx_futex);
}

} // namespace

// Matches kernel.c mtx_init (0xffffffff823e05c0)
void MtxInit(Mtx* m, const char* name, const char*, u32 opts) {
    m->lo_name = name;
    m->mtx_recurse = 0;
    m->mtx_futex.store(0, std::memory_order_relaxed);
    m->mtx_lock.store(MtxUnowned, std::memory_order_relaxed);

    u32 flags = LoInitialized;
    if ((opts & MtxSpin) != 0) {
        flags |= LoSpin;
    }
    if ((opts & MtxRecurse) != 0) {
        flags |= LoRecursable;
    }
    if ((opts & MtxQuiet) != 0) {
        flags |= LoQuiet;
    }
    if ((opts & MtxNowitness) == 0) {
        flags |= LoWitness;
    }
    m->lo_flags = flags;
}

// Matches kernel.c mtx_destroy (0xffffffff823e0640)
void MtxDestroy(Mtx* m) {
    const uintptr_t v = m->mtx_lock.load(std::memory_order_relaxed);
    if (v != MtxUnowned && v != MtxDestroyed) {
        KThread& td = CurThread();
        if (LockOwner(v) == &td && (m->lo_flags & LoSpin) == 0) {
            --td.td_locks;
        }
    }
    m->mtx_lock.store(MtxDestroyed, std::memory_order_relaxed);
    m->lo_flags &= ~LoInitialized;
}

// Matches kernel.c _mtx_lock_flags (0xffffffff823dfb30)
void MtxLock(Mtx* m) {
    KThread& td = CurThread();
    const uintptr_t tid = CurrentOwnerWord(td);
    uintptr_t expected = MtxUnowned;
    if (!m->mtx_lock.compare_exchange_strong(expected, tid, std::memory_order_acquire,
                                             std::memory_order_relaxed)) {
        MtxLockSleep(m, td);
    }
    ++td.td_locks;
}

// Matches kernel.c _mtx_unlock_flags (0xffffffff823dfd70)
void MtxUnlock(Mtx* m) {
    KThread& td = CurThread();
    --td.td_locks;
    ASSERT(td.td_locks >= 0);

    uintptr_t expected = CurrentOwnerWord(td);
    if (!m->mtx_lock.compare_exchange_strong(expected, MtxUnowned, std::memory_order_release,
                                             std::memory_order_relaxed)) {
        MtxUnlockSleep(m);
    }
}

// Matches kernel.c mtx_trylock (0xffffffff823e0140)
bool MtxTrylock(Mtx* m) {
    KThread& td = CurThread();
    const uintptr_t tid = CurrentOwnerWord(td);
    const uintptr_t v = m->mtx_lock.load(std::memory_order_acquire);

    if (LockOwner(v) == &td && (m->lo_flags & LoRecursable) != 0) {
        ++m->mtx_recurse;
        m->mtx_lock.fetch_or(MtxRecursed, std::memory_order_relaxed);
        ++td.td_locks;
        return true;
    }

    uintptr_t expected = MtxUnowned;
    if (!m->mtx_lock.compare_exchange_strong(expected, tid, std::memory_order_acquire,
                                             std::memory_order_relaxed)) {
        return false;
    }
    ++td.td_locks;
    return true;
}

bool MtxOwned(const Mtx* m) {
    KThread& td = CurThread();
    return LockOwner(m->mtx_lock.load(std::memory_order_acquire)) == &td;
}

void MtxLockSpin(Mtx* m) {
    KThread& td = CurThread();
    const uintptr_t tid = CurrentOwnerWord(td);
    uintptr_t expected = MtxUnowned;
    if (!m->mtx_lock.compare_exchange_strong(expected, tid, std::memory_order_acquire,
                                             std::memory_order_relaxed)) {
        MtxLockSleep(m, td);
    }
}

void MtxUnlockSpin(Mtx* m) {
    KThread& td = CurThread();
    uintptr_t expected = CurrentOwnerWord(td);
    if (!m->mtx_lock.compare_exchange_strong(expected, MtxUnowned, std::memory_order_release,
                                             std::memory_order_relaxed)) {
        MtxUnlockSleep(m);
    }
}

} // namespace Core
