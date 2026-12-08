// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include <algorithm>
#include <chrono>
#include <ctime>

#include "common/logging/log.h"
#include "core/kernel/dynlib.h"
#include "core/kernel/sleepqueue.h"
#include "core/kernel/time.h"
#include "core/libraries/kernel/time.h"

#ifdef _WIN32
#include <windows.h>
#else
#include <sys/resource.h>
#include <sys/time.h>
#include <time.h>
#endif

namespace Core {

namespace {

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
    if (localtime_r(&t, &tm_val)) {
        dst_sec = tm_val.tm_isdst > 0 ? 3600 : 0;
        west_sec = static_cast<s32>(tm_val.tm_gmtoff) - dst_sec;
    }
#endif
}

} // namespace

// Matches kernel.c kern_clock_gettime
KernelError KernClockGettime(Clock clock_id, s64& tv_sec, s64& tv_nsec) {
    if (clock_id < Clock::Realtime || clock_id > Clock::ExtBootTime) {
        return KernelError::Inval;
    }

    switch (clock_id) {
    case Clock::Second: {
        const auto now = std::chrono::system_clock::now().time_since_epoch();
        tv_sec = std::chrono::duration_cast<std::chrono::seconds>(now).count();
        tv_nsec = 0;
        return KernelError::Ok;
    }
    case Clock::Proctime: {
        const u64 us = GetGuestProcessTime();
        tv_sec = static_cast<s64>(us / 1'000'000ULL);
        tv_nsec = static_cast<s64>((us % 1'000'000ULL) * 1000ULL);
        return KernelError::Ok;
    }
    case Clock::Realtime:
    case Clock::RealtimePrecise:
    case Clock::RealtimeFast:
    case Clock::ExtNetwork:
    case Clock::ExtDebugNetwork:
    case Clock::ExtAdNetwork:
    case Clock::ExtRawNetwork: {
        const auto now = std::chrono::system_clock::now().time_since_epoch();
        const auto secs = std::chrono::duration_cast<std::chrono::seconds>(now);
        const auto nsecs = std::chrono::duration_cast<std::chrono::nanoseconds>(now - secs);
        tv_sec = secs.count();
        tv_nsec = nsecs.count();
        return KernelError::Ok;
    }
    case Clock::Monotonic:
    case Clock::Uptime:
    case Clock::UptimePrecise:
    case Clock::UptimeFast:
    case Clock::MonotonicPrecise:
    case Clock::MonotonicFast: {
        const auto now = std::chrono::steady_clock::now().time_since_epoch();
        const auto secs = std::chrono::duration_cast<std::chrono::seconds>(now);
        const auto nsecs = std::chrono::duration_cast<std::chrono::nanoseconds>(now - secs);
        tv_sec = secs.count();
        tv_nsec = nsecs.count();
        return KernelError::Ok;
    }
    case Clock::Virtual: {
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
    case Clock::Prof: {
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
    case Clock::ThreadCputimeId: {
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

KernelError SysClockGettime(KThread&, Clock clock_id, KernelTimespec* tp) {
    if (!tp) {
        return KernelError::Fault;
    }
    return KernClockGettime(clock_id, tp->tv_sec, tp->tv_nsec);
}

KernelError SysClockSettime(KThread&, Clock clock_id, const KernelTimespec* tp) {
    if (!tp) {
        return KernelError::Fault;
    }
    LOG_ERROR(Core, "(STUBBED) clock_id={}", u32(clock_id));
    return KernelError::Ok;
}

KernelError SysClockGetres(KThread&, Clock clock_id, KernelTimespec* tp) {
    if (!tp) {
        return KernelError::Ok;
    }

    switch (clock_id) {
    case Clock::ExtNetwork:
    case Clock::ExtDebugNetwork:
    case Clock::ExtAdNetwork:
    case Clock::ExtRawNetwork:
        tp->tv_sec = 0;
        tp->tv_nsec = 1;
        return KernelError::Ok;
    case Clock::Second:
        tp->tv_sec = 1;
        tp->tv_nsec = 0;
        return KernelError::Ok;
    case Clock::Virtual:
    case Clock::Prof:
    case Clock::ThreadCputimeId:
        tp->tv_sec = 0;
        tp->tv_nsec = 1000;
        return KernelError::Ok;
    case Clock::Realtime:
    case Clock::RealtimePrecise:
    case Clock::RealtimeFast:
    case Clock::Monotonic:
    case Clock::Uptime:
    case Clock::UptimePrecise:
    case Clock::UptimeFast:
    case Clock::MonotonicPrecise:
    case Clock::MonotonicFast:
    case Clock::Proctime: {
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
        tp->tv_nsec = std::max<s64>((1'000'000'000LL + (pf.QuadPart >> 1)) / pf.QuadPart, 1);
        return KernelError::Ok;
#else
        clockid_t pclock_id = CLOCK_MONOTONIC;
        switch (clock_id) {
        case Clock::Realtime:
        case Clock::RealtimePrecise:
            pclock_id = CLOCK_REALTIME;
            break;
        case Clock::RealtimeFast:
#ifdef CLOCK_REALTIME_COARSE
            pclock_id = CLOCK_REALTIME_COARSE;
#else
            pclock_id = CLOCK_REALTIME;
#endif
            break;
        case Clock::UptimeFast:
        case Clock::MonotonicFast:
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

KernelError SysGettimeofday(KThread&, KernelTimeval* tp, KernelTimezone* tzp) {
#ifdef _WIN32
    time_t now_sec = 0;
    if (tp) {
        FILETIME ft{};
        GetSystemTimePreciseAsFileTime(&ft);
        constexpr u64 UnixTimeStart = 0x295E9648864000ULL;
        const u64 ticks =
            ((static_cast<u64>(ft.dwHighDateTime) << 32) | ft.dwLowDateTime) / 10 - UnixTimeStart;
        tp->tv_sec = static_cast<s64>(ticks / 1'000'000ULL);
        tp->tv_usec = static_cast<s64>(ticks % 1'000'000ULL);
        now_sec = static_cast<time_t>(tp->tv_sec);
    } else if (tzp) {
        now_sec = std::time(nullptr);
    }
    if (tzp) {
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
    if (tp) {
        tp->tv_sec = tv.tv_sec;
        tp->tv_usec = tv.tv_usec;
    }
    if (tzp) {
        s32 west_sec = 0;
        s32 dst_sec = 0;
        GetHostTimezone(tv.tv_sec, west_sec, dst_sec);
        tzp->tz_minuteswest = west_sec / 60;
        tzp->tz_dsttime = dst_sec / 60;
    }
#endif
    return KernelError::Ok;
}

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

void TimevalAdd(KernelTimeval* t1, const KernelTimeval* t2) {
    t1->tv_sec += t2->tv_sec;
    t1->tv_usec += t2->tv_usec;
    if (t1->tv_usec < 0) {
        t1->tv_sec -= 1;
        t1->tv_usec += 1'000'000;
    } else if (t1->tv_usec >= 1'000'000) {
        t1->tv_sec += 1;
        t1->tv_usec -= 1'000'000;
    }
}

void TimevalSub(KernelTimeval* t1, const KernelTimeval* t2) {
    t1->tv_sec -= t2->tv_sec;
    t1->tv_usec -= t2->tv_usec;
    if (t1->tv_usec < 0) {
        t1->tv_sec -= 1;
        t1->tv_usec += 1'000'000;
    } else if (t1->tv_usec >= 1'000'000) {
        t1->tv_sec += 1;
        t1->tv_usec -= 1'000'000;
    }
}

bool TimevalLess(const KernelTimeval& a, const KernelTimeval& b) {
    return (a.tv_sec != b.tv_sec) ? (a.tv_sec < b.tv_sec) : (a.tv_usec < b.tv_usec);
}

void GetMicroUptime(KernelTimeval* tv) {
    KernelBintime bt{};
    BinUptime(&bt);
    BintimeToTimeval(&bt, tv);
}

void NanoUptime(KernelTimespec* ts) {
    KernelBintime bt{};
    BinUptime(&bt);
    BintimeToTimespec(&bt, ts);
}

void NanouptimeWithSuspend(KThread& td, KernelTimespec* out) {
    Proc* proc = td.td_proc;
    if (proc->suspend_phase0 == 0) {
        NanoUptime(out);
        out->tv_sec -= proc->resume_time.tv_sec;
        out->tv_nsec -= proc->resume_time.tv_nsec;
        if (out->tv_nsec < 0) {
            out->tv_sec -= 1;
            out->tv_nsec += 1'000'000'000LL;
        }
    } else {
        *out = proc->resume_time;
    }
}

void BinTime(KernelBintime* bt) {
#ifdef _WIN32
    FILETIME ft{};
    GetSystemTimePreciseAsFileTime(&ft);
    constexpr u64 UnixTimeStart100ns = 0x019DB1DED53E8000ULL;
    const u64 ticks_100ns =
        ((static_cast<u64>(ft.dwHighDateTime) << 32) | ft.dwLowDateTime) - UnixTimeStart100ns;
    const KernelTimespec ts{
        .tv_sec = static_cast<s64>(ticks_100ns / 10'000'000ULL),
        .tv_nsec = static_cast<s64>((ticks_100ns % 10'000'000ULL) * 100ULL),
    };
#else
    timespec host_ts{};
    clock_gettime(CLOCK_REALTIME, &host_ts);
    const KernelTimespec ts{
        .tv_sec = host_ts.tv_sec,
        .tv_nsec = host_ts.tv_nsec,
    };
#endif
    TimespecToBintime(&ts, bt);
}

void BinUptime(KernelBintime* bt) {
#ifdef _WIN32
    static const s64 freq = [] {
        LARGE_INTEGER pf{};
        QueryPerformanceFrequency(&pf);
        return pf.QuadPart > 0 ? pf.QuadPart : 1;
    }();
    LARGE_INTEGER pc{};
    QueryPerformanceCounter(&pc);
    const KernelTimespec ts{
        .tv_sec = pc.QuadPart / freq,
        .tv_nsec = ((pc.QuadPart % freq) * 1'000'000'000LL) / freq,
    };
#else
    timespec host_ts{};
    clock_gettime(CLOCK_MONOTONIC, &host_ts);
    const KernelTimespec ts{
        .tv_sec = host_ts.tv_sec,
        .tv_nsec = host_ts.tv_nsec,
    };
#endif
    TimespecToBintime(&ts, bt);
}

void BintimeAdd(KernelBintime* bt, const KernelBintime* bt2) {
    const u64 u = bt->frac;
    bt->frac += bt2->frac;
    if (u > bt->frac) {
        ++bt->sec;
    }
    bt->sec += bt2->sec;
}

void BintimeSub(KernelBintime* bt, const KernelBintime* bt2) {
    const u64 u = bt->frac;
    bt->frac -= bt2->frac;
    if (u < bt->frac) {
        --bt->sec;
    }
    bt->sec -= bt2->sec;
}

bool BintimeLess(const KernelBintime& a, const KernelBintime& b) {
    return (a.sec != b.sec) ? (a.sec < b.sec) : (a.frac < b.frac);
}

void BintimeToTimespec(const KernelBintime* bt, KernelTimespec* ts) {
    ts->tv_sec = bt->sec;
    ts->tv_nsec = static_cast<s64>((1'000'000'000ULL * (bt->frac >> 32)) >> 32);
}

void TimespecToBintime(const KernelTimespec* ts, KernelBintime* bt) {
    bt->sec = ts->tv_sec;
    // 18446744073 = floor(2^64 / 10^9) = 0x44b82fa09
    bt->frac = static_cast<u64>(ts->tv_nsec) * 18446744073ULL;
}

void BintimeToTimeval(const KernelBintime* bt, KernelTimeval* tv) {
    tv->tv_sec = bt->sec;
    tv->tv_usec = static_cast<s64>((1'000'000ULL * (bt->frac >> 32)) >> 32);
}

u64 BintimeDiffNs(const KernelBintime& target, const KernelBintime& now) {
    if (!BintimeLess(now, target)) {
        return 0;
    }
    KernelBintime diff = target;
    BintimeSub(&diff, &now);
    KernelTimespec ts{};
    BintimeToTimespec(&diff, &ts);
    return static_cast<u64>(ts.tv_sec) * 1'000'000'000ULL + static_cast<u64>(ts.tv_nsec);
}

KernelError SysSettimeofday(KThread&, const KernelTimeval*, const KernelTimezone*) {
    LOG_ERROR(Core, "(STUBBED) called");
    return KernelError::Ok;
}

KernelError SysNanosleep(KThread&, const KernelTimespec* rqtp, KernelTimespec* rmtp) {
    if (!rqtp) {
        return KernelError::Fault;
    }
    if (rqtp->tv_sec < 0 || rqtp->tv_nsec < 0 || rqtp->tv_nsec >= 1'000'000'000LL) {
        return KernelError::Inval;
    }
    if (rqtp->tv_sec == 0 && rqtp->tv_nsec == 0) {
        if (rmtp) {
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
        const u64 remaining_ns = static_cast<u64>(
            std::chrono::duration_cast<std::chrono::nanoseconds>(deadline - now).count());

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
    if (rmtp) {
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

KernelError SysUtcToLocaltime(KThread&, s64 utc_time, s64* local_time_out, KernelTimesec* tsec_out,
                              s32* dstsec_out) {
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

    if (local_time_out) {
        *local_time_out = local_time;
    }
    if (tsec_out) {
        *tsec_out = tsec;
    }
    if (dstsec_out) {
        *dstsec_out = dst_sec;
    }
    return KernelError::Ok;
}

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

    if (utc_time_out) {
        *utc_time_out = utc_time;
    }
    if (tsec_out) {
        *tsec_out = tsec;
    }
    if (dstsec_out) {
        *dstsec_out = dst_sec;
    }
    return KernelError::Ok;
}

} // namespace Core
