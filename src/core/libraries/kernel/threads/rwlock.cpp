// SPDX-FileCopyrightText: Copyright 2024-2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include <chrono>

#include "common/elf_info.h"
#include "core/libraries/kernel/kernel.h"
#include "core/libraries/kernel/posix_error.h"
#include "core/libraries/kernel/process.h"
#include "core/libraries/kernel/threads/pthread.h"
#include "core/libraries/libs.h"
#include "core/memory/dynlib.h"
#include "core/memory/errno.h"
#include "core/memory/thr.h"
#include "core/memory/umtx.h"
#include "core/memory/syscalls.h"

namespace Libraries::Kernel {

static constexpr u32 URWLOCK_WRITE_OWNER = 0x80000000u;
static constexpr u32 URWLOCK_WRITE_WAITERS = 0x40000000u;
static constexpr u32 URWLOCK_READ_WAITERS = 0x20000000u;
static constexpr u32 URWLOCK_MAX_READERS = 0x1fffffffu;
static constexpr s32 UMTX_OP_RW_RDLOCK = 12;
static constexpr s32 UMTX_OP_RW_WRLOCK = 13;
static constexpr s32 UMTX_OP_RW_UNLOCK = 14;
static constexpr s32 ClockRealtimeId = 0;

static s32 ComputeRwRelTimeout(const OrbisKernelTimespec* abstime, u64 rel_usec,
                               OrbisKernelTimespec& out) {
    if (abstime == THR_RELTIME) {
        out.tv_sec = static_cast<s64>(rel_usec / 1'000'000ULL);
        out.tv_nsec = static_cast<s64>(rel_usec % 1'000'000ULL) * 1000LL;
        return 0;
    }
    if (abstime->tv_nsec < 0 || abstime->tv_nsec >= 1'000'000'000) {
        return POSIX_EINVAL;
    }
    s64 now_sec = 0;
    s64 now_nsec = 0;
    Core::KernClockGettime(ClockRealtimeId, now_sec, now_nsec);
    out.tv_sec = abstime->tv_sec - now_sec;
    out.tv_nsec = abstime->tv_nsec - now_nsec;
    if (out.tv_nsec < 0) {
        out.tv_sec -= 1;
        out.tv_nsec += 1'000'000'000LL;
    }
    if (out.tv_sec < 0 || (out.tv_sec == 0 && out.tv_nsec <= 0)) {
        return POSIX_ETIMEDOUT;
    }
    return 0;
}

static std::mutex RwlockStaticLock;
static s32 sdk_version;

#define THR_RWLOCK_INITIALIZER ((PthreadRwlock*)NULL)
#define THR_RWLOCK_DESTROYED ((PthreadRwlock*)1)

#define CHECK_AND_INIT_RWLOCK                                                                      \
    if (prwlock = (*rwlock); prwlock <= THR_RWLOCK_DESTROYED) [[unlikely]] {                       \
        if (prwlock == THR_RWLOCK_INITIALIZER) {                                                   \
            int ret;                                                                               \
            ret = InitStatic(g_curthread, rwlock);                                                 \
            if (ret)                                                                               \
                return (ret);                                                                      \
        } else if (prwlock == THR_RWLOCK_DESTROYED) {                                              \
            return POSIX_EINVAL;                                                                   \
        }                                                                                          \
        prwlock = *rwlock;                                                                         \
    }

static int RwlockInit(PthreadRwlockT* rwlock, const PthreadRwlockAttrT* attr) {
    auto* prwlock = new (std::nothrow) PthreadRwlock{};
    if (prwlock == nullptr) {
        return POSIX_ENOMEM;
    }
    if (attr != nullptr && sdk_version >= Common::ElfInfo::FW_450) {
        if ((*attr)->type > 2) {
            delete prwlock;
            return POSIX_EINVAL;
        }
    }
    *rwlock = prwlock;
    return 0;
}

int PS4_SYSV_ABI posix_pthread_rwlock_destroy(PthreadRwlockT* rwlock) {
    PthreadRwlockT prwlock = *rwlock;
    if (prwlock == THR_RWLOCK_INITIALIZER) {
        return 0;
    }
    if (prwlock == THR_RWLOCK_DESTROYED) {
        return POSIX_EINVAL;
    }
    *rwlock = THR_RWLOCK_DESTROYED;
    delete prwlock;
    return 0;
}

static int InitStatic(Pthread* thread, PthreadRwlockT* rwlock) {
    std::scoped_lock lk{RwlockStaticLock};
    if (*rwlock == THR_RWLOCK_INITIALIZER) {
        auto* prwlock = new (std::nothrow) PthreadRwlock{};
        if (prwlock == nullptr) {
            return POSIX_ENOMEM;
        }
        *rwlock = prwlock;
    }
    return 0;
}

int PS4_SYSV_ABI posix_pthread_rwlock_init(PthreadRwlockT* rwlock, const PthreadRwlockAttrT* attr) {
    *rwlock = nullptr;
    return RwlockInit(rwlock, attr);
}

int PS4_SYSV_ABI posix_pthread_rwlock_setname_np(PthreadRwlockT* rwlock, const char* name) {
    if (!name) {
        return POSIX_EINVAL;
    }
    if (*rwlock) {
        (*rwlock)->name = name;
    }
    return 0;
}

int PthreadRwlock::TryRdlock() {
    Pthread* curthread = g_curthread;
    u32 state = rw_lock.state.load(std::memory_order_acquire);
    while ((state & (URWLOCK_WRITE_OWNER | URWLOCK_WRITE_WAITERS)) == 0) {
        if ((state & URWLOCK_MAX_READERS) == URWLOCK_MAX_READERS) {
            return POSIX_EAGAIN;
        }
        if (rw_lock.state.compare_exchange_weak(state, state + 1, std::memory_order_acquire,
                                                std::memory_order_relaxed)) {
            curthread->rdlock_count++;
            return 0;
        }
    }
    return POSIX_EBUSY;
}

int PthreadRwlock::TryWrlock() {
    Pthread* curthread = g_curthread;
    u32 expected = 0;
    if (rw_lock.state.compare_exchange_strong(expected, URWLOCK_WRITE_OWNER,
                                              std::memory_order_acquire,
                                              std::memory_order_relaxed)) {
        owner = curthread;
        return 0;
    }
    return POSIX_EBUSY;
}

int PthreadRwlock::Rdlock(const OrbisKernelTimespec* abstime, u64 rel_usec) {
    if (TryRdlock() == 0) {
        return 0;
    }

    OrbisKernelTimespec rem{};
    OrbisKernelTimespec* rem_ptr = nullptr;
    if (abstime != nullptr) {
        if (const s32 err = ComputeRwRelTimeout(abstime, rel_usec, rem); err != 0) {
            return err;
        }
        rem_ptr = &rem;
    }

    Core::KernelError kerr;
    do {
        kerr = Core::InvokeHleSyscall([&] {
            return Core::SysUmtxOp(Core::CurThread(), &rw_lock, UMTX_OP_RW_RDLOCK, 0, nullptr,
                                   rem_ptr);
        });
    } while (kerr == Core::KernelError::Intr);
    if (kerr != Core::KernelError::Ok) {
        return Core::ToErrno(kerr);
    }

    g_curthread->rdlock_count++;
    return 0;
}

int PthreadRwlock::Wrlock(const OrbisKernelTimespec* abstime, u64 rel_usec) {
    if (TryWrlock() == 0) {
        return 0;
    }

    OrbisKernelTimespec rem{};
    OrbisKernelTimespec* rem_ptr = nullptr;
    if (abstime != nullptr) {
        if (const s32 err = ComputeRwRelTimeout(abstime, rel_usec, rem); err != 0) {
            return err;
        }
        rem_ptr = &rem;
    }

    Core::KernelError kerr;
    do {
        kerr = Core::InvokeHleSyscall([&] {
            return Core::SysUmtxOp(Core::CurThread(), &rw_lock, UMTX_OP_RW_WRLOCK, 0, nullptr,
                                   rem_ptr);
        });
    } while (kerr == Core::KernelError::Intr);
    if (kerr != Core::KernelError::Ok) {
        return Core::ToErrno(kerr);
    }

    owner = g_curthread;
    return 0;
}

int PthreadRwlock::Unlock() {
    Pthread* curthread = g_curthread;
    const u32 state = rw_lock.state.load(std::memory_order_acquire);
    if ((state & URWLOCK_WRITE_OWNER) != 0) {
        owner = nullptr;
        u32 expected = URWLOCK_WRITE_OWNER;
        if (rw_lock.state.compare_exchange_strong(expected, 0, std::memory_order_release,
                                                  std::memory_order_relaxed)) {
            return 0;
        }
    } else {
        if (owner == nullptr) {
            curthread->rdlock_count--;
        }
        u32 cur = state;
        while ((cur & (URWLOCK_WRITE_WAITERS | URWLOCK_READ_WAITERS)) == 0 &&
               (cur & URWLOCK_MAX_READERS) > 0) {
            if (rw_lock.state.compare_exchange_weak(cur, cur - 1, std::memory_order_release,
                                                    std::memory_order_relaxed)) {
                return 0;
            }
        }
    }

    const auto kerr =
        Core::SysUmtxOp(Core::CurThread(), &rw_lock, UMTX_OP_RW_UNLOCK, 0, nullptr, nullptr);
    return Core::ToErrno(kerr);
}

int PS4_SYSV_ABI posix_pthread_rwlock_rdlock(PthreadRwlockT* rwlock) {
    PthreadRwlockT prwlock{};
    CHECK_AND_INIT_RWLOCK
    return prwlock->Rdlock(nullptr);
}

int PS4_SYSV_ABI posix_pthread_rwlock_timedrdlock(PthreadRwlockT* rwlock,
                                                  const OrbisKernelTimespec* abstime) {
    PthreadRwlockT prwlock{};
    CHECK_AND_INIT_RWLOCK
    return prwlock->Rdlock(abstime);
}

int PS4_SYSV_ABI posix_pthread_rwlock_reltimedrdlock_np(PthreadRwlockT* rwlock, u32 usec) {
    PthreadRwlockT prwlock{};
    CHECK_AND_INIT_RWLOCK
    return prwlock->Rdlock(THR_RELTIME, usec);
}

int PS4_SYSV_ABI posix_pthread_rwlock_reltimedwrlock_np(PthreadRwlockT* rwlock, u32 usec) {
    PthreadRwlockT prwlock{};
    CHECK_AND_INIT_RWLOCK
    return prwlock->Wrlock(THR_RELTIME, usec);
}

int PS4_SYSV_ABI posix_pthread_rwlock_tryrdlock(PthreadRwlockT* rwlock) {
    PthreadRwlockT prwlock{};
    CHECK_AND_INIT_RWLOCK
    return prwlock->TryRdlock();
}

int PS4_SYSV_ABI posix_pthread_rwlock_trywrlock(PthreadRwlockT* rwlock) {
    PthreadRwlockT prwlock{};
    CHECK_AND_INIT_RWLOCK
    return prwlock->TryWrlock();
}

int PS4_SYSV_ABI posix_pthread_rwlock_wrlock(PthreadRwlockT* rwlock) {
    PthreadRwlockT prwlock{};
    CHECK_AND_INIT_RWLOCK
    return prwlock->Wrlock(nullptr);
}

int PS4_SYSV_ABI posix_pthread_rwlock_timedwrlock(PthreadRwlockT* rwlock,
                                                  const OrbisKernelTimespec* abstime) {
    PthreadRwlockT prwlock{};
    CHECK_AND_INIT_RWLOCK
    return prwlock->Wrlock(abstime);
}

int PS4_SYSV_ABI posix_pthread_rwlock_unlock(PthreadRwlockT* rwlock) {
    PthreadRwlockT prwlock = *rwlock;
    if (prwlock <= THR_RWLOCK_DESTROYED) [[unlikely]] {
        return POSIX_EINVAL;
    }
    return prwlock->Unlock();
}

int PS4_SYSV_ABI posix_pthread_rwlockattr_destroy(PthreadRwlockAttrT* rwlockattr) {
    if (rwlockattr == nullptr) {
        return POSIX_EINVAL;
    }
    PthreadRwlockAttrT prwlockattr = *rwlockattr;
    if (prwlockattr == nullptr) {
        return POSIX_EINVAL;
    }

    delete prwlockattr;
    return 0;
}

int PS4_SYSV_ABI posix_pthread_rwlockattr_getpshared(const PthreadRwlockAttrT* rwlockattr,
                                                     int* pshared) {
    *pshared = (*rwlockattr)->pshared;
    return 0;
}

int PS4_SYSV_ABI posix_pthread_rwlockattr_gettype_np(const PthreadRwlockAttrT* rwlockattr,
                                                     int* type) {
    if (rwlockattr == nullptr || *rwlockattr == nullptr || (*rwlockattr)->type > 2) {
        return POSIX_EINVAL;
    }
    *type = (*rwlockattr)->type;
    return 0;
}

int PS4_SYSV_ABI posix_pthread_rwlockattr_init(PthreadRwlockAttrT* rwlockattr) {
    if (rwlockattr == nullptr) {
        return POSIX_EINVAL;
    }

    auto prwlockattr = new (std::nothrow) PthreadRwlockAttr{};
    if (prwlockattr == nullptr) {
        return POSIX_ENOMEM;
    }

    prwlockattr->pshared = 0;
    *rwlockattr = prwlockattr;
    return 0;
}

int PS4_SYSV_ABI posix_pthread_rwlockattr_settype_np(const PthreadRwlockAttrT* rwlockattr,
                                                     int type) {
    if (rwlockattr == nullptr || *rwlockattr == nullptr || (*rwlockattr)->type > 2) {
        return POSIX_EINVAL;
    }
    (*rwlockattr)->type = type;
    return 0;
}

int PS4_SYSV_ABI posix_pthread_rwlockattr_setpshared(PthreadRwlockAttrT* rwlockattr, int pshared) {
    /* Only PTHREAD_PROCESS_PRIVATE is supported. */
    if (pshared != 0) {
        return POSIX_EINVAL;
    }

    (*rwlockattr)->pshared = pshared;
    return 0;
}

void RegisterRwlock(HleModuleDefinition& module) {
    module.AddLibrary("libkernel", 1, "libkernel");
    module.AddLibrary("libScePosix", 1, "libkernel");
    ASSERT_MSG(sceKernelGetCompiledSdkVersion(&sdk_version) == 0, "Failed to get SDK version");

    // Posix-Kernel
    module.AddExports("libkernel", 1, "libkernel",
                      Hle::Export::Func<&posix_pthread_rwlock_destroy, "1471ajPzxh0">,
                      Hle::Export::Func<&posix_pthread_rwlock_init, "ytQULN-nhL4">,
                      Hle::Export::Func<&posix_pthread_rwlock_rdlock, "iGjsr1WAtI0">,
                      Hle::Export::Func<&posix_pthread_rwlock_timedrdlock, "lb8lnYo-o7k">,
                      Hle::Export::Func<&posix_pthread_rwlock_timedwrlock, "9zklzAl9CGM">,
                      Hle::Export::Func<&posix_pthread_rwlock_tryrdlock, "SFxTMOfuCkE">,
                      Hle::Export::Func<&posix_pthread_rwlock_trywrlock, "XhWHn6P5R7U">,
                      Hle::Export::Func<&posix_pthread_rwlock_unlock, "EgmLo6EWgso">,
                      Hle::Export::Func<&posix_pthread_rwlock_wrlock, "sIlRvQqsN2Y">,
                      Hle::Export::Func<&posix_pthread_rwlockattr_destroy, "qsdmgXjqSgk">,
                      Hle::Export::Func<&posix_pthread_rwlockattr_getpshared, "VqEMuCv-qHY">,
                      Hle::Export::Func<&posix_pthread_rwlockattr_gettype_np, "l+bG5fsYkhg">,
                      Hle::Export::Func<&posix_pthread_rwlockattr_init, "xFebsA4YsFI">,
                      Hle::Export::Func<&posix_pthread_rwlockattr_setpshared, "OuKg+kRDD7U">,
                      Hle::Export::Func<&posix_pthread_rwlockattr_settype_np, "8NuOHiTr1Vw">,
                      Hle::Export::Func<&posix_pthread_rwlock_reltimedrdlock_np, "dYv-+If2GPk">,
                      Hle::Export::Func<&posix_pthread_rwlock_reltimedwrlock_np, "RRnSj8h8VR4">,
                      Hle::Export::Func<&posix_pthread_rwlock_setname_np, "Uwxgnsi3xeM">);

    // Posix
    module.AddExports("libScePosix", 1, "libkernel",
                      Hle::Export::Func<&posix_pthread_rwlock_destroy, "1471ajPzxh0">,
                      Hle::Export::Func<&posix_pthread_rwlock_init, "ytQULN-nhL4">,
                      Hle::Export::Func<&posix_pthread_rwlock_rdlock, "iGjsr1WAtI0">,
                      Hle::Export::Func<&posix_pthread_rwlock_timedrdlock, "lb8lnYo-o7k">,
                      Hle::Export::Func<&posix_pthread_rwlock_timedwrlock, "9zklzAl9CGM">,
                      Hle::Export::Func<&posix_pthread_rwlock_tryrdlock, "SFxTMOfuCkE">,
                      Hle::Export::Func<&posix_pthread_rwlock_trywrlock, "XhWHn6P5R7U">,
                      Hle::Export::Func<&posix_pthread_rwlock_unlock, "EgmLo6EWgso">,
                      Hle::Export::Func<&posix_pthread_rwlock_wrlock, "sIlRvQqsN2Y">,
                      Hle::Export::Func<&posix_pthread_rwlockattr_destroy, "qsdmgXjqSgk">,
                      Hle::Export::Func<&posix_pthread_rwlockattr_getpshared, "VqEMuCv-qHY">,
                      Hle::Export::Func<&posix_pthread_rwlockattr_gettype_np, "l+bG5fsYkhg">,
                      Hle::Export::Func<&posix_pthread_rwlockattr_init, "xFebsA4YsFI">,
                      Hle::Export::Func<&posix_pthread_rwlockattr_setpshared, "OuKg+kRDD7U">,
                      Hle::Export::Func<&posix_pthread_rwlockattr_settype_np, "8NuOHiTr1Vw">,
                      Hle::Export::Func<&posix_pthread_rwlock_reltimedrdlock_np, "dYv-+If2GPk">,
                      Hle::Export::Func<&posix_pthread_rwlock_reltimedwrlock_np, "RRnSj8h8VR4">,
                      Hle::Export::Func<&posix_pthread_rwlock_setname_np, "Uwxgnsi3xeM">);

    // Orbis
    module.AddExports("libkernel", 1, "libkernel",
                      Hle::Export::Orbis<&posix_pthread_rwlockattr_destroy, "i2ifZ3fS2fo">,
                      Hle::Export::Orbis<&posix_pthread_rwlockattr_getpshared, "LcOZBHGqbFk">,
                      Hle::Export::Orbis<&posix_pthread_rwlockattr_gettype_np, "Kyls1ChFyrc">,
                      Hle::Export::Orbis<&posix_pthread_rwlockattr_init, "yOfGg-I1ZII">,
                      Hle::Export::Orbis<&posix_pthread_rwlockattr_setpshared, "-ZvQH18j10c">,
                      Hle::Export::Orbis<&posix_pthread_rwlockattr_settype_np, "h-OifiouBd8">,
                      Hle::Export::Orbis<&posix_pthread_rwlock_destroy, "BB+kb08Tl9A">,
                      Hle::Export::Orbis<&posix_pthread_rwlock_init, "6ULAa0fq4jA">,
                      Hle::Export::Orbis<&posix_pthread_rwlock_rdlock, "Ox9i0c7L5w0">,
                      Hle::Export::Orbis<&posix_pthread_rwlock_reltimedrdlock_np, "iPtZRWICjrM">,
                      Hle::Export::Orbis<&posix_pthread_rwlock_reltimedwrlock_np, "adh--6nIqTk">,
                      Hle::Export::Orbis<&posix_pthread_rwlock_tryrdlock, "XD3mDeybCnk">,
                      Hle::Export::Orbis<&posix_pthread_rwlock_trywrlock, "bIHoZCTomsI">,
                      Hle::Export::Orbis<&posix_pthread_rwlock_unlock, "+L98PIbGttk">,
                      Hle::Export::Orbis<&posix_pthread_rwlock_wrlock, "mqdNorrB+gI">);
}

} // namespace Libraries::Kernel
