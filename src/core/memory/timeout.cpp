// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include <atomic>
#include <chrono>
#include <thread>

#include "common/thread.h"
#include "core/memory/callout.h"
#include "core/memory/thr.h"
#include "core/memory/time.h"
#include "core/memory/sleepqueue.h"

namespace Core {

namespace {

u64 MonotonicNowNs() {
    const auto now = std::chrono::steady_clock::now().time_since_epoch();
    return static_cast<u64>(std::chrono::duration_cast<std::chrono::nanoseconds>(now).count());
}

// Matches kernel.c struct callout_cpu (single-wheel userspace softclock)
struct CalloutCpu {
    Mtx cc_lock;
    Callout* cc_curr{nullptr};
    Callout* cc_next{nullptr};
    std::atomic<bool> cc_cancel{false};
    bool cc_waiting{false};
    bool cc_stopping{false};
    Tailq<Callout> cc_pending;
    std::thread cc_thread;

    CalloutCpu() {
        MtxInit(&cc_lock, "callout", nullptr, MtxSpin);
        cc_thread = std::thread([this] { SoftclockLoop(); });
    }

    ~CalloutCpu() {
        MtxLockSpin(&cc_lock);
        cc_stopping = true;
        MtxUnlockSpin(&cc_lock);

        SleepqLock(&cc_pending);
        SleepqBroadcast(&cc_pending, SleepqSleep, 0, 0);
        SleepqRelease(&cc_pending);

        if (cc_thread.joinable()) {
            cc_thread.join();
        }
    }

    // Insert callout in ascending deadline order (caller holds cc_lock).
    // Returns true if inserted at the head (new earliest deadline).
    bool InsertSortedLocked(Callout* c) {
        Callout* it = cc_pending.front();
        while (it != nullptr && it->c_deadline_ns <= c->c_deadline_ns) {
            it = it->tqe_next;
        }
        if (it == nullptr) {
            const bool was_empty = cc_pending.empty();
            cc_pending.push_back(*c);
            return was_empty;
        }
        const bool at_head = (it == cc_pending.front());
        cc_pending.insert_before(*it, *c);
        return at_head;
    }

