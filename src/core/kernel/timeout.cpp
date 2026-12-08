// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include <atomic>
#include <thread>

#include "common/thread.h"
#include "core/kernel/callout.h"
#include "core/kernel/thr.h"
#include "core/kernel/time.h"
#include "core/kernel/sleepqueue.h"

namespace Core {

namespace {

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
        MtxInit(&cc_lock, "callout", nullptr, MtxOpts::Spin);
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
        while (it != nullptr && !BintimeLess(c->c_deadline, it->c_deadline)) {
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
            KernelBintime now{};
            BinUptime(&now);
            Callout* c = cc_pending.front();
            if (c != nullptr && !BintimeLess(now, c->c_deadline)) {
                cc_pending.remove(*c);
                const auto c_flags = c->c_flags;
                c->c_flags = c_flags & ~CalloutFlags::Pending;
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
                        if (False(c_flags & CalloutFlags::ReturnUnlocked)) {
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

            KernelBintime cur_now{};
            BinUptime(&cur_now);
            if (!BintimeLess(cur_now, c->c_deadline)) {
                MtxUnlockSpin(&cc_lock);
                SleepqRelease(&cc_pending);
                MtxLockSpin(&cc_lock);
                continue;
            }

            const u64 diff_ns = BintimeDiffNs(c->c_deadline, cur_now);
            const u64 wait_ns = diff_ns > 0 ? diff_ns : 1ULL;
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

void CalloutInit(Callout* c, bool mpsafe) {
    c->tqe_next = nullptr;
    c->tqe_prev = nullptr;
    c->c_deadline = {};
    c->c_arg = nullptr;
    c->c_func = nullptr;
    c->c_lock = nullptr;
    c->c_flags = mpsafe ? CalloutFlags::ReturnUnlocked : CalloutFlags::None;
}

void CalloutInitMtx(Callout* c, Mtx* mtx, CalloutFlags flags) {
    c->tqe_next = nullptr;
    c->tqe_prev = nullptr;
    c->c_deadline = {};
    c->c_arg = nullptr;
    c->c_func = nullptr;
    c->c_lock = mtx;
    c->c_flags = flags & (CalloutFlags::ReturnUnlocked | CalloutFlags::SharedLock);
}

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

    if (True(c->c_flags & CalloutFlags::Pending)) {
        cc.cc_pending.remove(*c);
        c->c_flags &= ~(CalloutFlags::Pending | CalloutFlags::Active);
        cancelled = true;
    }

    c->c_arg = arg;
    c->c_func = func;
    c->c_flags |= (CalloutFlags::Pending | CalloutFlags::Active);
    const u64 clamped_ns = delay_ns == 0 ? 1ULL : delay_ns;
    const KernelTimespec delay_ts{
        .tv_sec = static_cast<s64>(clamped_ns / 1'000'000'000ULL),
        .tv_nsec = static_cast<s64>(clamped_ns % 1'000'000'000ULL),
    };
    KernelBintime delay_bt{};
    TimespecToBintime(&delay_ts, &delay_bt);
    BinUptime(&c->c_deadline);
    BintimeAdd(&c->c_deadline, &delay_bt);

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

bool CalloutStopSafe(Callout* c, bool safe) {
    CalloutCpu& cc = GetCalloutCpu();
    bool sq_locked = false;

    for (;;) {
        MtxLockSpin(&cc.cc_lock);

        if (True(c->c_flags & CalloutFlags::Pending)) {
            cc.cc_pending.remove(*c);
            c->c_flags &= ~(CalloutFlags::Pending | CalloutFlags::Active);
            if (!safe || cc.cc_curr != c) {
                MtxUnlockSpin(&cc.cc_lock);
                if (sq_locked) {
                    SleepqRelease(&cc.cc_waiting);
                }
                return true;
            }
        }

        c->c_flags &= ~CalloutFlags::Active;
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

        MtxUnlockSpin(&cc.cc_lock);
        SleepqLock(&cc.cc_waiting);
        sq_locked = true;
    }
}

} // namespace Core
