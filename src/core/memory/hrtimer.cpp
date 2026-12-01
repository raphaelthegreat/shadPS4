// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include <chrono>
#include <thread>

#include "common/thread.h"
#include "core/memory/hrtimer.h"
#include "core/memory/thr.h"
#include "core/memory/mutex.h"
#include "core/memory/sleepqueue.h"

namespace Core {

namespace {

KernelBintime BinUptime() {
    const auto now = std::chrono::steady_clock::now().time_since_epoch();
    const u64 ns =
        static_cast<u64>(std::chrono::duration_cast<std::chrono::nanoseconds>(now).count());
    const s64 sec = static_cast<s64>(ns / 1'000'000'000ULL);
    const u64 rem_ns = ns % 1'000'000'000ULL;
    // Matches bintime frac = nsec * (2^64 / 10^9) = nsec * 18446744073ULL
    const u64 frac = rem_ns * 0x44b82fa09ULL;
    return KernelBintime{.sec = sec, .frac = frac};
}

KernelBintime BintimeAdd(const KernelBintime& a, const KernelBintime& b) {
    KernelBintime res{};
    res.frac = a.frac + b.frac;
    res.sec = a.sec + b.sec + (res.frac < a.frac ? 1 : 0);
    return res;
}

bool BintimeLess(const KernelBintime& a, const KernelBintime& b) {
    return (a.sec != b.sec) ? (a.sec < b.sec) : (a.frac < b.frac);
}

u64 BintimeDiffNs(const KernelBintime& target, const KernelBintime& now) {
    if (!BintimeLess(now, target)) {
        return 0;
    }
    s64 sec = target.sec - now.sec;
    u64 frac = target.frac - now.frac;
    if (target.frac < now.frac) {
        --sec;
    }
    const u64 nsec =
        static_cast<u64>((static_cast<unsigned __int128>(frac) * 1'000'000'000ULL) >> 64);
    return static_cast<u64>(sec) * 1'000'000'000ULL + nsec;
}

// Matches kernel.c mtx_hr + hrtimer_list + HPET1_event (609578..609875)
struct HrTimerState {
    Mtx mtx_hr{};
    Tailq<HrCallout> hrtimer_list;
    bool stopping{false};
    std::thread hpet_thread;

    HrTimerState() {
        MtxInit(&mtx_hr, "hrtmtx", nullptr, MtxSpin);
        hpet_thread = std::thread([this] { HpetEventLoop(); });
    }

    ~HrTimerState() {
        MtxLockSpin(&mtx_hr);
        stopping = true;
        MtxUnlockSpin(&mtx_hr);

        SleepqLock(&hrtimer_list);
        SleepqBroadcast(&hrtimer_list, SleepqSleep, 0, 0);
        SleepqRelease(&hrtimer_list);

        if (hpet_thread.joinable()) {
            hpet_thread.join();
        }
    }

    // Matches kernel.c FUN_ffffffff82314f00 (sorted insert by bintime, caller holds mtx_hr)
    bool InsertSortedLocked(HrCallout* hr, const KernelBintime& bt) {
        hr->deadline = bt;
        HrCallout* node = hrtimer_list.front();
        while (node != nullptr && !BintimeLess(bt, node->deadline)) {
            node = node->tqe_next;
        }
        if (node == nullptr) {
            const bool was_empty = hrtimer_list.empty();
            hrtimer_list.push_back(*hr);
            return was_empty;
        }
        const bool at_head = (node == hrtimer_list.front());
        hrtimer_list.insert_before(*node, *hr);
        return at_head;
    }

    // Matches kernel.c HPET1_event (0xffffffff823152d0)
    void HpetEventLoop() {
        Common::SetCurrentThreadName("shadPS4:HrTimer");
        (void)CurThread();

        MtxLockSpin(&mtx_hr);
        while (!stopping) {
            const KernelBintime now = BinUptime();
            HrCallout* hr = hrtimer_list.front();
            if (hr != nullptr && !BintimeLess(now, hr->deadline)) {
                hrtimer_list.remove(*hr);
                const bool periodic = (hr->flags & HrtPeriodic) != 0;
                hr->flags = (hr->flags & ~(HrtPending | HrtFired)) | HrtFired;
                HrTimerCallback cb = hr->callback;
                void* arg = hr->arg;

                if (periodic) {
                    // Matches kernel.c HPET1_event: next deadline = prev deadline + period
                    const KernelBintime next = BintimeAdd(hr->deadline, hr->period);
                    InsertSortedLocked(hr, next);
                    hr->flags |= HrtPending;
                }
                MtxUnlockSpin(&mtx_hr);

                if (cb != nullptr) {
                    cb(arg);
                }

                MtxLockSpin(&mtx_hr);
                continue;
            }

            // Lock order: SleepqLock(&hrtimer_list) -> MtxLockSpin(&mtx_hr)
            MtxUnlockSpin(&mtx_hr);
            SleepqLock(&hrtimer_list);
            MtxLockSpin(&mtx_hr);

            if (stopping) {
                MtxUnlockSpin(&mtx_hr);
                SleepqRelease(&hrtimer_list);
                MtxLockSpin(&mtx_hr);
                break;
            }

            hr = hrtimer_list.front();
            if (hr == nullptr) {
                MtxUnlockSpin(&mtx_hr);
                SleepqAdd(&hrtimer_list, nullptr, "hrtimer", SleepqSleep, 0);
                SleepqWait(&hrtimer_list, 0);
                MtxLockSpin(&mtx_hr);
                continue;
            }

            const u64 wait_ns = BintimeDiffNs(hr->deadline, BinUptime());
            if (wait_ns == 0) {
                MtxUnlockSpin(&mtx_hr);
                SleepqRelease(&hrtimer_list);
                MtxLockSpin(&mtx_hr);
                continue;
            }

            MtxUnlockSpin(&mtx_hr);
            SleepqAdd(&hrtimer_list, nullptr, "hrtimer", SleepqSleep, 0);
            SleepqSetTimeoutNs(&hrtimer_list, wait_ns);
            (void)SleepqTimedwait(&hrtimer_list, 0);
            MtxLockSpin(&mtx_hr);
        }
        MtxUnlockSpin(&mtx_hr);
    }
};

HrTimerState& GetHrTimerState() {
    static HrTimerState state;
    return state;
}

} // namespace

// Matches kernel.c hrt_start (0xffffffff82314de0)
KernelError HrtStart(HrCallout* hr_callout, const KernelBintime* hr_time) {
    if (hr_callout == nullptr || hr_time == nullptr) {
        return KernelError::Inval;
    }
    if ((hr_callout->flags - 1u) >= 2u) {
        return KernelError::Inval;
    }

    HrTimerState& state = GetHrTimerState();
    MtxLockSpin(&state.mtx_hr);
    const KernelBintime deadline = BintimeAdd(BinUptime(), *hr_time);
    const bool at_head = state.InsertSortedLocked(hr_callout, deadline);
    hr_callout->flags |= HrtPending;
    MtxUnlockSpin(&state.mtx_hr);

    if (at_head) {
        SleepqLock(&state.hrtimer_list);
        SleepqSignal(&state.hrtimer_list, SleepqSleep, 0, 0);
        SleepqRelease(&state.hrtimer_list);
    }
    return KernelError::Ok;
}

// Matches kernel.c hrt_stop (0xffffffff82314fc0)
s32 HrtStop(HrCallout* hr_callout) {
    HrTimerState& state = GetHrTimerState();
    MtxLockSpin(&state.mtx_hr);
    u32 flags = hr_callout->flags;
    if ((flags & HrtPending) != 0) {
        state.hrtimer_list.remove(*hr_callout);
        flags &= ~HrtPending;
        hr_callout->flags = flags;
    }
    hr_callout->flags = flags | HrtStopping;
    MtxUnlockSpin(&state.mtx_hr);
    return (flags & HrtFired) != 0 ? -1 : 0;
}

// Matches kernel.c hrt_processed (0xffffffff823151e0)
u32 HrtProcessed(HrCallout* hr_callout) {
    HrTimerState& state = GetHrTimerState();
    MtxLockSpin(&state.mtx_hr);
    const u32 flags = hr_callout->flags;
    hr_callout->flags = flags & ~(HrtFired | HrtStopping);
    MtxUnlockSpin(&state.mtx_hr);
    return flags & HrtStopping;
}

bool HrtIsFired(const HrCallout* hr_callout) {
    HrTimerState& state = GetHrTimerState();
    MtxLockSpin(&state.mtx_hr);
    const bool fired = (hr_callout->flags & HrtFired) != 0;
    MtxUnlockSpin(&state.mtx_hr);
    return fired;
}

} // namespace Core
