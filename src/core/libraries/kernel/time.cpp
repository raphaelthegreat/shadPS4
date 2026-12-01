// SPDX-FileCopyrightText: Copyright 2024-2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include <ctime>
#include <thread>

#include "common/assert.h"
#include "common/native_clock.h"
#include "common/thread.h"
#include "common/uint128.h"
#include "core/cpu_patches.h"
#include "core/libraries/kernel/kernel.h"
#include "core/libraries/kernel/orbis_error.h"
#include "core/libraries/kernel/posix_error.h"
#include "core/libraries/kernel/process.h"
#include "core/libraries/kernel/time.h"
#include "core/libraries/libs.h"
#include "core/memory/thr.h"
#include "core/memory/time.h"
#include "core/memory/syscalls.h"

namespace Libraries::Kernel {

static u64 initial_ptc;
static u64 initial_host_uptime;
static std::unique_ptr<Common::NativeClock> clock;

u64 PS4_SYSV_ABI sceKernelGetTscFrequency() {
    u64 freq = 0;
    size_t size = sizeof(freq);
    if (posix_sysctlbyname("machdep.tsc_freq", &freq, &size, nullptr, 0) == 0 && freq != 0) {
        return freq;
    }
    return sceKernelIsNeoMode() ? 2'133'000'000ULL : 1'594'000'000ULL;
}

u64 PS4_SYSV_ABI sceKernelGetCpuFrequency() {
    s32 mhz = 0;
    size_t size = sizeof(mhz);
    if (posix_sysctlbyname("dev.cpu.0.freq", &mhz, &size, nullptr, 0) == 0 && mhz > 0) {
        return static_cast<u64>(mhz) * 1'000'000ULL;
    }
    return sceKernelIsNeoMode() ? 2'133'000'000ULL : 1'594'000'000ULL;
}

u64 PS4_SYSV_ABI sceKernelGetProcessTime() {
    return Core::GetGuestProcessTime();
}

u64 PS4_SYSV_ABI sceKernelGetProcessTimeCounter() {
    return sceKernelReadTsc() - initial_ptc;
}

u64 PS4_SYSV_ABI sceKernelGetProcessTimeCounterFrequency() {
    return sceKernelGetTscFrequency();
}

u64 PS4_SYSV_ABI sceKernelReadTsc() {
    return Core::ReadGuestTsc();
}

s32 PS4_SYSV_ABI posix_nanosleep(const OrbisKernelTimespec* rqtp, OrbisKernelTimespec* rmtp) {
    const Core::KernelError err = Core::InvokeHleSyscall([&] {
        return Core::SysNanosleep(Core::CurThread(), reinterpret_cast<const Core::KernelTimespec*>(rqtp),
                                  reinterpret_cast<Core::KernelTimespec*>(rmtp));
    });
    if (err != Core::KernelError::Ok) {
        *__Error() = Core::ToErrno(err);
        return -1;
    }
    return 0;
}

s32 PS4_SYSV_ABI sceKernelNanosleep(const OrbisKernelTimespec* rqtp, OrbisKernelTimespec* rmtp) {
    if (rqtp == nullptr) {
        return ORBIS_KERNEL_ERROR_EFAULT;
    }
    Core::KernelTimespec req{rqtp->tv_sec, rqtp->tv_nsec};
    Core::KernelTimespec rem{};
    for (;;) {
        const Core::KernelError err = Core::InvokeHleSyscall(
            [&] { return Core::SysNanosleep(Core::CurThread(), &req, &rem); });
        if (err == Core::KernelError::Ok) {
            if (rmtp != nullptr) {
                rmtp->tv_sec = rem.tv_sec;
                rmtp->tv_nsec = rem.tv_nsec;
            }
            return ORBIS_OK;
        }
        if (err != Core::KernelError::Intr) {
            return ErrnoToSceKernelError(Core::ToErrno(err));
        }
        req = rem;
    }
}

s32 PS4_SYSV_ABI posix_usleep(u32 microseconds) {
    const OrbisKernelTimespec ts = {
        .tv_sec = microseconds / 1'000'000,
        .tv_nsec = (microseconds % 1'000'000) * 1'000,
    };
    return posix_nanosleep(&ts, nullptr);
}

s32 PS4_SYSV_ABI sceKernelUsleep(u32 microseconds) {
    const OrbisKernelTimespec ts = {
        .tv_sec = microseconds / 1'000'000,
        .tv_nsec = (microseconds % 1'000'000) * 1'000,
    };
    return sceKernelNanosleep(&ts, nullptr);
}

u32 PS4_SYSV_ABI posix_sleep(u32 seconds) {
    const OrbisKernelTimespec ts = {
        .tv_sec = seconds,
        .tv_nsec = 0,
    };
    OrbisKernelTimespec rm{};
    if (const auto ret = posix_nanosleep(&ts, &rm); ret < 0) {
        return *__Error() == POSIX_EINTR ? static_cast<u32>(rm.tv_sec + (rm.tv_nsec == 0 ? 0 : 1))
                                         : seconds;
    }
    return 0;
}

s32 PS4_SYSV_ABI sceKernelSleep(u32 seconds) {
    return sceKernelUsleep(seconds * 1'000'000);
}

s32 PS4_SYSV_ABI posix_clock_gettime(u32 clock_id, OrbisKernelTimespec* ts) {
    const Core::KernelError err =
        Core::SysClockGettime(Core::CurThread(), static_cast<s32>(clock_id),
                              reinterpret_cast<Core::KernelTimespec*>(ts));
    if (err != Core::KernelError::Ok) {
        *__Error() = Core::ToErrno(err);
        return -1;
    }
    return 0;
}

s32 PS4_SYSV_ABI sceKernelClockGettime(const u32 clock_id, OrbisKernelTimespec* ts) {
    if (const auto ret = posix_clock_gettime(clock_id, ts); ret < 0) {
        return ErrnoToSceKernelError(*__Error());
    }
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI posix_clock_getres(u32 clock_id, OrbisKernelTimespec* res) {
    const Core::KernelError err =
        Core::SysClockGetres(Core::CurThread(), static_cast<s32>(clock_id),
                             reinterpret_cast<Core::KernelTimespec*>(res));
    if (err != Core::KernelError::Ok) {
        *__Error() = Core::ToErrno(err);
        return -1;
    }
    return 0;
}

s32 PS4_SYSV_ABI sceKernelClockGetres(const u32 clock_id, OrbisKernelTimespec* res) {
    if (const auto ret = posix_clock_getres(clock_id, res); ret < 0) {
        return ErrnoToSceKernelError(*__Error());
    }
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI posix_gettimeofday(OrbisKernelTimeval* tp, OrbisKernelTimezone* tz) {
    const Core::KernelError err =
        Core::SysGettimeofday(Core::CurThread(), reinterpret_cast<Core::KernelTimeval*>(tp),
                              reinterpret_cast<Core::KernelTimezone*>(tz));
    if (err != Core::KernelError::Ok) {
        *__Error() = Core::ToErrno(err);
        return -1;
    }
    return 0;
}

s32 PS4_SYSV_ABI sceKernelGettimeofday(OrbisKernelTimeval* tp) {
    if (tp == nullptr) {
        return ORBIS_KERNEL_ERROR_EFAULT;
    }
    if (const auto ret = posix_gettimeofday(tp, nullptr); ret < 0) {
        return ErrnoToSceKernelError(*__Error());
    }
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceKernelGettimezone(OrbisKernelTimezone* tz) {
    if (const auto ret = posix_gettimeofday(nullptr, tz); ret < 0) {
        return ErrnoToSceKernelError(*__Error());
    }
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceKernelConvertLocaltimeToUtc(time_t param_1, int64_t param_2, time_t* seconds,
                                                OrbisKernelTimezone* timezone, s32* dst_seconds) {
    if (timezone == nullptr) {
        return ORBIS_KERNEL_ERROR_EINVAL;
    }
    s64 utc_out = 0;
    Core::KernelTimesec tsec{};
    const Core::KernelError err = Core::SysLocaltimeToUtc(
        Core::CurThread(), static_cast<s64>(param_1), param_2, &utc_out, &tsec, dst_seconds);
    if (err != Core::KernelError::Ok) {
        return ErrnoToSceKernelError(Core::ToErrno(err));
    }
    timezone->tz_minuteswest = tsec.tz_secwest / 60;
    timezone->tz_dsttime = tsec.tz_dstsec / 60;
    if (seconds != nullptr) {
        *seconds = static_cast<time_t>(utc_out);
    }
    return ORBIS_OK;
}

namespace Dev {
u64& GetInitialPtc() {
    return initial_ptc;
}

Common::NativeClock* GetClock() {
    return clock.get();
}

} // namespace Dev

s32 PS4_SYSV_ABI sceKernelConvertUtcToLocaltime(time_t time, time_t* local_time,
                                                struct OrbisTimesec* st, u64* dst_sec) {
    LOG_TRACE(Kernel, "Called");
    s64 local_out = 0;
    Core::KernelTimesec tsec{};
    s32 dst_out = 0;
    const Core::KernelError err = Core::SysUtcToLocaltime(
        Core::CurThread(), static_cast<s64>(time), &local_out, &tsec, &dst_out);
    if (err != Core::KernelError::Ok) {
        return ErrnoToSceKernelError(Core::ToErrno(err));
    }
    if (local_time != nullptr) {
        *local_time = static_cast<time_t>(local_out);
    }
    if (st != nullptr) {
        st->t = static_cast<time_t>(tsec.tz_time);
        st->west_sec = static_cast<u32>(tsec.tz_secwest);
        st->dst_sec = static_cast<u32>(tsec.tz_dstsec);
    }
    if (dst_sec != nullptr) {
        *dst_sec = static_cast<u64>(dst_out);
    }
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI posix_clock_settime(s32 clock_id, OrbisKernelTimespec* tp) {
    const Core::KernelError err =
        Core::SysClockSettime(Core::CurThread(), clock_id,
                              reinterpret_cast<const Core::KernelTimespec*>(tp));
    if (err != Core::KernelError::Ok) {
        *__Error() = Core::ToErrno(err);
        return -1;
    }
    return 0;
}

s32 PS4_SYSV_ABI posix_settimeofday(OrbisKernelTimeval* _tv, OrbisKernelTimezone* _tz) {
    const Core::KernelError err =
        Core::SysSettimeofday(Core::CurThread(), reinterpret_cast<const Core::KernelTimeval*>(_tv),
                              reinterpret_cast<const Core::KernelTimezone*>(_tz));
    if (err != Core::KernelError::Ok) {
        *__Error() = Core::ToErrno(err);
        return -1;
    }
    return 0;
}

s32 PS4_SYSV_ABI sceKernelSettimeofday(OrbisKernelTimeval* _tv, OrbisKernelTimezone* _tz) {
    if (posix_settimeofday(_tv, _tz) < 0) {
        return ErrnoToSceKernelError(*__Error());
    }
    return ORBIS_OK;
}

void RegisterTime(HleModuleDefinition& module) {
    module.AddExports("libkernel", 1, "libkernel",
                      Hle::Export::Func<&posix_nanosleep, "NhpspxdjEKU">,
                      Hle::Export::Func<&posix_nanosleep, "yS8U2TGCe1A">,
                      Hle::Export::Func<&posix_usleep, "QcteRwbsnV0">,
                      Hle::Export::Func<&posix_sleep, "0wu33hunNdE">,
                      Hle::Export::Func<&posix_clock_gettime, "lLMT9vJAck0">,
                      Hle::Export::Func<&posix_clock_getres, "smIj7eqzZE8">,
                      Hle::Export::Func<&posix_gettimeofday, "n88vx3C5nW8">,
                      Hle::Export::Func<&sceKernelSettimeofday, "ChCOChPU-YM">,
                      Hle::Export::Func<&sceKernelGetProcessTime, "4J2sUJmuHZQ">,
                      Hle::Export::Func<&sceKernelGetProcessTimeCounter, "fgxnMeTNUtY">,
                      Hle::Export::Func<&sceKernelGetProcessTimeCounterFrequency, "BNowx2l588E">,
                      Hle::Export::Func<&sceKernelReadTsc, "-2IRUCO--PM">,
                      Hle::Export::Func<&sceKernelGetTscFrequency, "1j3S3n-tTW4">,
                      Hle::Export::Func<&sceKernelGetCpuFrequency, "iUohlUDiGac">,
                      Hle::Export::Func<&sceKernelNanosleep, "QvsZxomvUHs">,
                      Hle::Export::Func<&sceKernelUsleep, "1jfXLRVzisc">,
                      Hle::Export::Func<&sceKernelSleep, "-ZR+hG7aDHw">,
                      Hle::Export::Func<&sceKernelClockGettime, "QBi7HCK03hw">,
                      Hle::Export::Func<&sceKernelClockGetres, "wRYVA5Zolso">,
                      Hle::Export::Func<&sceKernelGettimeofday, "ejekcaNQNq0">,
                      Hle::Export::Func<&sceKernelGettimezone, "kOcnerypnQA">,
                      Hle::Export::Func<&sceKernelConvertLocaltimeToUtc, "0NTHN1NKONI">,
                      Hle::Export::Func<&sceKernelConvertUtcToLocaltime, "-o5uEDpN+oY">);
    module.AddExports("libScePosix", 1, "libkernel",
                      Hle::Export::Func<&posix_nanosleep, "NhpspxdjEKU">,
                      Hle::Export::Func<&posix_nanosleep, "yS8U2TGCe1A">,
                      Hle::Export::Func<&posix_usleep, "QcteRwbsnV0">,
                      Hle::Export::Func<&posix_sleep, "0wu33hunNdE">,
                      Hle::Export::Func<&posix_clock_gettime, "lLMT9vJAck0">,
                      Hle::Export::Func<&posix_clock_getres, "smIj7eqzZE8">,
                      Hle::Export::Func<&posix_gettimeofday, "n88vx3C5nW8">,
                      Hle::Export::Func<&posix_settimeofday, "VdXIDAbJ3tQ">,
                      Hle::Export::Func<&posix_clock_settime, "d7nUj1LOdDU">);
}

} // namespace Libraries::Kernel

namespace Core {

using namespace Libraries::Kernel;

void InitializeGuestClock() {
    Libraries::Kernel::clock = std::make_unique<Common::NativeClock>();
    initial_host_uptime = Libraries::Kernel::clock->GetUptime();
    initial_ptc = ReadGuestTsc();
}

u64 GetGuestProcessTime() {
    // TODO: this timer should support suspends, so initial ptc needs to be updated on wake up
    return Libraries::Kernel::clock->GetTimeUS(initial_host_uptime);
}

u64 ReadGuestTsc() {
#ifdef __SIZEOF_INT128__
    const auto product = static_cast<unsigned __int128>(Libraries::Kernel::clock->GetUptime()) *
                         static_cast<unsigned __int128>(Core::GetGuestTscMultiplier());
    return static_cast<u64>(product >> Core::GuestTscMultiplierShift);
#else
    const u128 product = Common::Multiply64Into128(Libraries::Kernel::clock->GetUptime(),
                                                   Core::GetGuestTscMultiplier());
    return (product[1] << (64 - Core::GuestTscMultiplierShift)) |
           (product[0] >> Core::GuestTscMultiplierShift);
#endif
}

void SleepGuestHost(u32 microseconds) {
    Common::AccurateSleep(std::chrono::microseconds(microseconds), nullptr, false);
}

} // namespace Core
