// SPDX-FileCopyrightText: Copyright 2024-2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include <atomic>

#include "common/logging/log.h"
#include "core/libraries/kernel/kernel.h"
#include "core/libraries/kernel/orbis_error.h"
#include "core/libraries/kernel/posix_error.h"
#include "core/libraries/kernel/threads/pthread.h"
#include "core/libraries/kernel/time.h"
#include "core/libraries/libs.h"
#include "core/memory/dynlib.h"
#include "core/memory/errno.h"
#include "core/memory/thr.h"
#include "core/memory/umtx.h"
#include "core/memory/orbis_sem.h"
#include "core/memory/syscalls.h"

namespace Libraries::Kernel {

namespace {

constexpr s32 ORBIS_KERNEL_SEM_VALUE_MAX = 0x7FFFFFFF;
constexpr s32 UmtxOpSemWait = 19;
constexpr s32 UmtxOpSemWake = 20;
constexpr s32 ClockRealtime = 0;
constexpr s32 ClockMonotonic = 4;

struct KernelUsem {
    u32 has_waiters{};
    std::atomic<u32> count{};
    u32 flags{};
};
static_assert(sizeof(KernelUsem) == 12);

} // namespace

struct PthreadSem {
    explicit PthreadSem(u32 value) {
        usem.has_waiters = 0;
        usem.count.store(value, std::memory_order_relaxed);
        usem.flags = 0;
    }

