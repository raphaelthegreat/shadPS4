// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include "common/assert.h"
#include "core/kernel/mutex.h"
#include "core/kernel/platform.h"
#include "core/kernel/thr.h"

namespace Core {

namespace {

uintptr_t CurrentOwnerWord(KThread& td) {
    return reinterpret_cast<uintptr_t>(&td);
}

KThread* LockOwner(uintptr_t v) {
    return reinterpret_cast<KThread*>(v & ~MtxFlagMask);
}

void MtxLockSleep(Mtx* m, KThread& td) {
    const auto tid = CurrentOwnerWord(td);
    auto v = m->mtx_lock.load(std::memory_order_acquire);

    if (LockOwner(v) == &td) {
        ASSERT(True(m->lo_flags & LoFlags::Recursable));
        ++m->mtx_recurse;
        m->mtx_lock.fetch_or(MtxRecursed, std::memory_order_relaxed);
        return;
    }

    auto expected = MtxUnowned;
    if (m->mtx_lock.compare_exchange_strong(expected, tid, std::memory_order_acquire,
                                            std::memory_order_relaxed)) {
        return;
    }

    for (;;) {
        // Brief adaptive spin before blocking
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
            if (!m->mtx_lock.compare_exchange_strong(v, v | MtxContested, std::memory_order_acq_rel,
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
    if (m->mtx_recurse != 0) {
        --m->mtx_recurse;
        if (m->mtx_recurse == 0) {
            m->mtx_lock.fetch_and(~MtxRecursed, std::memory_order_relaxed);
        }
        return;
    }

    m->mtx_lock.store(MtxUnowned, std::memory_order_release);
    Platform::TurnstileUnpend(&m->mtx_futex);
}

} // namespace

void MtxInit(Mtx* m, const char* name, const char*, MtxOpts opts) {
    m->lo_name = name;
    m->mtx_recurse = 0;
    m->mtx_futex.store(0, std::memory_order_relaxed);
    m->mtx_lock.store(MtxUnowned, std::memory_order_relaxed);

    LoFlags flags = LoFlags::Initialized;
    if (True(opts & MtxOpts::Spin)) {
        flags |= LoFlags::Spin;
    }
    if (True(opts & MtxOpts::Recurse)) {
        flags |= LoFlags::Recursable;
    }
    if (True(opts & MtxOpts::Quiet)) {
        flags |= LoFlags::Quiet;
    }
    if (False(opts & MtxOpts::Nowitness)) {
        flags |= LoFlags::Witness;
    }
    m->lo_flags = flags;
}

void MtxDestroy(Mtx* m) {
    const auto v = m->mtx_lock.load(std::memory_order_relaxed);
    if (v != MtxUnowned && v != MtxDestroyed) {
        KThread& td = CurThread();
        if (LockOwner(v) == &td && False(m->lo_flags & LoFlags::Spin)) {
            --td.td_locks;
        }
    }
    m->mtx_lock.store(MtxDestroyed, std::memory_order_relaxed);
    m->lo_flags &= ~LoFlags::Initialized;
}

void MtxLock(Mtx* m) {
    KThread& td = CurThread();
    const auto tid = CurrentOwnerWord(td);
    auto expected = MtxUnowned;
    if (!m->mtx_lock.compare_exchange_strong(expected, tid, std::memory_order_acquire,
                                             std::memory_order_relaxed)) {
        MtxLockSleep(m, td);
    }
    ++td.td_locks;
}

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

bool MtxTrylock(Mtx* m) {
    KThread& td = CurThread();
    const uintptr_t tid = CurrentOwnerWord(td);
    const uintptr_t v = m->mtx_lock.load(std::memory_order_acquire);

    if (LockOwner(v) == &td && True(m->lo_flags & LoFlags::Recursable)) {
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
