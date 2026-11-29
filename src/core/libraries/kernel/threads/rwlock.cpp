// SPDX-FileCopyrightText: Copyright 2024-2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include <chrono>

#include "common/elf_info.h"
#include "core/libraries/kernel/kernel.h"
#include "core/libraries/kernel/posix_error.h"
#include "core/libraries/kernel/process.h"
#include "core/libraries/kernel/threads/pthread.h"
#include "core/libraries/libs.h"

namespace Libraries::Kernel {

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

int PthreadRwlock::Rdlock(const OrbisKernelTimespec* abstime) {
    Pthread* curthread = g_curthread;

    /*
     * POSIX said the validity of the abstimeout parameter need
     * not be checked if the lock can be immediately acquired.
     */
    if (lock.try_lock_shared()) {
        curthread->rdlock_count++;
        return 0;
    }
    if (abstime && (abstime->tv_nsec >= 1000000000 || abstime->tv_nsec < 0)) [[unlikely]] {
        return POSIX_EINVAL;
    }

    // Note: On interruption an attempt to relock the mutex is made.
    if (abstime != nullptr) {
        if (!lock.try_lock_shared_until(abstime->TimePoint())) {
            return POSIX_ETIMEDOUT;
        }
    } else {
        lock.lock_shared();
    }

    curthread->rdlock_count++;
    return 0;
}

int PthreadRwlock::Wrlock(const OrbisKernelTimespec* abstime) {
    Pthread* curthread = g_curthread;

    /*
     * POSIX said the validity of the abstimeout parameter need
     * not be checked if the lock can be immediately acquired.
     */
    if (lock.try_lock()) {
        owner = curthread;
        return 0;
    }

    if (abstime && (abstime->tv_nsec >= 1000000000 || abstime->tv_nsec < 0)) {
        return POSIX_EINVAL;
    }

    // Note: On interruption an attempt to relock the mutex is made.
    if (abstime != nullptr) {
        if (!lock.try_lock_until(abstime->TimePoint())) {
            return POSIX_ETIMEDOUT;
        }
    } else {
        lock.lock();
    }

    owner = curthread;
    return 0;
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

static OrbisKernelTimespec AbsTimeAfter(u32 usec) {
    using namespace std::chrono;
    const auto ns =
        duration_cast<nanoseconds>((system_clock::now() + microseconds{usec}).time_since_epoch())
            .count();
    return OrbisKernelTimespec{ns / 1000000000, ns % 1000000000};
}

int PS4_SYSV_ABI posix_pthread_rwlock_reltimedrdlock_np(PthreadRwlockT* rwlock, u32 usec) {
    PthreadRwlockT prwlock{};
    CHECK_AND_INIT_RWLOCK
    const auto abstime = AbsTimeAfter(usec);
    return prwlock->Rdlock(&abstime);
}

int PS4_SYSV_ABI posix_pthread_rwlock_reltimedwrlock_np(PthreadRwlockT* rwlock, u32 usec) {
    PthreadRwlockT prwlock{};
    CHECK_AND_INIT_RWLOCK
    const auto abstime = AbsTimeAfter(usec);
    return prwlock->Wrlock(&abstime);
}

int PS4_SYSV_ABI posix_pthread_rwlock_tryrdlock(PthreadRwlockT* rwlock) {
    Pthread* curthread = g_curthread;
    PthreadRwlockT prwlock{};
    CHECK_AND_INIT_RWLOCK

    if (!prwlock->lock.try_lock_shared()) {
        return POSIX_EBUSY;
    }

    curthread->rdlock_count++;
    return 0;
}

int PS4_SYSV_ABI posix_pthread_rwlock_trywrlock(PthreadRwlockT* rwlock) {
    Pthread* curthread = g_curthread;
    PthreadRwlockT prwlock{};
    CHECK_AND_INIT_RWLOCK

    if (!prwlock->lock.try_lock()) {
        return POSIX_EBUSY;
    }
    prwlock->owner = curthread;
    return 0;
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
    Pthread* curthread = g_curthread;
    PthreadRwlockT prwlock = *rwlock;
    if (prwlock <= THR_RWLOCK_DESTROYED) [[unlikely]] {
        return POSIX_EINVAL;
    }

    if (prwlock->owner == curthread) {
        prwlock->owner = nullptr;
        prwlock->lock.unlock();
    } else {
        if (prwlock->owner == nullptr) {
            curthread->rdlock_count--;
        }
        prwlock->lock.unlock_shared();
    }

    return 0;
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
    auto& libkernel = module.AddLibrary("libkernel", 1, "libkernel");
    auto& libScePosix = module.AddLibrary("libScePosix", 1, "libkernel");
    ASSERT_MSG(sceKernelGetCompiledSdkVersion(&sdk_version) == 0, "Failed to get SDK version");

    // Posix-Kernel
    LIB_FUNCTION(libkernel, "1471ajPzxh0", posix_pthread_rwlock_destroy);
    LIB_FUNCTION(libkernel, "ytQULN-nhL4", posix_pthread_rwlock_init);
    LIB_FUNCTION(libkernel, "iGjsr1WAtI0", posix_pthread_rwlock_rdlock);
    LIB_FUNCTION(libkernel, "lb8lnYo-o7k", posix_pthread_rwlock_timedrdlock);
    LIB_FUNCTION(libkernel, "9zklzAl9CGM", posix_pthread_rwlock_timedwrlock);
    LIB_FUNCTION(libkernel, "SFxTMOfuCkE", posix_pthread_rwlock_tryrdlock);
    LIB_FUNCTION(libkernel, "XhWHn6P5R7U", posix_pthread_rwlock_trywrlock);
    LIB_FUNCTION(libkernel, "EgmLo6EWgso", posix_pthread_rwlock_unlock);
    LIB_FUNCTION(libkernel, "sIlRvQqsN2Y", posix_pthread_rwlock_wrlock);
    LIB_FUNCTION(libkernel, "qsdmgXjqSgk", posix_pthread_rwlockattr_destroy);
    LIB_FUNCTION(libkernel, "VqEMuCv-qHY", posix_pthread_rwlockattr_getpshared);
    LIB_FUNCTION(libkernel, "l+bG5fsYkhg", posix_pthread_rwlockattr_gettype_np);
    LIB_FUNCTION(libkernel, "xFebsA4YsFI", posix_pthread_rwlockattr_init);
    LIB_FUNCTION(libkernel, "OuKg+kRDD7U", posix_pthread_rwlockattr_setpshared);
    LIB_FUNCTION(libkernel, "8NuOHiTr1Vw", posix_pthread_rwlockattr_settype_np);
    LIB_FUNCTION(libkernel, "dYv-+If2GPk", posix_pthread_rwlock_reltimedrdlock_np);
    LIB_FUNCTION(libkernel, "RRnSj8h8VR4", posix_pthread_rwlock_reltimedwrlock_np);
    LIB_FUNCTION(libkernel, "Uwxgnsi3xeM", posix_pthread_rwlock_setname_np);

    // Posix
    LIB_FUNCTION(libScePosix, "1471ajPzxh0", posix_pthread_rwlock_destroy);
    LIB_FUNCTION(libScePosix, "ytQULN-nhL4", posix_pthread_rwlock_init);
    LIB_FUNCTION(libScePosix, "iGjsr1WAtI0", posix_pthread_rwlock_rdlock);
    LIB_FUNCTION(libScePosix, "lb8lnYo-o7k", posix_pthread_rwlock_timedrdlock);
    LIB_FUNCTION(libScePosix, "9zklzAl9CGM", posix_pthread_rwlock_timedwrlock);
    LIB_FUNCTION(libScePosix, "SFxTMOfuCkE", posix_pthread_rwlock_tryrdlock);
    LIB_FUNCTION(libScePosix, "XhWHn6P5R7U", posix_pthread_rwlock_trywrlock);
    LIB_FUNCTION(libScePosix, "EgmLo6EWgso", posix_pthread_rwlock_unlock);
    LIB_FUNCTION(libScePosix, "sIlRvQqsN2Y", posix_pthread_rwlock_wrlock);
    LIB_FUNCTION(libScePosix, "qsdmgXjqSgk", posix_pthread_rwlockattr_destroy);
    LIB_FUNCTION(libScePosix, "VqEMuCv-qHY", posix_pthread_rwlockattr_getpshared);
    LIB_FUNCTION(libScePosix, "l+bG5fsYkhg", posix_pthread_rwlockattr_gettype_np);
    LIB_FUNCTION(libScePosix, "xFebsA4YsFI", posix_pthread_rwlockattr_init);
    LIB_FUNCTION(libScePosix, "OuKg+kRDD7U", posix_pthread_rwlockattr_setpshared);
    LIB_FUNCTION(libScePosix, "8NuOHiTr1Vw", posix_pthread_rwlockattr_settype_np);
    LIB_FUNCTION(libScePosix, "dYv-+If2GPk", posix_pthread_rwlock_reltimedrdlock_np);
    LIB_FUNCTION(libScePosix, "RRnSj8h8VR4", posix_pthread_rwlock_reltimedwrlock_np);
    LIB_FUNCTION(libScePosix, "Uwxgnsi3xeM", posix_pthread_rwlock_setname_np);

    // Orbis
    ORBIS_FUNCTION(libkernel, "i2ifZ3fS2fo", posix_pthread_rwlockattr_destroy);
    ORBIS_FUNCTION(libkernel, "LcOZBHGqbFk", posix_pthread_rwlockattr_getpshared);
    ORBIS_FUNCTION(libkernel, "Kyls1ChFyrc", posix_pthread_rwlockattr_gettype_np);
    ORBIS_FUNCTION(libkernel, "yOfGg-I1ZII", posix_pthread_rwlockattr_init);
    ORBIS_FUNCTION(libkernel, "-ZvQH18j10c", posix_pthread_rwlockattr_setpshared);
    ORBIS_FUNCTION(libkernel, "h-OifiouBd8", posix_pthread_rwlockattr_settype_np);
    ORBIS_FUNCTION(libkernel, "BB+kb08Tl9A", posix_pthread_rwlock_destroy);
    ORBIS_FUNCTION(libkernel, "6ULAa0fq4jA", posix_pthread_rwlock_init);
    ORBIS_FUNCTION(libkernel, "Ox9i0c7L5w0", posix_pthread_rwlock_rdlock);
    ORBIS_FUNCTION(libkernel, "iPtZRWICjrM", posix_pthread_rwlock_reltimedrdlock_np);
    ORBIS_FUNCTION(libkernel, "adh--6nIqTk", posix_pthread_rwlock_reltimedwrlock_np);
    ORBIS_FUNCTION(libkernel, "XD3mDeybCnk", posix_pthread_rwlock_tryrdlock);
    ORBIS_FUNCTION(libkernel, "bIHoZCTomsI", posix_pthread_rwlock_trywrlock);
    ORBIS_FUNCTION(libkernel, "+L98PIbGttk", posix_pthread_rwlock_unlock);
    ORBIS_FUNCTION(libkernel, "mqdNorrB+gI", posix_pthread_rwlock_wrlock);
}

} // namespace Libraries::Kernel
