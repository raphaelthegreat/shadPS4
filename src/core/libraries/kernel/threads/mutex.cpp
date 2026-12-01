// SPDX-FileCopyrightText: Copyright 2024-2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include <thread>
#include <fmt/format.h>

#include "common/arch.h"
#include "common/assert.h"
#include "common/types.h"
#include "core/libraries/kernel/kernel.h"
#include "core/libraries/kernel/posix_error.h"
#include "core/libraries/kernel/threads/pthread.h"
#include "core/libraries/libs.h"
#include "core/memory/dynlib.h"
#include "core/memory/errno.h"
#include "core/memory/thr.h"
#include "core/memory/umtx.h"
#include "core/memory/syscalls.h"

namespace Libraries::Kernel {

static constexpr u32 MUTEX_ADAPTIVE_SPINS = 2000;
static constexpr u32 UMUTEX_CONTESTED = 0x80000000u;
static constexpr u32 UMUTEX_ERROR_CHECK = 0x02u;
static constexpr u32 UMUTEX_PRIO_INHERIT = 0x04u;
static constexpr u32 UMUTEX_PRIO_PROTECT = 0x08u;
static constexpr s32 UMTX_OP_MUTEX_TRYLOCK = 4;
static constexpr s32 UMTX_OP_MUTEX_LOCK = 5;
static constexpr s32 UMTX_OP_MUTEX_UNLOCK = 6;
static constexpr s32 ClockRealtimeId = 0;

static u32 CurKernTid() {
    return static_cast<u32>(Core::CurThread(Core::CurProc()).td_tid);
}

static s32 ComputeRelTimeout(const OrbisKernelTimespec* abstime, u64 usec,
                             OrbisKernelTimespec& out) {
    if (abstime == THR_RELTIME) {
        out.tv_sec = static_cast<s64>(usec / 1'000'000ULL);
        out.tv_nsec = static_cast<s64>(usec % 1'000'000ULL) * 1000LL;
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
static std::mutex MutxStaticLock;

#define THR_MUTEX_INITIALIZER ((PthreadMutex*)NULL)
#define THR_ADAPTIVE_MUTEX_INITIALIZER ((PthreadMutex*)1)
#define THR_MUTEX_DESTROYED ((PthreadMutex*)2)

#if defined(ARCH_X86_64)
#define CPU_SPINWAIT __asm__ volatile("pause")
#elif defined(ARCH_ARM64)
#define CPU_SPINWAIT __asm__ volatile("yield")
#endif

#define CHECK_AND_INIT_MUTEX                                                                       \
    if (PthreadMutex* m = *mutex; m <= THR_MUTEX_DESTROYED) [[unlikely]] {                         \
        if (m == THR_MUTEX_DESTROYED) {                                                            \
            return POSIX_EINVAL;                                                                   \
        }                                                                                          \
        if (s32 ret = InitStatic(g_curthread, mutex); ret) {                                       \
            return ret;                                                                            \
        }                                                                                          \
        m = *mutex;                                                                                \
    }

static constexpr PthreadMutexAttr PthreadMutexattrDefault = {
    .m_type = PthreadMutexType::ErrorCheck, .m_protocol = PthreadMutexProt::None, .m_ceiling = 0};

static constexpr PthreadMutexAttr PthreadMutexattrAdaptiveDefault = {
    .m_type = PthreadMutexType::AdaptiveNp, .m_protocol = PthreadMutexProt::None, .m_ceiling = 0};

using CallocFun = void* (*)(size_t, size_t);

static s32 MutexInit(PthreadMutexT* mutex, const PthreadMutexAttr* mutex_attr, const char* name) {
    const PthreadMutexAttr* attr;
    if (mutex_attr == nullptr) {
        attr = &PthreadMutexattrDefault;
    } else {
        attr = mutex_attr;
        if (attr->m_type < PthreadMutexType::ErrorCheck || attr->m_type >= PthreadMutexType::Max) {
            return POSIX_EINVAL;
        }
        if (attr->m_protocol > PthreadMutexProt::Protect) {
            return POSIX_EINVAL;
        }
    }
    auto* pmutex = new (std::nothrow) PthreadMutex{};
    if (pmutex == nullptr) {
        return POSIX_ENOMEM;
    }

    if (name) {
        pmutex->name = name;
    } else {
        static std::atomic<s32> MutexId{0};
        pmutex->name = fmt::format("Mutex{}", MutexId.fetch_add(1));
    }

    pmutex->m_lock.owner.store(0, std::memory_order_relaxed);
    if (attr->m_type == PthreadMutexType::ErrorCheck) {
        pmutex->m_lock.flags |= UMUTEX_ERROR_CHECK;
    }
    if (attr->m_protocol == PthreadMutexProt::Inherit) {
        pmutex->m_lock.flags |= UMUTEX_PRIO_INHERIT;
    } else if (attr->m_protocol == PthreadMutexProt::Protect) {
        pmutex->m_lock.flags |= UMUTEX_PRIO_PROTECT;
        pmutex->m_lock.ceilings[0] = static_cast<u32>(attr->m_ceiling);
    }
    pmutex->m_flags = PthreadMutexFlags(attr->m_type);
    pmutex->m_count = 0;
    pmutex->m_spinloops = 0;
    pmutex->m_yieldloops = 0;
    pmutex->m_protocol = attr->m_protocol;
    if (attr->m_type == PthreadMutexType::AdaptiveNp) {
        pmutex->m_spinloops = MUTEX_ADAPTIVE_SPINS;
    }

    *mutex = pmutex;
    return 0;
}

static s32 InitStatic(Pthread* thread, PthreadMutexT* mutex) {
    std::scoped_lock lk{MutxStaticLock};

    if (*mutex == THR_MUTEX_INITIALIZER) {
        return MutexInit(mutex, &PthreadMutexattrDefault, nullptr);
    } else if (*mutex == THR_ADAPTIVE_MUTEX_INITIALIZER) {
        return MutexInit(mutex, &PthreadMutexattrAdaptiveDefault, nullptr);
    }
    return 0;
}

s32 PS4_SYSV_ABI posix_pthread_mutex_init(PthreadMutexT* mutex,
                                          const PthreadMutexAttrT* mutex_attr) {
    return MutexInit(mutex, mutex_attr ? *mutex_attr : nullptr, nullptr);
}

s32 PS4_SYSV_ABI posix_pthread_mutex_setname_np(PthreadMutexT* mutex, const char* name) {
    if (!name) {
        name = "SceNoNameMutex";
    }
    if (*mutex) {
        (*mutex)->name = name;
    }
    return 0;
}

s32 PS4_SYSV_ABI scePthreadMutexInit(PthreadMutexT* mutex, const PthreadMutexAttrT* mutex_attr,
                                     const char* name) {
    return MutexInit(mutex, mutex_attr ? *mutex_attr : nullptr, name);
}

s32 PS4_SYSV_ABI posix_pthread_mutex_destroy(PthreadMutexT* mutex) {
    PthreadMutexT m = *mutex;
    if (m < THR_MUTEX_DESTROYED) {
        return 0;
    }
    if (m == THR_MUTEX_DESTROYED) {
        return POSIX_EINVAL;
    }
    if (m->m_lock.owner.load(std::memory_order_acquire) != 0) {
        return POSIX_EBUSY;
    }
    *mutex = THR_MUTEX_DESTROYED;
    delete m;
    return 0;
}

s32 PthreadMutex::SelfTryLock() {
    switch (Type()) {
    case PthreadMutexType::ErrorCheck:
    case PthreadMutexType::Normal:
    case PthreadMutexType::AdaptiveNp:
        return POSIX_EBUSY;
    case PthreadMutexType::Recursive: {
        /* Increment the lock count: */
        if (m_count + 1 > 0) {
            m_count++;
            return 0;
        }
        return POSIX_EAGAIN;
    }
    default:
        return POSIX_EINVAL;
    }
}

s32 PthreadMutex::SelfLock(const OrbisKernelTimespec* abstime, u64 usec) {
    const auto DoSleep = [&] {
        if (abstime == THR_RELTIME) {
            std::this_thread::sleep_for(std::chrono::microseconds(usec));
            return POSIX_ETIMEDOUT;
        } else {
            if (abstime->tv_sec < 0 || abstime->tv_nsec < 0 || abstime->tv_nsec >= 1000000000) {
                return POSIX_EINVAL;
            } else {
                std::this_thread::sleep_until(abstime->TimePoint());
                return POSIX_ETIMEDOUT;
            }
        }
    };
    switch (Type()) {
    case PthreadMutexType::ErrorCheck:
    case PthreadMutexType::AdaptiveNp: {
        if (abstime) {
            return DoSleep();
        }
        /*
         * POSIX specifies that mutexes should return
         * EDEADLK if a recursive lock is detected.
         */
        return POSIX_EDEADLK;
    }
    case PthreadMutexType::Normal: {
        /*
         * What SS2 define as a 'normal' mutex.  Intentionally
         * deadlock on attempts to get a lock you already own.
         */
        if (abstime) {
            return DoSleep();
        }
        UNREACHABLE_MSG("Mutex deadlock occured");
        return 0;
    }
    case PthreadMutexType::Recursive: {
        /* Increment the lock count: */
        if (m_count + 1 > 0) {
            m_count++;
            return 0;
        }
        return POSIX_EAGAIN;
    }
    default:
        return POSIX_EINVAL;
    }
}

s32 PthreadMutex::Lock(const OrbisKernelTimespec* abstime, u64 usec) {
    const u32 tid = CurKernTid();
    if ((m_lock.owner.load(std::memory_order_acquire) & ~UMUTEX_CONTESTED) == tid) {
        return SelfLock(abstime, usec);
    }

    auto try_fast_acquire = [&]() -> bool {
        u32 expected = 0;
        return m_lock.owner.compare_exchange_strong(expected, tid, std::memory_order_acquire,
                                                    std::memory_order_relaxed);
    };

    if (m_protocol == PthreadMutexProt::None) [[likely]] {
        if (try_fast_acquire()) {
            return 0;
        }
        s32 count = m_spinloops;
        while (count--) {
            if (try_fast_acquire()) {
                return 0;
            }
            CPU_SPINWAIT;
        }
        count = m_yieldloops;
        while (count--) {
            std::this_thread::yield();
            if (try_fast_acquire()) {
                return 0;
            }
        }
    }

    OrbisKernelTimespec rem{};
    OrbisKernelTimespec* rem_ptr = nullptr;
    if (abstime != nullptr) {
        if (const s32 err = ComputeRelTimeout(abstime, usec, rem); err != 0) {
            return err;
        }
        rem_ptr = &rem;
    }

    Core::KernelError kerr;
    do {
        kerr = Core::InvokeHleSyscall([&] {
            return Core::SysUmtxOp(Core::CurThread(), &m_lock, UMTX_OP_MUTEX_LOCK, 0, nullptr,
                                   rem_ptr);
        });
    } while (kerr == Core::KernelError::Intr);
    return Core::ToErrno(kerr);
}

s32 PthreadMutex::TryLock() {
    const u32 tid = CurKernTid();
    if ((m_lock.owner.load(std::memory_order_acquire) & ~UMUTEX_CONTESTED) == tid) {
        return SelfTryLock();
    }
    if (m_protocol == PthreadMutexProt::None) [[likely]] {
        u32 expected = 0;
        if (m_lock.owner.compare_exchange_strong(expected, tid, std::memory_order_acquire,
                                                 std::memory_order_relaxed)) {
            return 0;
        }
    }
    const auto kerr =
        Core::SysUmtxOp(Core::CurThread(), &m_lock, UMTX_OP_MUTEX_TRYLOCK, 0, nullptr, nullptr);
    return Core::ToErrno(kerr);
}

s32 PS4_SYSV_ABI posix_pthread_mutex_trylock(PthreadMutexT* mutex) {
    CHECK_AND_INIT_MUTEX
    return (*mutex)->TryLock();
}

s32 PS4_SYSV_ABI posix_pthread_mutex_lock(PthreadMutexT* mutex) {
    CHECK_AND_INIT_MUTEX
    return (*mutex)->Lock(nullptr);
}

s32 PS4_SYSV_ABI posix_pthread_mutex_timedlock(PthreadMutexT* mutex,
                                               const OrbisKernelTimespec* abstime) {
    CHECK_AND_INIT_MUTEX
    return (*mutex)->Lock(abstime);
}

s32 PS4_SYSV_ABI posix_pthread_mutex_reltimedlock_np(PthreadMutexT* mutex, u64 usec) {
    CHECK_AND_INIT_MUTEX
    return (*mutex)->Lock(THR_RELTIME, usec);
}

s32 PthreadMutex::Unlock() {
    const u32 tid = CurKernTid();
    if ((m_lock.owner.load(std::memory_order_acquire) & ~UMUTEX_CONTESTED) != tid) [[unlikely]] {
        return POSIX_EPERM;
    }

    if (Type() == PthreadMutexType::Recursive && m_count > 0) [[unlikely]] {
        m_count--;
        return 0;
    }

    if (m_protocol == PthreadMutexProt::None) [[likely]] {
        u32 expected = tid;
        if (m_lock.owner.compare_exchange_strong(expected, 0, std::memory_order_release,
                                                 std::memory_order_relaxed)) {
            return 0;
        }
    }

    const auto kerr =
        Core::SysUmtxOp(Core::CurThread(), &m_lock, UMTX_OP_MUTEX_UNLOCK, 0, nullptr, nullptr);
    return Core::ToErrno(kerr);
}

s32 PS4_SYSV_ABI posix_pthread_mutex_unlock(PthreadMutexT* mutex) {
    PthreadMutex* mp = *mutex;
    if (mp <= THR_MUTEX_DESTROYED) [[unlikely]] {
        if (mp == THR_MUTEX_DESTROYED) {
            return POSIX_EINVAL;
        }
        return POSIX_EPERM;
    }
    return mp->Unlock();
}

s32 PS4_SYSV_ABI posix_pthread_mutex_getspinloops_np(PthreadMutexT* mutex, int* count) {
    CHECK_AND_INIT_MUTEX
    *count = (*mutex)->m_spinloops;
    return 0;
}

s32 PS4_SYSV_ABI posix_pthread_mutex_setspinloops_np(PthreadMutexT* mutex, s32 count) {
    CHECK_AND_INIT_MUTEX(*mutex)->m_spinloops = count;
    return 0;
}

s32 PS4_SYSV_ABI posix_pthread_mutex_getyieldloops_np(PthreadMutexT* mutex, int* count) {
    CHECK_AND_INIT_MUTEX
    *count = (*mutex)->m_yieldloops;
    return 0;
}

s32 PS4_SYSV_ABI posix_pthread_mutex_setyieldloops_np(PthreadMutexT* mutex, s32 count) {
    CHECK_AND_INIT_MUTEX(*mutex)->m_yieldloops = count;
    return 0;
}

s32 PS4_SYSV_ABI posix_pthread_mutex_isowned_np(PthreadMutexT* mutex) {
    PthreadMutex* m = *mutex;
    if (m <= THR_MUTEX_DESTROYED) {
        return 0;
    }
    return (m->m_lock.owner.load(std::memory_order_acquire) & ~UMUTEX_CONTESTED) == CurKernTid();
}

s32 PthreadMutex::IsOwned(Pthread* /*curthread*/) const {
    if (this <= THR_MUTEX_DESTROYED) [[unlikely]] {
        if (this == THR_MUTEX_DESTROYED) {
            return POSIX_EINVAL;
        }
        return POSIX_EPERM;
    }
    if ((m_lock.owner.load(std::memory_order_acquire) & ~UMUTEX_CONTESTED) != CurKernTid()) {
        return POSIX_EPERM;
    }
    return 0;
}

s32 PS4_SYSV_ABI posix_pthread_mutexattr_init(PthreadMutexAttrT* attr) {
    auto pattr = new (std::nothrow) PthreadMutexAttr{};
    if (pattr == nullptr) {
        return POSIX_ENOMEM;
    }
    memcpy(pattr, &PthreadMutexattrDefault, sizeof(PthreadMutexAttr));
    *attr = pattr;
    return 0;
}

s32 PS4_SYSV_ABI posix_pthread_mutexattr_setkind_np(PthreadMutexAttrT* attr,
                                                    PthreadMutexType kind) {
    if (attr == nullptr || *attr == nullptr) {
        *__Error() = POSIX_EINVAL;
        return -1;
    }
    (*attr)->m_type = kind;
    return 0;
}

s32 PS4_SYSV_ABI posix_pthread_mutexattr_getkind_np(PthreadMutexAttrT attr) {
    if (attr == nullptr) {
        *__Error() = POSIX_EINVAL;
        return -1;
    }
    return static_cast<int>(attr->m_type);
}

s32 PS4_SYSV_ABI posix_pthread_mutexattr_setprioceiling(PthreadMutexAttrT* attr, int prioceiling) {
    if (attr == nullptr || *attr == nullptr || (*attr)->m_protocol != PthreadMutexProt::Protect ||
        prioceiling > ORBIS_KERNEL_PRIO_FIFO_HIGHEST ||
        prioceiling < ORBIS_KERNEL_PRIO_FIFO_LOWEST) {
        return POSIX_EINVAL;
    }
    (*attr)->m_ceiling = prioceiling;
    return 0;
}

s32 PS4_SYSV_ABI posix_pthread_mutexattr_getprioceiling(PthreadMutexAttrT* attr, int* prioceiling) {
    if (attr == nullptr || *attr == nullptr || (*attr)->m_protocol != PthreadMutexProt::Protect) {
        return POSIX_EINVAL;
    }
    *prioceiling = (*attr)->m_ceiling;
    return 0;
}

s32 PS4_SYSV_ABI posix_pthread_mutexattr_setprotocol(PthreadMutexAttrT* mattr,
                                                     PthreadMutexProt protocol) {
    if (mattr == nullptr || *mattr == nullptr || (protocol < PthreadMutexProt::None) ||
        (protocol > PthreadMutexProt::Protect)) {
        return POSIX_EINVAL;
    }
    (*mattr)->m_protocol = protocol;
    (*mattr)->m_ceiling = ORBIS_KERNEL_PRIO_RR_HIGHEST;
    return 0;
}

s32 PS4_SYSV_ABI posix_pthread_mutexattr_getprotocol(PthreadMutexAttrT* mattr,
                                                     PthreadMutexProt* protocol) {
    if (mattr == nullptr || *mattr == nullptr) {
        return POSIX_EINVAL;
    }
    *protocol = (*mattr)->m_protocol;
    return 0;
}

s32 PS4_SYSV_ABI posix_pthread_mutexattr_setpshared(PthreadMutexAttrT* attr, s32 pshared) {
    constexpr s32 POSIX_PTHREAD_PROCESS_PRIVATE = 0;
    constexpr s32 POSIX_PTHREAD_PROCESS_SHARED = 1;
    if (!attr || !*attr || pshared != POSIX_PTHREAD_PROCESS_PRIVATE) {
        return POSIX_EINVAL;
    }
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI posix_pthread_mutexattr_getpshared(PthreadMutexAttrT* attr, s32* pshared) {
    if (!attr || !*attr) {
        return POSIX_EINVAL;
    }
    *pshared = 0;
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI posix_pthread_mutexattr_settype(PthreadMutexAttrT* attr, PthreadMutexType type) {
    if (attr == nullptr || *attr == nullptr || type < PthreadMutexType::ErrorCheck ||
        type >= PthreadMutexType::Max) {
        return POSIX_EINVAL;
    }
    (*attr)->m_type = type;
    return 0;
}

s32 PS4_SYSV_ABI posix_pthread_mutexattr_gettype(PthreadMutexAttrT* attr, PthreadMutexType* type) {
    if (attr == nullptr || *attr == nullptr || (*attr)->m_type >= PthreadMutexType::Max) {
        return POSIX_EINVAL;
    }
    *type = (*attr)->m_type;
    return 0;
}

s32 PS4_SYSV_ABI posix_pthread_mutexattr_destroy(PthreadMutexAttrT* attr) {
    if (attr == nullptr || *attr == nullptr) {
        return POSIX_EINVAL;
    }
    delete *attr;
    *attr = nullptr;
    return 0;
}

void RegisterMutex(HleModuleDefinition& module) {
    // Posix
    module.AddExports("libScePosix", 1, "libkernel",
                      Hle::Export::Func<&posix_pthread_mutex_init, "ttHNfU+qDBU">,
                      Hle::Export::Func<&posix_pthread_mutex_isowned_np, "gKqzW-zWhvY">,
                      Hle::Export::Func<&posix_pthread_mutex_lock, "7H0iTOciTLo">,
                      Hle::Export::Func<&posix_pthread_mutex_timedlock, "Io9+nTKXZtA">,
                      Hle::Export::Func<&posix_pthread_mutex_trylock, "K-jXhbt2gn4">,
                      Hle::Export::Func<&posix_pthread_mutex_unlock, "2Z+PpY6CaJg">,
                      Hle::Export::Func<&posix_pthread_mutex_getspinloops_np, "x4vQj3JKKmc">,
                      Hle::Export::Func<&posix_pthread_mutex_getyieldloops_np, "OxEIUqkByy4">,
                      Hle::Export::Func<&posix_pthread_mutex_setspinloops_np, "5-ncLMtL5+g">,
                      Hle::Export::Func<&posix_pthread_mutex_setyieldloops_np, "frFuGprJmPc">,
                      Hle::Export::Func<&posix_pthread_mutex_destroy, "ltCfaGr2JGE">,
                      Hle::Export::Func<&posix_pthread_mutexattr_init, "dQHWEsJtoE4">,
                      Hle::Export::Func<&posix_pthread_mutexattr_getkind_np, "U6SNV+RnyLQ">,
                      Hle::Export::Func<&posix_pthread_mutexattr_getprioceiling, "+m8+quqOwhM">,
                      Hle::Export::Func<&posix_pthread_mutexattr_getprotocol, "yDaWxUE50s0">,
                      Hle::Export::Func<&posix_pthread_mutexattr_getpshared, "PmL-TwKUzXI">,
                      Hle::Export::Func<&posix_pthread_mutexattr_gettype, "GZFlI7RhuQo">,
                      Hle::Export::Func<&posix_pthread_mutexattr_setkind_np, "J9rlRuQ8H5s">,
                      Hle::Export::Func<&posix_pthread_mutexattr_setprioceiling, "ZLvf6lVAc4M">,
                      Hle::Export::Func<&posix_pthread_mutexattr_setprotocol, "5txKfcMUAok">,
                      Hle::Export::Func<&posix_pthread_mutexattr_setpshared, "EXv3ztGqtDM">,
                      Hle::Export::Func<&posix_pthread_mutexattr_settype, "mDmgMOGVUqg">,
                      Hle::Export::Func<&posix_pthread_mutexattr_destroy, "HF7lK46xzjY">);

    // Posix-Kernel
    module.AddExports("libkernel", 1, "libkernel",
                      Hle::Export::Func<&posix_pthread_mutex_init, "ttHNfU+qDBU">,
                      Hle::Export::Func<&posix_pthread_mutex_isowned_np, "gKqzW-zWhvY">,
                      Hle::Export::Func<&posix_pthread_mutex_lock, "7H0iTOciTLo">,
                      Hle::Export::Func<&posix_pthread_mutex_timedlock, "Io9+nTKXZtA">,
                      Hle::Export::Func<&posix_pthread_mutex_trylock, "K-jXhbt2gn4">,
                      Hle::Export::Func<&posix_pthread_mutex_unlock, "2Z+PpY6CaJg">,
                      Hle::Export::Func<&posix_pthread_mutex_getspinloops_np, "x4vQj3JKKmc">,
                      Hle::Export::Func<&posix_pthread_mutex_getyieldloops_np, "OxEIUqkByy4">,
                      Hle::Export::Func<&posix_pthread_mutex_setspinloops_np, "5-ncLMtL5+g">,
                      Hle::Export::Func<&posix_pthread_mutex_setyieldloops_np, "frFuGprJmPc">,
                      Hle::Export::Func<&posix_pthread_mutex_destroy, "ltCfaGr2JGE">,
                      Hle::Export::Func<&posix_pthread_mutexattr_init, "dQHWEsJtoE4">,
                      Hle::Export::Func<&posix_pthread_mutexattr_getkind_np, "U6SNV+RnyLQ">,
                      Hle::Export::Func<&posix_pthread_mutexattr_getprioceiling, "+m8+quqOwhM">,
                      Hle::Export::Func<&posix_pthread_mutexattr_getprotocol, "yDaWxUE50s0">,
                      Hle::Export::Func<&posix_pthread_mutexattr_getpshared, "PmL-TwKUzXI">,
                      Hle::Export::Func<&posix_pthread_mutexattr_gettype, "GZFlI7RhuQo">,
                      Hle::Export::Func<&posix_pthread_mutexattr_setkind_np, "J9rlRuQ8H5s">,
                      Hle::Export::Func<&posix_pthread_mutexattr_setprioceiling, "ZLvf6lVAc4M">,
                      Hle::Export::Func<&posix_pthread_mutexattr_setprotocol, "5txKfcMUAok">,
                      Hle::Export::Func<&posix_pthread_mutexattr_setpshared, "EXv3ztGqtDM">,
                      Hle::Export::Func<&posix_pthread_mutexattr_settype, "mDmgMOGVUqg">,
                      Hle::Export::Func<&posix_pthread_mutexattr_destroy, "HF7lK46xzjY">,
                      Hle::Export::Func<&posix_pthread_mutex_setname_np, "nTxZBp8YNGc">,
                      Hle::Export::Func<&posix_pthread_mutex_reltimedlock_np, "nbQ0bXMRlhk">);

    module.AddExports("libkernel_psmkit", 1, "libkernel",
                      Hle::Export::Func<&posix_pthread_mutex_setname_np, "nTxZBp8YNGc">,
                      Hle::Export::Func<&posix_pthread_mutex_reltimedlock_np, "nbQ0bXMRlhk">);

    // Orbis
    module.AddExports("libkernel", 1, "libkernel",
                      Hle::Export::Orbis<&scePthreadMutexInit, "cmo1RIYva9o">,
                      Hle::Export::Orbis<&posix_pthread_mutex_init, "qH1gXoq71RY">,
                      Hle::Export::Orbis<&posix_pthread_mutex_isowned_np, "W6OrTBO95UY">,
                      Hle::Export::Orbis<&posix_pthread_mutex_lock, "9UK1vLZQft4">,
                      Hle::Export::Orbis<&posix_pthread_mutex_reltimedlock_np, "IafI2PxcPnQ">,
                      Hle::Export::Orbis<&posix_pthread_mutex_trylock, "upoVrzMHFeE">,
                      Hle::Export::Orbis<&posix_pthread_mutex_unlock, "tn3VlD0hG60">,
                      Hle::Export::Orbis<&posix_pthread_mutex_getspinloops_np, "pOmNmyRKlIE">,
                      Hle::Export::Orbis<&posix_pthread_mutex_getyieldloops_np, "AWS3NyViL9o">,
                      Hle::Export::Orbis<&posix_pthread_mutex_setspinloops_np, "42YkUouoMI0">,
                      Hle::Export::Orbis<&posix_pthread_mutex_setyieldloops_np, "bP+cqFmBW+A">,
                      Hle::Export::Orbis<&posix_pthread_mutex_destroy, "2Of0f+3mhhE">,
                      Hle::Export::Orbis<&posix_pthread_mutexattr_init, "n2MMpvU8igI">,
                      Hle::Export::Orbis<&posix_pthread_mutexattr_init, "F8bUHwAG284">,
                      Hle::Export::Orbis<&posix_pthread_mutexattr_getkind_np, "rH2mWEndluc">,
                      Hle::Export::Orbis<&posix_pthread_mutexattr_getprioceiling, "SgjMpyH9Z9I">,
                      Hle::Export::Orbis<&posix_pthread_mutexattr_getprotocol, "GoTmFeui+hQ">,
                      Hle::Export::Orbis<&posix_pthread_mutexattr_getpshared, "losEubHc64c">,
                      Hle::Export::Orbis<&posix_pthread_mutexattr_gettype, "gquEhBrS2iw">,
                      Hle::Export::Orbis<&posix_pthread_mutexattr_setkind_np, "UWZbVSFze24">,
                      Hle::Export::Orbis<&posix_pthread_mutexattr_setprioceiling, "532IaQguwMg">,
                      Hle::Export::Orbis<&posix_pthread_mutexattr_setprotocol, "1FGvU0i9saQ">,
                      Hle::Export::Orbis<&posix_pthread_mutexattr_setpshared, "mxKx9bxXF2I">,
                      Hle::Export::Orbis<&posix_pthread_mutexattr_settype, "iMp8QpE+XO4">,
                      Hle::Export::Orbis<&posix_pthread_mutexattr_destroy, "smWEktiyyG0">);
}

} // namespace Libraries::Kernel
