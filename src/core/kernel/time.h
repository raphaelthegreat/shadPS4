// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include "common/types.h"
#include "core/kernel/errno.h"

namespace Core {

struct KThread;

struct KernelTimespec {
    s64 tv_sec;
    s64 tv_nsec;
};
static_assert(sizeof(KernelTimespec) == 16);

struct KernelTimeval {
    s64 tv_sec;
    s64 tv_usec;
};
static_assert(sizeof(KernelTimeval) == 16);

struct KernelTimezone {
    s32 tz_minuteswest;
    s32 tz_dsttime;
};
static_assert(sizeof(KernelTimezone) == 8);

struct KernelTimesec {
    s64 tz_time;
    s32 tz_secwest;
    s32 tz_dstsec;
};
static_assert(sizeof(KernelTimesec) == 16);

struct KernelBintime {
    s64 sec;
    u64 frac;
};
static_assert(sizeof(KernelBintime) == 16);

enum class Clock : s32 {
    Realtime = 0,
    Virtual = 1,
    Prof = 2,
    Monotonic = 4,
    Uptime = 5,
    UptimePrecise = 7,
    UptimeFast = 8,
    RealtimePrecise = 9,
    RealtimeFast = 10,
    MonotonicPrecise = 11,
    MonotonicFast = 12,
    Second = 13,
    ThreadCputimeId = 14,
    Proctime = 15,
    ExtNetwork = 16,
    ExtDebugNetwork = 17,
    ExtAdNetwork = 18,
    ExtRawNetwork = 19,
    ExtBootTime = 20,
};

constexpr s32 KernelHz = 1000;
constexpr s32 KernelTickUs = 1'000'000 / KernelHz;

s32 TvToHz(const KernelTimeval* tv);
void TimevalAdd(KernelTimeval* t1, const KernelTimeval* t2);
void TimevalSub(KernelTimeval* t1, const KernelTimeval* t2);
bool TimevalLess(const KernelTimeval& a, const KernelTimeval& b);

void GetMicroUptime(KernelTimeval* tv);
void NanoUptime(KernelTimespec* ts);
void NanouptimeWithSuspend(KThread& td, KernelTimespec* out);
void BinTime(KernelBintime* bt);
void BinUptime(KernelBintime* bt);
void BintimeAdd(KernelBintime* bt, const KernelBintime* bt2);
void BintimeSub(KernelBintime* bt, const KernelBintime* bt2);
bool BintimeLess(const KernelBintime& a, const KernelBintime& b);
void BintimeToTimespec(const KernelBintime* bt, KernelTimespec* ts);
void TimespecToBintime(const KernelTimespec* ts, KernelBintime* bt);
void BintimeToTimeval(const KernelBintime* bt, KernelTimeval* tv);
u64 BintimeDiffNs(const KernelBintime& target, const KernelBintime& now);

KernelError KernClockGettime(Clock clock_id, s64& tv_sec, s64& tv_nsec);

KernelError SysGettimeofday(KThread& td, KernelTimeval* tp, KernelTimezone* tzp);
KernelError SysSettimeofday(KThread& td, const KernelTimeval* tv, const KernelTimezone* tz);
KernelError SysClockGettime(KThread& td, Clock clock_id, KernelTimespec* tp);
KernelError SysClockSettime(KThread& td, Clock clock_id, const KernelTimespec* tp);
KernelError SysClockGetres(KThread& td, Clock clock_id, KernelTimespec* tp);
KernelError SysNanosleep(KThread& td, const KernelTimespec* rqtp, KernelTimespec* rmtp);
KernelError SysUtcToLocaltime(KThread& td, s64 utc_time, s64* local_time_out,
                              KernelTimesec* tsec_out, s32* dstsec_out);
KernelError SysLocaltimeToUtc(KThread& td, s64 local_time, s64 is_dst_hint, s64* utc_time_out,
                              KernelTimesec* tsec_out, s32* dstsec_out);

} // namespace Core