    // Matches kernel.c softclock (0xffffffff82548ca0)
    void SoftclockLoop() {
        Common::SetCurrentThreadName("shadPS4:Softclock");
        // Ensure a KThread is attached before using Mtx / Sleepq.
        (void)CurThread();

        MtxLockSpin(&cc_lock);
        while (!cc_stopping) {
            const u64 now = MonotonicNowNs();
            Callout* c = cc_pending.front();
            if (c != nullptr && c->c_deadline_ns <= now) {
                cc_pending.remove(*c);
                const u32 c_flags = c->c_flags;
                c->c_flags = c_flags & ~CalloutPending;
                Mtx* const c_lock = c->c_lock;
                CalloutFunc const c_func = c->c_func;
                void* const c_arg = c->c_arg;

                cc_curr = c;
                cc_cancel.store(false, std::memory_order_release);
                MtxUnlockSpin(&cc_lock);

                if (c_lock != nullptr) {
                    MtxLock(c_lock);
                    if (!cc_cancel.load(std::memory_order_acquire)) {
                        cc_cancel.store(true, std::memory_order_release);
                        if (c_func != nullptr) {
                            c_func(c_arg);
                        }
                        if ((c_flags & CalloutReturnUnlocked) == 0) {
                            MtxUnlock(c_lock);
                        }
                    } else {
                        MtxUnlock(c_lock);
                    }
                } else {
                    if (c_func != nullptr) {
                        c_func(c_arg);
                    }
                }

                MtxLockSpin(&cc_lock);
                cc_curr = nullptr;
                if (cc_waiting) {
                    cc_waiting = false;
                    MtxUnlockSpin(&cc_lock);
                    SleepqLock(&cc_waiting);
                    SleepqBroadcast(&cc_waiting, SleepqSleep, 0, 0);
                    SleepqRelease(&cc_waiting);
                    MtxLockSpin(&cc_lock);
                }
                continue;
            }

            // Sleep until earliest deadline (or indefinitely if queue is empty).
            // Lock order: SleepqLock(&cc_pending) -> MtxLockSpin(&cc_lock).
            MtxUnlockSpin(&cc_lock);
            SleepqLock(&cc_pending);
            MtxLockSpin(&cc_lock);

            if (cc_stopping) {
                MtxUnlockSpin(&cc_lock);
                SleepqRelease(&cc_pending);
                MtxLockSpin(&cc_lock);
                break;
            }

            c = cc_pending.front();
            if (c == nullptr) {
                MtxUnlockSpin(&cc_lock);
                SleepqAdd(&cc_pending, nullptr, "softclock", SleepqSleep, 0);
                SleepqWait(&cc_pending, 0);
                MtxLockSpin(&cc_lock);
                continue;
            }

            const u64 cur_now = MonotonicNowNs();
            if (c->c_deadline_ns <= cur_now) {
                MtxUnlockSpin(&cc_lock);
                SleepqRelease(&cc_pending);
                MtxLockSpin(&cc_lock);
                continue;
            }

            const u64 wait_ns = c->c_deadline_ns - cur_now;
            MtxUnlockSpin(&cc_lock);
            SleepqAdd(&cc_pending, nullptr, "softclock", SleepqSleep, 0);
            SleepqSetTimeoutNs(&cc_pending, wait_ns);
            (void)SleepqTimedwait(&cc_pending, 0);
            MtxLockSpin(&cc_lock);
        }
        MtxUnlockSpin(&cc_lock);
    }
};

CalloutCpu& GetCalloutCpu() {
    static CalloutCpu cc;
    return cc;
}

} // namespace

// Matches kernel.c callout_init (0xffffffff82549bc0)
void CalloutInit(Callout* c, bool mpsafe) {
    c->tqe_next = nullptr;
    c->tqe_prev = nullptr;
    c->c_deadline_ns = 0;
    c->c_arg = nullptr;
    c->c_func = nullptr;
    c->c_lock = nullptr;
    c->c_flags = mpsafe ? CalloutReturnUnlocked : 0;
}

// Matches kernel.c _callout_init_lock (0xffffffff82549c10)
void CalloutInitMtx(Callout* c, Mtx* mtx, u32 flags) {
    c->tqe_next = nullptr;
    c->tqe_prev = nullptr;
    c->c_deadline_ns = 0;
    c->c_arg = nullptr;
    c->c_func = nullptr;
    c->c_lock = mtx;
    c->c_flags = flags & (CalloutReturnUnlocked | CalloutSharedLock);
}

// Matches kernel.c callout_reset_on (0xffffffff82549220)
bool CalloutResetNs(Callout* c, u64 delay_ns, CalloutFunc func, void* arg) {
    CalloutCpu& cc = GetCalloutCpu();
    MtxLockSpin(&cc.cc_lock);

    bool cancelled = false;
    if (cc.cc_curr == c) {
        if (c->c_lock != nullptr && !cc.cc_cancel.load(std::memory_order_acquire)) {
            cc.cc_cancel.store(true, std::memory_order_release);
            cancelled = true;
        }
        if (cc.cc_waiting) {
            MtxUnlockSpin(&cc.cc_lock);
            return cancelled;
        }
    }

    if ((c->c_flags & CalloutPending) != 0) {
        cc.cc_pending.remove(*c);
        c->c_flags &= ~(CalloutPending | CalloutActive);
        cancelled = true;
    }

    c->c_arg = arg;
    c->c_func = func;
    c->c_flags |= (CalloutPending | CalloutActive);
    c->c_deadline_ns = MonotonicNowNs() + (delay_ns == 0 ? 1ULL : delay_ns);

    const bool wake_softclock = cc.InsertSortedLocked(c);
    MtxUnlockSpin(&cc.cc_lock);

    if (wake_softclock) {
        SleepqLock(&cc.cc_pending);
        SleepqSignal(&cc.cc_pending, SleepqSleep, 0, 0);
        SleepqRelease(&cc.cc_pending);
    }
    return cancelled;
}

bool CalloutReset(Callout* c, s32 ticks, CalloutFunc func, void* arg) {
    const s32 clamped = ticks <= 0 ? 1 : ticks;
    const u64 delay_ns = static_cast<u64>(clamped) * static_cast<u64>(KernelTickUs) * 1000ULL;
    return CalloutResetNs(c, delay_ns, func, arg);
}

// Matches kernel.c _callout_stop_safe / callout_drain (0xffffffff82549650)
bool CalloutStopSafe(Callout* c, bool safe) {
    CalloutCpu& cc = GetCalloutCpu();
    bool sq_locked = false;

    for (;;) {
        MtxLockSpin(&cc.cc_lock);

        if ((c->c_flags & CalloutPending) != 0) {
            cc.cc_pending.remove(*c);
            c->c_flags &= ~(CalloutPending | CalloutActive);
            if (!safe || cc.cc_curr != c) {
                MtxUnlockSpin(&cc.cc_lock);
                if (sq_locked) {
                    SleepqRelease(&cc.cc_waiting);
                }
                return true;
            }
        }

        c->c_flags &= ~CalloutActive;
        if (cc.cc_curr != c) {
            MtxUnlockSpin(&cc.cc_lock);
            if (sq_locked) {
                SleepqRelease(&cc.cc_waiting);
            }
            return false;
        }

        if (!safe) {
            bool cancelled = false;
            if (c->c_lock != nullptr && MtxOwned(c->c_lock) &&
                !cc.cc_cancel.load(std::memory_order_acquire)) {
                cc.cc_cancel.store(true, std::memory_order_release);
                cancelled = true;
            }
            MtxUnlockSpin(&cc.cc_lock);
            return cancelled;
        }

        if (sq_locked) {
            cc.cc_waiting = true;
            MtxUnlockSpin(&cc.cc_lock);
            SleepqAdd(&cc.cc_waiting, &cc.cc_lock, "codrain", SleepqSleep, 0);
            SleepqWait(&cc.cc_waiting, 0);
            sq_locked = false;
            continue;
        }

        // Release cc_lock to acquire sleepq_lock(&cc.cc_waiting) in canonical order
        // (matching kernel.c:986350).
        MtxUnlockSpin(&cc.cc_lock);
        SleepqLock(&cc.cc_waiting);
        sq_locked = true;
    }
}

} // namespace Core
