// SPDX-FileCopyrightText: Copyright 2025-2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include <algorithm>
#include <chrono>
#include <cstring>
#include <fmt/format.h>

#include "common/assert.h"
#include "core/libraries/kernel/kernel.h"
#include "core/libraries/kernel/posix_error.h"
#include "core/libraries/kernel/threads/pthread.h"
#include "core/libraries/kernel/threads/thread_state.h"
#include "core/libraries/libs.h"
#include "core/memory/dynlib.h"
#include "core/memory/errno.h"
#include "core/memory/thr.h"
#include "core/memory/umtx.h"

namespace Libraries::Kernel {

static constexpr s32 UMTX_OP_CV_WAIT = 8;
static constexpr s32 UMTX_OP_CV_SIGNAL = 9;
static constexpr s32 UMTX_OP_CV_BROADCAST = 10;
static constexpr u64 CVWAIT_ABSTIME = 0x02ULL;
static constexpr u64 CVWAIT_CLOCKID = 0x04ULL;

static std::mutex CondStaticLock;

#define THR_COND_INITIALIZER ((PthreadCond*)nullptr)
#define THR_COND_DESTROYED ((PthreadCond*)1)

static constexpr PthreadCondAttr PthreadCondattrDefault = {
    .c_pshared = 0,
    .c_clockid = ClockId::Realtime,
};

static int CondInit(PthreadCondT* cond, const PthreadCondAttrT* cond_attr, const char* name) {
    auto* cvp = new (std::nothrow) PthreadCond{};
    if (cvp == nullptr) {
        return POSIX_ENOMEM;
    }

    if (name) {
        cvp->name = name;
    } else {
        static std::atomic<int> CondId{0};
        cvp->name = fmt::format("Cond{}", CondId.fetch_add(1));
    }

    if (cond_attr == nullptr || *cond_attr == nullptr) {
        cvp->clock_id = ClockId::Realtime;
    } else {
        // if ((*cond_attr)->c_pshared) {
        //     cvp->flags |= USYNC_PROCESS_SHARED;
        // }
        cvp->clock_id = (*cond_attr)->c_clockid;
    }
    *cond = cvp;
    return 0;
}

static int InitStatic(Pthread* thread, PthreadCondT* cond) {
    std::scoped_lock lk{CondStaticLock};
    if (*cond == nullptr) {
        return CondInit(cond, nullptr, nullptr);
    }
    return 0;
}

#define CHECK_AND_INIT_COND                                                                        \
    if (cvp = *cond; cvp <= THR_COND_DESTROYED) [[unlikely]] {                                     \
        if (cvp == THR_COND_INITIALIZER) {                                                         \
            int ret;                                                                               \
            ret = InitStatic(g_curthread, cond);                                                   \
            if (ret)                                                                               \
                return (ret);                                                                      \
        } else if (cvp == THR_COND_DESTROYED) {                                                    \
            return POSIX_EINVAL;                                                                   \
        }                                                                                          \
        cvp = *cond;                                                                               \
    }

int PS4_SYSV_ABI posix_pthread_cond_init(PthreadCondT* cond, const PthreadCondAttrT* cond_attr) {
    *cond = nullptr;
    return CondInit(cond, cond_attr, nullptr);
}

int PS4_SYSV_ABI posix_pthread_cond_setname_np(PthreadCondT* cond, const char* name) {
    if (!name) {
        return POSIX_EINVAL;
    }
    if (*cond) {
        (*cond)->name = name;
    }
    return 0;
}

int PS4_SYSV_ABI scePthreadCondInit(PthreadCondT* cond, const PthreadCondAttrT* cond_attr,
                                    const char* name) {
    *cond = nullptr;
    return CondInit(cond, cond_attr, name);
}

int PS4_SYSV_ABI posix_pthread_cond_destroy(PthreadCondT* cond) {
    PthreadCond* cvp = *cond;
    if (cvp == THR_COND_INITIALIZER) {
        return 0;
    }
    if (cvp == THR_COND_DESTROYED) {
        return POSIX_EINVAL;
    }
    cvp = *cond;
    *cond = THR_COND_DESTROYED;
    delete cvp;
    return 0;
}

int PthreadCond::Wait(PthreadMutexT* mutex, const OrbisKernelTimespec* abstime, u64 usec) {
    PthreadMutex* mp = *mutex;
    if (const int error = mp->IsOwned(g_curthread); error != 0) {
        return error;
    }

    PthreadTestCancel();

    OrbisKernelTimespec rel_ts{};
    void* ts_ptr = nullptr;
    u64 wflags = 0;

    if (abstime == THR_RELTIME) {
        rel_ts.tv_sec = static_cast<s64>(usec / 1'000'000ULL);
        rel_ts.tv_nsec = static_cast<s64>(usec % 1'000'000ULL) * 1000LL;
        ts_ptr = &rel_ts;
    } else if (abstime != nullptr) {
        if (abstime->tv_sec < 0 || abstime->tv_nsec < 0 || abstime->tv_nsec >= 1'000'000'000) {
            return POSIX_EINVAL;
        }
        c_kerncv.clockid = static_cast<u32>(clock_id);
        ts_ptr = const_cast<OrbisKernelTimespec*>(abstime);
        wflags = CVWAIT_ABSTIME | CVWAIT_CLOCKID;
    }

    const int recurse = mp->m_count;
    mp->m_count = 0;

    const auto kerr = Core::InvokeHleSyscall([&] {
        return Core::SysUmtxOp(Core::CurThread(), &c_kerncv, UMTX_OP_CV_WAIT, wflags, &mp->m_lock,
                               ts_ptr);
    });

    const int relock_err = mp->CvLock(recurse);
    PthreadTestCancel();

    if (kerr == Core::KernelError::Ok || kerr == Core::KernelError::Intr) {
        return relock_err;
    }
    return Core::ToErrno(kerr);
}

int PS4_SYSV_ABI posix_pthread_cond_wait(PthreadCondT* cond, PthreadMutexT* mutex) {
    PthreadCond* cvp{};
    CHECK_AND_INIT_COND
    return cvp->Wait(mutex, nullptr);
}

int PS4_SYSV_ABI posix_pthread_cond_timedwait(PthreadCondT* cond, PthreadMutexT* mutex,
                                              const OrbisKernelTimespec* abstime) {
    if (abstime == nullptr || abstime->tv_sec < 0 || abstime->tv_nsec < 0 ||
        abstime->tv_nsec >= 1000000000) {
        return POSIX_EINVAL;
    }

    PthreadCond* cvp{};
    CHECK_AND_INIT_COND
    return cvp->Wait(mutex, abstime);
}

int PS4_SYSV_ABI posix_pthread_cond_reltimedwait_np(PthreadCondT* cond, PthreadMutexT* mutex,
                                                    u64 usec) {
    PthreadCond* cvp{};
    CHECK_AND_INIT_COND
    return cvp->Wait(mutex, THR_RELTIME, usec);
}

int PthreadCond::Signal(Pthread* thread) {
    if (thread) {
        auto* thread_state = ThrState::Instance();
        int ret = thread_state->FindThread(thread, false);
        if (ret != ORBIS_OK) {
            return ret;
        }
        thread->lock->unlock();
    }

    if (c_kerncv.has_waiters.load(std::memory_order_acquire) != 0) {
        const s32 op = thread != nullptr ? UMTX_OP_CV_BROADCAST : UMTX_OP_CV_SIGNAL;
        Core::SysUmtxOp(Core::CurThread(), &c_kerncv, op, 0, nullptr, nullptr);
    }
    return 0;
}

int PthreadCond::Broadcast() {
    if (c_kerncv.has_waiters.load(std::memory_order_acquire) != 0) {
        Core::SysUmtxOp(Core::CurThread(), &c_kerncv, UMTX_OP_CV_BROADCAST, 0, nullptr, nullptr);
    }
    return 0;
}

int PS4_SYSV_ABI posix_pthread_cond_signal(PthreadCondT* cond) {
    PthreadCond* cvp{};
    CHECK_AND_INIT_COND
    return cvp->Signal(nullptr);
}

int PS4_SYSV_ABI posix_pthread_cond_signalto_np(PthreadCondT* cond, Pthread* thread) {
    PthreadCond* cvp{};
    CHECK_AND_INIT_COND
    return cvp->Signal(thread);
}

int PS4_SYSV_ABI posix_pthread_cond_broadcast(PthreadCondT* cond) {
    PthreadCond* cvp{};
    CHECK_AND_INIT_COND
    cvp->Broadcast();
    return 0;
}

int PS4_SYSV_ABI posix_pthread_condattr_init(PthreadCondAttrT* attr) {
    auto* pattr = new (std::nothrow) PthreadCondAttr{};
    if (pattr == nullptr) {
        return POSIX_ENOMEM;
    }
    memcpy(pattr, &PthreadCondattrDefault, sizeof(PthreadCondAttr));
    *attr = pattr;
    return 0;
}

int PS4_SYSV_ABI posix_pthread_condattr_destroy(PthreadCondAttrT* attr) {
    if (attr == nullptr || *attr == nullptr) {
        return POSIX_EINVAL;
    }
    delete *attr;
    *attr = nullptr;
    return 0;
}

int PS4_SYSV_ABI posix_pthread_condattr_getclock(const PthreadCondAttrT* attr, ClockId* clock_id) {
    if (attr == nullptr || *attr == nullptr) {
        return POSIX_EINVAL;
    }
    *clock_id = (*attr)->c_clockid;
    return 0;
}

int PS4_SYSV_ABI posix_pthread_condattr_setclock(PthreadCondAttrT* attr, ClockId clock_id) {
    if (attr == nullptr || *attr == nullptr) {
        return POSIX_EINVAL;
    }
    if (clock_id != ClockId::Realtime && clock_id != ClockId::Virtual &&
        clock_id != ClockId::Prof && clock_id != ClockId::Monotonic) {
        return POSIX_EINVAL;
    }
    (*attr)->c_clockid = clock_id;
    return 0;
}

int PS4_SYSV_ABI posix_pthread_condattr_getpshared(const PthreadCondAttrT* attr, int* pshared) {
    if (attr == nullptr || *attr == nullptr) {
        return POSIX_EINVAL;
    }
    *pshared = 0;
    return 0;
}

int PS4_SYSV_ABI posix_pthread_condattr_setpshared(PthreadCondAttrT* attr, int pshared) {
    if (attr == nullptr || *attr == nullptr) {
        return POSIX_EINVAL;
    }
    if (pshared != 0) {
        return POSIX_EINVAL;
    }
    return 0;
}

void RegisterCond(HleModuleDefinition& module) {
    // Posix
    module.AddExports("libScePosix", 1, "libkernel",
                      Hle::Export::Func<&posix_pthread_condattr_init, "mKoTx03HRWA">,
                      Hle::Export::Func<&posix_pthread_condattr_setpshared, "3BpP850hBT4">,
                      Hle::Export::Func<&posix_pthread_condattr_setclock, "EjllaAqAPZo">,
                      Hle::Export::Func<&posix_pthread_condattr_getpshared, "h0qUqSuOmC8">,
                      Hle::Export::Func<&posix_pthread_condattr_getclock, "cTDYxTUNPhM">,
                      Hle::Export::Func<&posix_pthread_condattr_destroy, "dJcuQVn6-Iw">,
                      Hle::Export::Func<&posix_pthread_cond_init, "0TyVk4MSLt0">,
                      Hle::Export::Func<&posix_pthread_cond_reltimedwait_np, "K953PF5u6Pc">,
                      Hle::Export::Func<&posix_pthread_cond_timedwait, "27bAgiJmOh0">,
                      Hle::Export::Func<&posix_pthread_cond_wait, "Op8TBGY5KHg">,
                      Hle::Export::Func<&posix_pthread_cond_signal, "2MOy+rUfuhQ">,
                      Hle::Export::Func<&posix_pthread_cond_signalto_np, "CI6Qy73ae10">,
                      Hle::Export::Func<&posix_pthread_cond_broadcast, "mkx2fVhNMsg">,
                      Hle::Export::Func<&posix_pthread_cond_destroy, "RXXqi4CtF8w">);

    // Posix-Kernel
    module.AddExports("libkernel", 1, "libkernel",
                      Hle::Export::Func<&posix_pthread_condattr_init, "mKoTx03HRWA">,
                      Hle::Export::Func<&posix_pthread_condattr_setpshared, "3BpP850hBT4">,
                      Hle::Export::Func<&posix_pthread_condattr_setclock, "EjllaAqAPZo">,
                      Hle::Export::Func<&posix_pthread_condattr_getpshared, "h0qUqSuOmC8">,
                      Hle::Export::Func<&posix_pthread_condattr_getclock, "cTDYxTUNPhM">,
                      Hle::Export::Func<&posix_pthread_condattr_destroy, "dJcuQVn6-Iw">,
                      Hle::Export::Func<&posix_pthread_cond_init, "0TyVk4MSLt0">,
                      Hle::Export::Func<&posix_pthread_cond_reltimedwait_np, "K953PF5u6Pc">,
                      Hle::Export::Func<&posix_pthread_cond_timedwait, "27bAgiJmOh0">,
                      Hle::Export::Func<&posix_pthread_cond_wait, "Op8TBGY5KHg">,
                      Hle::Export::Func<&posix_pthread_cond_signal, "2MOy+rUfuhQ">,
                      Hle::Export::Func<&posix_pthread_cond_signalto_np, "CI6Qy73ae10">,
                      Hle::Export::Func<&posix_pthread_cond_broadcast, "mkx2fVhNMsg">,
                      Hle::Export::Func<&posix_pthread_cond_destroy, "RXXqi4CtF8w">,
                      Hle::Export::Func<&posix_pthread_cond_setname_np, "EZ8h70dtFLg">);

    module.AddExports("libkernel_psmkit", 1, "libkernel",
                      Hle::Export::Func<&posix_pthread_cond_setname_np, "EZ8h70dtFLg">);

    // Orbis
    module.AddExports("libkernel", 1, "libkernel",
                      Hle::Export::Orbis<&posix_pthread_condattr_init, "m5-2bsNfv7s">,
                      Hle::Export::Orbis<&posix_pthread_condattr_setpshared, "6xMew9+rZwI">,
                      Hle::Export::Orbis<&posix_pthread_condattr_setclock, "c-bxj027czs">,
                      Hle::Export::Orbis<&posix_pthread_condattr_getpshared, "Dn-DRWi9t54">,
                      Hle::Export::Orbis<&posix_pthread_condattr_getclock, "6qM3kO5S3Oo">,
                      Hle::Export::Orbis<&posix_pthread_condattr_destroy, "waPcxYiR3WA">,
                      Hle::Export::Orbis<&scePthreadCondInit, "2Tb92quprl0">,
                      Hle::Export::Orbis<&posix_pthread_cond_reltimedwait_np, "BmMjYxmew1w">,
                      Hle::Export::Orbis<&posix_pthread_cond_wait, "WKAXJ4XBPQ4">,
                      Hle::Export::Orbis<&posix_pthread_cond_signal, "kDh-NfxgMtE">,
                      Hle::Export::Orbis<&posix_pthread_cond_signalto_np, "o69RpYO-Mu0">,
                      Hle::Export::Orbis<&posix_pthread_cond_broadcast, "JGgj7Uvrl+A">,
                      Hle::Export::Orbis<&posix_pthread_cond_destroy, "g+PZd2hiacg">);
}

} // namespace Libraries::Kernel