    KernelUsem usem;
};

using OrbisKernelSema = s64;

static bool PthreadSemTryAcquire(PthreadSem* sem) {
    u32 value = sem->usem.count.load(std::memory_order_acquire);
    while (static_cast<s32>(value) > 0) {
        if (sem->usem.count.compare_exchange_weak(value, value - 1, std::memory_order_acq_rel,
                                                  std::memory_order_acquire)) {
            return true;
        }
    }
    return false;
}

static s32 PthreadSemWait(PthreadSem* sem, const OrbisKernelTimespec* abstime, u64 rel_usec = 0) {
    const bool is_reltime = abstime == THR_RELTIME;
    OrbisKernelTimespec rel_deadline{};
    if (is_reltime) {
        s64 now_sec = 0;
        s64 now_nsec = 0;
        Core::KernClockGettime(ClockMonotonic, now_sec, now_nsec);
        rel_deadline.tv_sec = now_sec + static_cast<s64>(rel_usec / 1'000'000ULL);
        rel_deadline.tv_nsec = now_nsec + static_cast<s64>(rel_usec % 1'000'000ULL) * 1000LL;
        if (rel_deadline.tv_nsec >= 1'000'000'000LL) {
            rel_deadline.tv_sec += 1;
            rel_deadline.tv_nsec -= 1'000'000'000LL;
        }
    }

    Core::KernelError last_err = Core::KernelError::Ok;
    for (;;) {
        if (PthreadSemTryAcquire(sem)) {
            return 0;
        }
        if (last_err != Core::KernelError::Ok) {
            PthreadTestCancel();
            *__Error() = Core::ToErrno(last_err);
            return -1;
        }

        OrbisKernelTimespec rem{};
        OrbisKernelTimespec* rem_ptr = nullptr;

        if (is_reltime) {
            s64 now_sec = 0;
            s64 now_nsec = 0;
            Core::KernClockGettime(ClockMonotonic, now_sec, now_nsec);
            rem.tv_sec = rel_deadline.tv_sec - now_sec;
            rem.tv_nsec = rel_deadline.tv_nsec - now_nsec;
            if (rem.tv_nsec < 0) {
                rem.tv_sec -= 1;
                rem.tv_nsec += 1'000'000'000LL;
            }
            if (rem.tv_sec < 0 || (rem.tv_sec == 0 && rem.tv_nsec <= 0)) {
                PthreadTestCancel();
                *__Error() = POSIX_ETIMEDOUT;
                return -1;
            }
            rem_ptr = &rem;
        } else if (abstime != nullptr) {
            if (abstime->tv_nsec < 0 || abstime->tv_nsec >= 1'000'000'000) {
                *__Error() = POSIX_EINVAL;
                return -1;
            }
            s64 now_sec = 0;
            s64 now_nsec = 0;
            Core::KernClockGettime(ClockRealtime, now_sec, now_nsec);
            rem.tv_sec = abstime->tv_sec - now_sec;
            rem.tv_nsec = abstime->tv_nsec - now_nsec;
            if (rem.tv_nsec < 0) {
                rem.tv_sec -= 1;
                rem.tv_nsec += 1'000'000'000LL;
            }
            if (rem.tv_sec < 0 || (rem.tv_sec == 0 && rem.tv_nsec <= 0)) {
                PthreadTestCancel();
                *__Error() = POSIX_ETIMEDOUT;
                return -1;
            }
            rem_ptr = &rem;
        }

        PthreadTestCancel();
        last_err = Core::InvokeHleSyscall([&] {
            return Core::SysUmtxOp(Core::CurThread(), &sem->usem, UmtxOpSemWait, 0, nullptr, rem_ptr);
        });
        if (last_err == Core::KernelError::Intr) {
            last_err = Core::KernelError::Ok;
        }
    }
}

s32 PS4_SYSV_ABI sceKernelCreateSema(OrbisKernelSema* sem, const char* pName, u32 attr,
                                     s32 initCount, s32 maxCount, const void* pOptParam) {
    if (pOptParam != nullptr || sem == nullptr) {
        return ORBIS_KERNEL_ERROR_EINVAL;
    }
    const auto res = Core::SysOsemCreate(Core::CurThread(), pName, attr, initCount, maxCount);
    if (res.error != Core::KernelError::Ok) {
        return ErrnoToSceKernelError(Core::ToErrno(res.error));
    }
    *sem = static_cast<OrbisKernelSema>(static_cast<s32>(res.ret0));
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceKernelWaitSema(OrbisKernelSema sem, s32 needCount, u32* pTimeout) {
    Core::KernelError err;
    do {
        err = Core::InvokeHleSyscall([&] {
            return Core::SysOsemWait(Core::CurThread(), static_cast<s32>(sem), needCount, pTimeout);
        });
    } while (err == Core::KernelError::Intr);
    if (err != Core::KernelError::Ok) {
        return ErrnoToSceKernelError(Core::ToErrno(err));
    }
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceKernelSignalSema(OrbisKernelSema sem, s32 signalCount) {
    const auto err = Core::SysOsemPost(Core::CurThread(), static_cast<s32>(sem), signalCount);
    if (err != Core::KernelError::Ok) {
        return ErrnoToSceKernelError(Core::ToErrno(err));
    }
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceKernelPollSema(OrbisKernelSema sem, s32 needCount) {
    const auto err = Core::SysOsemTrywait(Core::CurThread(), static_cast<s32>(sem), needCount);
    if (err != Core::KernelError::Ok) {
        return ErrnoToSceKernelError(Core::ToErrno(err));
    }
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceKernelCancelSema(OrbisKernelSema sem, s32 setCount, s32* pNumWaitThreads) {
    const auto err =
        Core::SysOsemCancel(Core::CurThread(), static_cast<s32>(sem), setCount, pNumWaitThreads);
    if (err != Core::KernelError::Ok) {
        return ErrnoToSceKernelError(Core::ToErrno(err));
    }
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceKernelDeleteSema(OrbisKernelSema sem) {
    const auto err = Core::SysOsemDelete(Core::CurThread(), static_cast<s32>(sem));
    if (err != Core::KernelError::Ok) {
        return ErrnoToSceKernelError(Core::ToErrno(err));
    }
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI posix_sem_init(PthreadSem** sem, s32 /*pshared*/, u32 value) {
    if (value > static_cast<u32>(ORBIS_KERNEL_SEM_VALUE_MAX)) {
        *__Error() = POSIX_EINVAL;
        return -1;
    }
    if (sem != nullptr) {
        *sem = new PthreadSem(value);
    }
    return 0;
}

s32 PS4_SYSV_ABI posix_sem_destroy(PthreadSem** sem) {
    if (sem == nullptr || *sem == nullptr) {
        *__Error() = POSIX_EINVAL;
        return -1;
    }
    delete *sem;
    *sem = nullptr;
    return 0;
}

s32 PS4_SYSV_ABI posix_sem_wait(PthreadSem** sem) {
    if (sem == nullptr || *sem == nullptr) {
        *__Error() = POSIX_EINVAL;
        return -1;
    }
    return PthreadSemWait(*sem, nullptr);
}

s32 PS4_SYSV_ABI posix_sem_trywait(PthreadSem** sem) {
    if (sem == nullptr || *sem == nullptr) {
        *__Error() = POSIX_EINVAL;
        return -1;
    }
    if (!PthreadSemTryAcquire(*sem)) {
        *__Error() = POSIX_EAGAIN;
        return -1;
    }
    return 0;
}

s32 PS4_SYSV_ABI posix_sem_timedwait(PthreadSem** sem, const OrbisKernelTimespec* t) {
    if (sem == nullptr || *sem == nullptr) {
        *__Error() = POSIX_EINVAL;
        return -1;
    }
    return PthreadSemWait(*sem, t);
}

s32 PS4_SYSV_ABI posix_sem_reltimedwait_np(PthreadSem** sem, u32 usec) {
    if (sem == nullptr || *sem == nullptr) {
        *__Error() = POSIX_EINVAL;
        return -1;
    }
    return PthreadSemWait(*sem, THR_RELTIME, usec);
}

s32 PS4_SYSV_ABI posix_sem_post(PthreadSem** sem) {
    if (sem == nullptr || *sem == nullptr) {
        *__Error() = POSIX_EINVAL;
        return -1;
    }
    u32 current = (*sem)->usem.count.load(std::memory_order_acquire);
    do {
        if (static_cast<s32>(current + 1) < 0) {
            *__Error() = POSIX_EOVERFLOW;
            return -1;
        }
    } while (!(*sem)->usem.count.compare_exchange_weak(current, current + 1,
                                                       std::memory_order_acq_rel,
                                                       std::memory_order_acquire));

    Core::SysUmtxOp(Core::CurThread(), &(*sem)->usem, UmtxOpSemWake, 0, nullptr, nullptr);
    return 0;
}

s32 PS4_SYSV_ABI posix_sem_getvalue(PthreadSem** sem, s32* sval) {
    if (sem == nullptr || *sem == nullptr) {
        *__Error() = POSIX_EINVAL;
        return -1;
    }
    if (sval) {
        *sval = static_cast<s32>((*sem)->usem.count.load(std::memory_order_acquire));
    }
    return 0;
}

s32 PS4_SYSV_ABI posix_sem_setname(PthreadSem** sem, const char* name) {
    if (!name) {
        *__Error() = POSIX_EINVAL;
        return -1;
    }
    return 0;
}

s32 PS4_SYSV_ABI scePthreadSemInit(PthreadSem** sem, s32 flag, u32 value, const char* name) {
    if (flag != 0) {
        return ORBIS_KERNEL_ERROR_EINVAL;
    }

    s32 ret = posix_sem_init(sem, 0, value);
    if (ret != 0) {
        return ErrnoToSceKernelError(*__Error());
    }

    return ORBIS_OK;
}

s32 PS4_SYSV_ABI scePthreadSemDestroy(PthreadSem** sem) {
    s32 ret = posix_sem_destroy(sem);
    if (ret != 0) {
        return ErrnoToSceKernelError(*__Error());
    }

    return ORBIS_OK;
}

s32 PS4_SYSV_ABI scePthreadSemWait(PthreadSem** sem) {
    s32 ret = posix_sem_wait(sem);
    if (ret != 0) {
        return ErrnoToSceKernelError(*__Error());
    }

    return ORBIS_OK;
}

s32 PS4_SYSV_ABI scePthreadSemTrywait(PthreadSem** sem) {
    s32 ret = posix_sem_trywait(sem);
    if (ret != 0) {
        return ErrnoToSceKernelError(*__Error());
    }

    return ORBIS_OK;
}

s32 PS4_SYSV_ABI scePthreadSemTimedwait(PthreadSem** sem, u32 usec) {
    s32 ret = posix_sem_reltimedwait_np(sem, usec);
    if (ret != 0) {
        return ErrnoToSceKernelError(*__Error());
    }

    return ORBIS_OK;
}

s32 PS4_SYSV_ABI scePthreadSemPost(PthreadSem** sem) {
    s32 ret = posix_sem_post(sem);
    if (ret != 0) {
        return ErrnoToSceKernelError(*__Error());
    }

    return ORBIS_OK;
}

s32 PS4_SYSV_ABI scePthreadSemGetvalue(PthreadSem** sem, s32* sval) {
    s32 ret = posix_sem_getvalue(sem, sval);
    if (ret != 0) {
        return ErrnoToSceKernelError(*__Error());
    }

    return ORBIS_OK;
}

void RegisterSemaphore(HleModuleDefinition& module) {
    module.AddLibrary("libkernel", 1, "libkernel");
    module.AddLibrary("libScePosix", 1, "libkernel");

    // Orbis
    module.AddExports("libkernel", 1, "libkernel",
                      Hle::Export::Func<&sceKernelCreateSema, "188x57JYp0g">,
                      Hle::Export::Func<&sceKernelWaitSema, "Zxa0VhQVTsk">,
                      Hle::Export::Func<&sceKernelSignalSema, "4czppHBiriw">,
                      Hle::Export::Func<&sceKernelPollSema, "12wOHk8ywb0">,
                      Hle::Export::Func<&sceKernelCancelSema, "4DM06U2BNEY">,
                      Hle::Export::Func<&sceKernelDeleteSema, "R1Jvn8bSCW8">);

    // Posix
    module.AddExports("libkernel", 1, "libkernel",
                      Hle::Export::Func<&posix_sem_init, "pDuPEf3m4fI">,
                      Hle::Export::Func<&posix_sem_destroy, "cDW233RAwWo">,
                      Hle::Export::Func<&posix_sem_wait, "YCV5dGGBcCo">,
                      Hle::Export::Func<&posix_sem_trywait, "WBWzsRifCEA">,
                      Hle::Export::Func<&posix_sem_timedwait, "w5IHyvahg-o">,
                      Hle::Export::Func<&posix_sem_reltimedwait_np, "4SbrhCozqQU">,
                      Hle::Export::Func<&posix_sem_post, "IKP8typ0QUk">,
                      Hle::Export::Func<&posix_sem_getvalue, "Bq+LRV-N6Hk">,
                      Hle::Export::Func<&posix_sem_setname, "-wUggz2S5yk">,
                      Hle::Export::Func<&scePthreadSemInit, "GEnUkDZoUwY">,
                      Hle::Export::Func<&scePthreadSemDestroy, "Vwc+L05e6oE">,
                      Hle::Export::Func<&scePthreadSemWait, "C36iRE0F5sE">,
                      Hle::Export::Func<&scePthreadSemTrywait, "H2a+IN9TP0E">,
                      Hle::Export::Func<&scePthreadSemTimedwait, "fjN6NQHhK8k">,
                      Hle::Export::Func<&scePthreadSemPost, "aishVAiFaYM">,
                      Hle::Export::Func<&scePthreadSemGetvalue, "DjpBvGlaWbQ">);

    module.AddExports("libScePosix", 1, "libkernel",
                      Hle::Export::Func<&posix_sem_init, "pDuPEf3m4fI">,
                      Hle::Export::Func<&posix_sem_destroy, "cDW233RAwWo">,
                      Hle::Export::Func<&posix_sem_wait, "YCV5dGGBcCo">,
                      Hle::Export::Func<&posix_sem_trywait, "WBWzsRifCEA">,
                      Hle::Export::Func<&posix_sem_timedwait, "w5IHyvahg-o">,
                      Hle::Export::Func<&posix_sem_reltimedwait_np, "4SbrhCozqQU">,
                      Hle::Export::Func<&posix_sem_post, "IKP8typ0QUk">,
                      Hle::Export::Func<&posix_sem_getvalue, "Bq+LRV-N6Hk">);
}

} // namespace Libraries::Kernel
