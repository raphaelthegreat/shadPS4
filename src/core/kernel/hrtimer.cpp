// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include <thread>

#include "common/thread.h"
#include "core/kernel/hrtimer.h"
#include "core/kernel/mutex.h"
#include "core/kernel/sleepqueue.h"
#include "core/kernel/thr.h"
#include "core/kernel/time.h"

namespace Core {

namespace {

struct HrTimerState {
    Mtx mtx_hr{};
    Tailq<HrCallout> hrtimer_list;
    bool stopping{false};
    std::thread hpet_thread;

    HrTimerState() {
        MtxInit(&mtx_hr, "hrtmtx", nullptr, MtxOpts::Spin);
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

    void HpetEventLoop() {
        Common::SetCurrentThreadName("shadPS4:HrTimer");
        (void)CurThread();

        MtxLockSpin(&mtx_hr);
        while (!stopping) {
            KernelBintime now{};
            BinUptime(&now);
            HrCallout* hr = hrtimer_list.front();
            if (hr != nullptr && !BintimeLess(now, hr->deadline)) {
                hrtimer_list.remove(*hr);
                const bool periodic = True(hr->flags & HrtFlags::Periodic);
                hr->flags = (hr->flags & ~(HrtFlags::Pending | HrtFlags::Fired)) | HrtFlags::Fired;
                HrTimerCallback cb = hr->callback;
                void* arg = hr->arg;

                if (periodic) {
                    KernelBintime next = hr->deadline;
                    BintimeAdd(&next, &hr->period);
                    InsertSortedLocked(hr, next);
                    hr->flags |= HrtFlags::Pending;
                }
                MtxUnlockSpin(&mtx_hr);

                if (cb != nullptr) {
                    cb(arg);
                }

                MtxLockSpin(&mtx_hr);
                continue;
            }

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

            BinUptime(&now);
            const u64 wait_ns = BintimeDiffNs(hr->deadline, now);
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

KernelError HrtStart(HrCallout* hr_callout, const KernelBintime* hr_time) {
    if (!hr_callout || !hr_time) {
        return KernelError::Inval;
    }
    if (hr_callout->flags != HrtFlags::Oneshot || hr_callout->flags != HrtFlags::Periodic) {
        return KernelError::Inval;
    }

    HrTimerState& state = GetHrTimerState();
    MtxLockSpin(&state.mtx_hr);
    KernelBintime deadline{};
    BinUptime(&deadline);
    BintimeAdd(&deadline, hr_time);
    const bool at_head = state.InsertSortedLocked(hr_callout, deadline);
    hr_callout->flags |= HrtFlags::Pending;
    MtxUnlockSpin(&state.mtx_hr);

    if (at_head) {
        SleepqLock(&state.hrtimer_list);
        SleepqSignal(&state.hrtimer_list, SleepqSleep, 0, 0);
        SleepqRelease(&state.hrtimer_list);
    }
    return KernelError::Ok;
}

s32 HrtStop(HrCallout* hr_callout) {
    HrTimerState& state = GetHrTimerState();
    MtxLockSpin(&state.mtx_hr);
    auto flags = hr_callout->flags;
    if (True(flags & HrtFlags::Pending)) {
        state.hrtimer_list.remove(*hr_callout);
        flags &= ~HrtFlags::Pending;
        hr_callout->flags = flags;
    }
    hr_callout->flags = flags | HrtFlags::Stopping;
    MtxUnlockSpin(&state.mtx_hr);
    return True(flags & HrtFlags::Fired) ? -1 : 0;
}

u32 HrtProcessed(HrCallout* hr_callout) {
    HrTimerState& state = GetHrTimerState();
    MtxLockSpin(&state.mtx_hr);
    const auto flags = hr_callout->flags;
    hr_callout->flags = flags & ~(HrtFlags::Fired | HrtFlags::Stopping);
    MtxUnlockSpin(&state.mtx_hr);
    return True(flags & HrtFlags::Stopping);
}

bool HrtIsFired(const HrCallout* hr_callout) {
    HrTimerState& state = GetHrTimerState();
    MtxLockSpin(&state.mtx_hr);
    const bool fired = True(hr_callout->flags & HrtFlags::Fired);
    MtxUnlockSpin(&state.mtx_hr);
    return fired;
}

} // namespace Core
