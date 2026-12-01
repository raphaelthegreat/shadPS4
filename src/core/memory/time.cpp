// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include "core/memory/time.h"

#include <algorithm>
#include <chrono>
#include <ctime>
#include <mutex>

#include "common/logging/log.h"
#include "common/thread.h"
#include "core/libraries/kernel/time.h"
#include "core/memory/sleepqueue.h"

#ifdef _WIN32
#include <windows.h>
#else
#include <sys/resource.h>
#include <sys/time.h>
#include <time.h>
#endif

namespace Core {

namespace {

constexpr s32 ClockRealtime = 0;
constexpr s32 ClockVirtual = 1;
constexpr s32 ClockProf = 2;
constexpr s32 ClockMonotonic = 4;
constexpr s32 ClockUptime = 5;
constexpr s32 ClockUptimePrecise = 7;
constexpr s32 ClockUptimeFast = 8;
constexpr s32 ClockRealtimePrecise = 9;
constexpr s32 ClockRealtimeFast = 10;
constexpr s32 ClockMonotonicPrecise = 11;
constexpr s32 ClockMonotonicFast = 12;
constexpr s32 ClockSecond = 13;
constexpr s32 ClockThreadCputimeId = 14;
constexpr s32 ClockProctime = 15;
constexpr s32 ClockExtNetwork = 16;
constexpr s32 ClockExtDebugNetwork = 17;
constexpr s32 ClockExtAdNetwork = 18;
constexpr s32 ClockExtRawNetwork = 19;
constexpr s32 ClockExtBootTime = 20;

void GetHostTimezone(time_t t, s32& west_sec, s32& dst_sec) {
    struct tm tm_val{};
    west_sec = 0;
    dst_sec = 0;
#ifdef _WIN32
    static std::once_flag tz_flag;
    std::call_once(tz_flag, [] { _tzset(); });
    if (localtime_s(&tm_val, &t) == 0) {
        dst_sec = tm_val.tm_isdst > 0 ? 3600 : 0;
        west_sec = -static_cast<s32>(_timezone);
    }
#else
    if (localtime_r(&t, &tm_val) != nullptr) {
        dst_sec = tm_val.tm_isdst > 0 ? 3600 : 0;
        west_sec = static_cast<s32>(tm_val.tm_gmtoff) - dst_sec;
    }
#endif
}

} // namespace

// Matches kernel.c kern_clock_gettime
KernelError KernClockGettime(s32 clock_id, s64& tv_sec, s64& tv_nsec) {
    if (clock_id < 0 || clock_id > ClockExtBootTime) {
        return KernelError::Inval;
    }

    switch (clock_id) {
    case ClockSecond: {
        const auto now = std::chrono::system_clock::now().time_since_epoch();
        tv_sec = std::chrono::duration_cast<std::chrono::seconds>(now).count();
        tv_nsec = 0;
        return KernelError::Ok;
    }
    case ClockProctime: {
        const u64 us = GetGuestProcessTime();
        tv_sec = static_cast<s64>(us / 1'000'000ULL);
        tv_nsec = static_cast<s64>((us % 1'000'000ULL) * 1000ULL);
        return KernelError::Ok;
    }
    case ClockRealtime:
    case ClockRealtimePrecise:
    case ClockRealtimeFast:
    case ClockExtNetwork:
    case ClockExtDebugNetwork:
    case ClockExtAdNetwork:
    case ClockExtRawNetwork: {
        const auto now = std::chrono::system_clock::now().time_since_epoch();
        const auto secs = std::chrono::duration_cast<std::chrono::seconds>(now);
        const auto nsecs = std::chrono::duration_cast<std::chrono::nanoseconds>(now - secs);
        tv_sec = secs.count();
        tv_nsec = nsecs.count();
        return KernelError::Ok;
    }
    case ClockMonotonic:
    case ClockUptime:
    case ClockUptimePrecise:
    case ClockUptimeFast:
    case ClockMonotonicPrecise:
    case ClockMonotonicFast: {
        const auto now = std::chrono::steady_clock::now().time_since_epoch();
        const auto secs = std::chrono::duration_cast<std::chrono::seconds>(now);
        const auto nsecs = std::chrono::duration_cast<std::chrono::nanoseconds>(now - secs);
        tv_sec = secs.count();
        tv_nsec = nsecs.count();
        return KernelError::Ok;
    }
    case ClockVirtual: {
#ifdef _WIN32
        FILETIME ct, et, kt, ut;
        if (!GetProcessTimes(GetCurrentProcess(), &ct, &et, &kt, &ut)) {
            return KernelError::Fault;
        }
        const u64 ticks =
            (static_cast<u64>(ut.dwHighDateTime) << 32) | static_cast<u64>(ut.dwLowDateTime);
        tv_sec = static_cast<s64>(ticks / 10'000'000ULL);
        tv_nsec = static_cast<s64>((ticks % 10'000'000ULL) * 100ULL);
        return KernelError::Ok;
#else
        rusage ru{};
        if (getrusage(RUSAGE_SELF, &ru) < 0) {
            return KernelError::Fault;
        }
        tv_sec = ru.ru_utime.tv_sec;
        tv_nsec = ru.ru_utime.tv_usec * 1000;
        return KernelError::Ok;
#endif
    }
    case ClockProf: {
#ifdef _WIN32
        FILETIME ct, et, kt, ut;
        if (!GetProcessTimes(GetCurrentProcess(), &ct, &et, &kt, &ut)) {
            return KernelError::Fault;
        }
        const u64 ticks =
            (static_cast<u64>(kt.dwHighDateTime) << 32) | static_cast<u64>(kt.dwLowDateTime);
        tv_sec = static_cast<s64>(ticks / 10'000'000ULL);
        tv_nsec = static_cast<s64>((ticks % 10'000'000ULL) * 100ULL);
        return KernelError::Ok;
#else
        rusage ru{};
        if (getrusage(RUSAGE_SELF, &ru) < 0) {
            return KernelError::Fault;
        }
        tv_sec = ru.ru_stime.tv_sec;
        tv_nsec = ru.ru_stime.tv_usec * 1000;
        return KernelError::Ok;
#endif
    }
    case ClockThreadCputimeId: {
#ifdef _WIN32
        FILETIME ct, et, kt, ut;
        if (!GetThreadTimes(GetCurrentThread(), &ct, &et, &kt, &ut)) {
            return KernelError::Fault;
        }
        const u64 u_ticks =
            (static_cast<u64>(ut.dwHighDateTime) << 32) | static_cast<u64>(ut.dwLowDateTime);
        const u64 k_ticks =
            (static_cast<u64>(kt.dwHighDateTime) << 32) | static_cast<u64>(kt.dwLowDateTime);
        const u64 ticks = u_ticks + k_ticks;
        tv_sec = static_cast<s64>(ticks / 10'000'000ULL);
        tv_nsec = static_cast<s64>((ticks % 10'000'000ULL) * 100ULL);
        return KernelError::Ok;
#else
        timespec t{};
        if (clock_gettime(CLOCK_THREAD_CPUTIME_ID, &t) < 0) {
            return KernelError::Inval;
        }
        tv_sec = t.tv_sec;
        tv_nsec = t.tv_nsec;
        return KernelError::Ok;
#endif
    }
    default:
        // Invalid or privileged-only clock IDs (3, 6, 20)
        return KernelError::Inval;
    }
}

// Matches kernel.c sys_clock_gettime (232, 0xffffffff8246cd70)
KernelError SysClockGettime(KThread&, s32 clock_id, KernelTimespec* tp) {
    if (tp == nullptr) {
        return KernelError::Fault;
    }
    return KernClockGettime(clock_id, tp->tv_sec, tp->tv_nsec);
}

// Matches kernel.c sys_clock_settime (233, 0xffffffff8246cee0)
KernelError SysClockSettime(KThread&, s32 clock_id, const KernelTimespec* tp) {
    if (tp == nullptr) {
        return KernelError::Fault;
    }
    LOG_ERROR(Core, "sys_clock_settime (STUBBED) clock_id={}", clock_id);
    return KernelError::Ok;
}

// Matches kernel.c sys_clock_getres (234, 0xffffffff8246d680)
KernelError SysClockGetres(KThread&, s32 clock_id, KernelTimespec* tp) {
    if (tp == nullptr) {
        return KernelError::Ok;
    }

    switch (clock_id) {
    case ClockExtNetwork:
    case ClockExtDebugNetwork:
    case ClockExtAdNetwork:
    case ClockExtRawNetwork:
        tp->tv_sec = 0;
        tp->tv_nsec = 1;
        return KernelError::Ok;
    case ClockSecond:
        tp->tv_sec = 1;
        tp->tv_nsec = 0;
        return KernelError::Ok;
    case ClockVirtual:
    case ClockProf:
    case ClockThreadCputimeId:
        tp->tv_sec = 0;
        tp->tv_nsec = 1000;
        return KernelError::Ok;
    case ClockRealtime:
    case ClockRealtimePrecise:
    case ClockRealtimeFast:
    case ClockMonotonic:
    case ClockUptime:
    case ClockUptimePrecise:
    case ClockUptimeFast:
    case ClockMonotonicPrecise:
    case ClockMonotonicFast:
    case ClockProctime: {
#ifdef _WIN32
        if (clock_id == ClockRealtimeFast) {
            DWORD time_adjustment = 0;
            DWORD time_increment = 0;
            BOOL is_disabled = FALSE;
            if (!GetSystemTimeAdjustment(&time_adjustment, &time_increment, &is_disabled)) {
                return KernelError::Fault;
            }
            tp->tv_sec = 0;
            tp->tv_nsec = static_cast<s64>(time_increment) * 100;
            return KernelError::Ok;
        }
        LARGE_INTEGER pf{};
        if (!QueryPerformanceFrequency(&pf) || pf.QuadPart <= 0) {
            return KernelError::Fault;
        }
        tp->tv_sec = 0;
        tp->tv_nsec =
            std::max<s64>((1'000'000'000LL + (pf.QuadPart >> 1)) / pf.QuadPart, 1);
        return KernelError::Ok;
#else
        clockid_t pclock_id = CLOCK_MONOTONIC;
        switch (clock_id) {
        case ClockRealtime:
        case ClockRealtimePrecise:
            pclock_id = CLOCK_REALTIME;
            break;
        case ClockRealtimeFast:
#ifdef CLOCK_REALTIME_COARSE
            pclock_id = CLOCK_REALTIME_COARSE;
#else
            pclock_id = CLOCK_REALTIME;
#endif
            break;
        case ClockUptimeFast:
        case ClockMonotonicFast:
#ifdef CLOCK_MONOTONIC_COARSE
            pclock_id = CLOCK_MONOTONIC_COARSE;
#else
            pclock_id = CLOCK_MONOTONIC;
#endif
            break;
        default:
            pclock_id = CLOCK_MONOTONIC;
            break;
        }
        timespec t{};
        if (clock_getres(pclock_id, &t) < 0) {
            return KernelError::Inval;
        }
        tp->tv_sec = t.tv_sec;
        tp->tv_nsec = t.tv_nsec;
        return KernelError::Ok;
#endif
    }
    default:
        return KernelError::Inval;
    }
}

// Matches kernel.c sys_gettimeofday (116, 0xffffffff8246dfa0)
KernelError SysGettimeofday(KThread&, KernelTimeval* tp, KernelTimezone* tzp) {
#ifdef _WIN32
    time_t now_sec = 0;
    if (tp != nullptr) {
        FILETIME ft{};
        GetSystemTimePreciseAsFileTime(&ft);
        constexpr u64 UnixTimeStart = 0x295E9648864000ULL;
        const u64 ticks =
            ((static_cast<u64>(ft.dwHighDateTime) << 32) | ft.dwLowDateTime) / 10 - UnixTimeStart;
        tp->tv_sec = static_cast<s64>(ticks / 1'000'000ULL);
        tp->tv_usec = static_cast<s64>(ticks % 1'000'000ULL);
        now_sec = static_cast<time_t>(tp->tv_sec);
    } else if (tzp != nullptr) {
        now_sec = std::time(nullptr);
    }
    if (tzp != nullptr) {
        s32 west_sec = 0;
        s32 dst_sec = 0;
        GetHostTimezone(now_sec, west_sec, dst_sec);
        tzp->tz_minuteswest = west_sec / 60;
        tzp->tz_dsttime = dst_sec / 60;
    }
#else
    timeval tv{};
    if (gettimeofday(&tv, nullptr) < 0) {
        return KernelError::Fault;
    }
    if (tp != nullptr) {
        tp->tv_sec = tv.tv_sec;
        tp->tv_usec = tv.tv_usec;
    }
    if (tzp != nullptr) {
        s32 west_sec = 0;
        s32 dst_sec = 0;
        GetHostTimezone(tv.tv_sec, west_sec, dst_sec);
        tzp->tz_minuteswest = west_sec / 60;
        tzp->tz_dsttime = dst_sec / 60;
    }
#endif
    return KernelError::Ok;
}

// Matches kernel.c tvtohz (0xffffffff822d2ee0, kern_clock.c)
s32 TvToHz(const KernelTimeval* tv) {
    s64 sec = tv->tv_sec;
    s64 usec = tv->tv_usec;
    if (usec < 0) {
        sec -= 1;
        usec += 1'000'000;
    }
    if (sec < 0) {
        return 1;
    }

    constexpr s64 MaxSecUsec = 0x8637bd05af6LL; // INT64_MAX / 1'000'000 - 1
    constexpr s64 MaxSecHz = INT64_MAX / KernelHz;
    u64 ticks{};
    if (sec <= MaxSecUsec) {
        ticks = static_cast<u64>(sec * 1'000'000 + usec + (KernelTickUs - 1)) /
                static_cast<u64>(KernelTickUs);
    } else {
        if (sec > MaxSecHz) {
            return INT32_MAX;
        }
        ticks = static_cast<u64>(usec + (KernelTickUs - 1)) / static_cast<u64>(KernelTickUs) +
                static_cast<u64>(sec) * static_cast<u64>(KernelHz);
    }

    if (ticks >= 0x80000000ULL) {
        return INT32_MAX;
    }
    return ticks == 0 ? 1 : static_cast<s32>(ticks);
}

// Matches kernel.c sys_settimeofday (122, 0xffffffff8246e180)
KernelError SysSettimeofday(KThread&, const KernelTimeval*, const KernelTimezone*) {
    LOG_ERROR(Core, "sys_settimeofday (STUBBED) called");
    return KernelError::Ok;
}

// Matches kernel.c sys_nanosleep (240, 0xffffffff8246dd90) -> kern_nanosleep (0xffffffff8246da80)
KernelError SysNanosleep(KThread&, const KernelTimespec* rqtp, KernelTimespec* rmtp) {
    if (rqtp == nullptr) {
        return KernelError::Fault;
    }
    if (rqtp->tv_sec < 0 || rqtp->tv_nsec < 0 || rqtp->tv_nsec >= 1'000'000'000LL) {
        return KernelError::Inval;
    }
    if (rqtp->tv_sec == 0 && rqtp->tv_nsec == 0) {
        if (rmtp != nullptr) {
            rmtp->tv_sec = 0;
            rmtp->tv_nsec = 0;
        }
        return KernelError::Ok;
    }

    static u8 g_nanowait = 0;
    using Clock = std::chrono::steady_clock;
    constexpr s64 MaxSec = INT64_MAX / 1'000'000'000LL - 1;
    const s64 clamped_sec = std::min(rqtp->tv_sec, MaxSec);
    const auto duration = std::chrono::nanoseconds(clamped_sec * 1'000'000'000LL + rqtp->tv_nsec);
    const auto deadline = Clock::now() + duration;

    KernelError err = KernelError::Ok;
    for (;;) {
        const auto now = Clock::now();
        if (now >= deadline) {
            return KernelError::Ok;
        }
        const u64 remaining_ns =
            static_cast<u64>(std::chrono::duration_cast<std::chrono::nanoseconds>(deadline - now).count());

        SleepqLock(&g_nanowait);
        SleepqAdd(&g_nanowait, nullptr, "nanslp", SleepqSleep | SleepqInterruptible, 0);
        SleepqSetTimeoutNs(&g_nanowait, remaining_ns);
        err = SleepqTimedwaitSig(&g_nanowait, 0);

        if (err != KernelError::WouldBlock) {
            break;
        }
    }

    if (err == KernelError::Restart) {
        err = KernelError::Intr;
    }
    if (rmtp != nullptr) {
        const auto now = Clock::now();
        const s64 rem_ns =
            now >= deadline
                ? 0
                : std::chrono::duration_cast<std::chrono::nanoseconds>(deadline - now).count();
        rmtp->tv_sec = rem_ns / 1'000'000'000LL;
        rmtp->tv_nsec = rem_ns % 1'000'000'000LL;
    }
    return err;
}

// Matches kernel.c sys_utc_to_localtime (638, 0xffffffff8246ffa0)
KernelError SysUtcToLocaltime(KThread&, s64 utc_time, s64* local_time_out,
                              KernelTimesec* tsec_out, s32* dstsec_out) {
    s32 west_sec = 0;
    s32 dst_sec = 0;
    GetHostTimezone(static_cast<time_t>(utc_time), west_sec, dst_sec);

    const KernelTimesec tsec{
        .tz_time = utc_time,
        .tz_secwest = west_sec,
        .tz_dstsec = dst_sec,
    };
    const s64 local_time =
        utc_time + static_cast<s64>(tsec.tz_secwest) + static_cast<s64>(tsec.tz_dstsec);

    if (local_time_out != nullptr) {
        *local_time_out = local_time;
    }
    if (tsec_out != nullptr) {
        *tsec_out = tsec;
    }
    if (dstsec_out != nullptr) {
        *dstsec_out = dst_sec;
    }
    return KernelError::Ok;
}

// Matches kernel.c sys_localtime_to_utc (639, 0xffffffff824701d0)
KernelError SysLocaltimeToUtc(KThread&, s64 local_time, s64, s64* utc_time_out,
                              KernelTimesec* tsec_out, s32* dstsec_out) {
    s32 west_sec = 0;
    s32 dst_sec = 0;
    GetHostTimezone(static_cast<time_t>(local_time), west_sec, dst_sec);

    const s64 utc_time = local_time - static_cast<s64>(west_sec) - static_cast<s64>(dst_sec);
    const KernelTimesec tsec{
        .tz_time = utc_time,
        .tz_secwest = west_sec,
        .tz_dstsec = dst_sec,
    };

    if (utc_time_out != nullptr) {
        *utc_time_out = utc_time;
    }
    if (tsec_out != nullptr) {
        *tsec_out = tsec;
    }
    if (dstsec_out != nullptr) {
        *dstsec_out = dst_sec;
    }
    return KernelError::Ok;
}

} // namespace Core
