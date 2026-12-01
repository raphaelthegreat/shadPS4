// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include "common/types.h"
#include "core/memory/errno.h"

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

// Matches kernel.c struct timesec (16 bytes)
struct KernelTimesec {
    s64 tz_time;
    s32 tz_secwest;
    s32 tz_dstsec;
};
static_assert(sizeof(KernelTimesec) == 16);

// Matches kernel.c kern_clock.c hz / tick constants
constexpr s32 KernelHz = 1000;
constexpr s32 KernelTickUs = 1'000'000 / KernelHz;

// Matches kernel.c tvtohz (0xffffffff822d2ee0)
s32 TvToHz(const KernelTimeval* tv);

/// Shared kernel clock_gettime implementation used by sys_clock_gettime and kern_umtx.
KernelError KernClockGettime(s32 clock_id, s64& tv_sec, s64& tv_nsec);

// FreeBSD / PS4 kernel time syscalls (kern_time.c)
KernelError SysGettimeofday(KThread& td, KernelTimeval* tp, KernelTimezone* tzp);
KernelError SysSettimeofday(KThread& td, const KernelTimeval* tv, const KernelTimezone* tz);
KernelError SysClockGettime(KThread& td, s32 clock_id, KernelTimespec* tp);
KernelError SysClockSettime(KThread& td, s32 clock_id, const KernelTimespec* tp);
KernelError SysClockGetres(KThread& td, s32 clock_id, KernelTimespec* tp);
KernelError SysNanosleep(KThread& td, const KernelTimespec* rqtp, KernelTimespec* rmtp);
KernelError SysUtcToLocaltime(KThread& td, s64 utc_time, s64* local_time_out,
                              KernelTimesec* tsec_out, s32* dstsec_out);
KernelError SysLocaltimeToUtc(KThread& td, s64 local_time, s64 is_dst_hint, s64* utc_time_out,
                              KernelTimesec* tsec_out, s32* dstsec_out);

} // namespace Core
