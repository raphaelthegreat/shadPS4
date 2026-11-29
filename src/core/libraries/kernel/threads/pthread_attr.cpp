// SPDX-FileCopyrightText: Copyright 2025-2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include "core/libraries/kernel/kernel.h"
#include "core/libraries/kernel/posix_error.h"
#include "core/libraries/kernel/threads/pthread.h"
#include "core/libraries/kernel/threads/thread_state.h"
#include "core/libraries/libs.h"

namespace Libraries::Kernel {

static constexpr u32 PthreadStackMin = 16_KB;

struct PthreadPrio {
    s32 pri_min;
    s32 pri_max;
    s32 pri_default;
};

static constexpr std::array<PthreadPrio, 3> ThrPriorities = {{
    {0x100, 0x2FF, 0x2BC}, // Fifo
    {0x300, 0x3BF, 0x384}, // Other
    {0x100, 0x2FF, 0x2BC}, // Round-Robin
}};

PthreadAttr PthreadAttrDefault = {
    .sched_policy = SchedPolicy::Fifo,
    .sched_inherit = PthreadInheritSched,
    .prio = ORBIS_KERNEL_PRIO_FIFO_DEFAULT,
    .suspend = false,
    .flags = PthreadAttrFlags::ScopeSystem,
    .stackaddr_attr = nullptr,
    .stacksize_attr = ThrStackDefault,
    .guardsize_attr = ThrGuardDefault,
    .cpusetsize = 0,
    .cpuset = nullptr,
};

int PS4_SYSV_ABI posix_pthread_attr_destroy(PthreadAttrT* attr) {
    if (attr == nullptr || *attr == nullptr) {
        return POSIX_EINVAL;
    }
    delete *attr;
    *attr = nullptr;
    return 0;
}

int PS4_SYSV_ABI posix_pthread_attr_getdetachstate(const PthreadAttrT* attr, int* detachstate) {
    if (attr == nullptr || *attr == nullptr || detachstate == nullptr) {
        return POSIX_EINVAL;
    }
    *detachstate = True((*attr)->flags & PthreadAttrFlags::Detached);
    return 0;
}

int PS4_SYSV_ABI posix_pthread_attr_getguardsize(const PthreadAttrT* attr, size_t* guardsize) {
    if (attr == nullptr || *attr == nullptr || guardsize == nullptr) {
        return POSIX_EINVAL;
    }
    *guardsize = (*attr)->guardsize_attr;
    return 0;
}

int PS4_SYSV_ABI posix_pthread_attr_getinheritsched(const PthreadAttrT* attr, int* sched_inherit) {
    if (attr == nullptr || *attr == nullptr) {
        return POSIX_EINVAL;
    }
    *sched_inherit = (*attr)->sched_inherit;
    return 0;
}

int PS4_SYSV_ABI posix_pthread_attr_getschedparam(const PthreadAttrT* attr, SchedParam* param) {
    if (attr == nullptr || *attr == nullptr || param == nullptr) {
        return POSIX_EINVAL;
    }
    param->sched_priority = (*attr)->prio;
    return 0;
}

int PS4_SYSV_ABI posix_pthread_attr_getschedpolicy(const PthreadAttrT* attr, SchedPolicy* policy) {
    if (attr == nullptr || *attr == nullptr || policy == nullptr) {
        return POSIX_EINVAL;
    }
    *policy = (*attr)->sched_policy;
    return 0;
}

int PS4_SYSV_ABI posix_pthread_attr_getscope(const PthreadAttrT* attr,
                                             PthreadAttrFlags* contentionscope) {
    if (attr == nullptr || *attr == nullptr || contentionscope == nullptr) {
        return POSIX_EINVAL;
    }
    *contentionscope = True((*attr)->flags & PthreadAttrFlags::ScopeSystem)
                           ? PthreadAttrFlags::ScopeSystem
                           : PthreadAttrFlags::ScopeProcess;
    return 0;
}

int PS4_SYSV_ABI posix_pthread_attr_getstack(const PthreadAttrT* attr, void** stackaddr,
                                             size_t* stacksize) {
    if (attr == nullptr || *attr == nullptr || stackaddr == nullptr || stacksize == nullptr) {
        return POSIX_EINVAL;
    }
    *stackaddr = (*attr)->stackaddr_attr;
    *stacksize = (*attr)->stacksize_attr;
    return 0;
}

int PS4_SYSV_ABI posix_pthread_attr_getstackaddr(const PthreadAttrT* attr, void** stackaddr) {
    if (attr == nullptr || *attr == nullptr || stackaddr == nullptr) {
        return POSIX_EINVAL;
    }
    *stackaddr = (*attr)->stackaddr_attr;
    return 0;
}

int PS4_SYSV_ABI posix_pthread_attr_getstacksize(const PthreadAttrT* attr, size_t* stacksize) {
    if (attr == nullptr || *attr == nullptr || stacksize == nullptr) {
        return POSIX_EINVAL;
    }
    *stacksize = (*attr)->stacksize_attr;
    return 0;
}

int PS4_SYSV_ABI posix_pthread_attr_init(PthreadAttrT* attr) {
    auto pattr = new (std::nothrow) PthreadAttr{};
    if (pattr == nullptr) {
        return POSIX_ENOMEM;
    }
    memcpy(pattr, &PthreadAttrDefault, sizeof(PthreadAttr));
    *attr = pattr;
    return 0;
}

int PS4_SYSV_ABI posix_pthread_attr_setcreatesuspend_np(PthreadAttrT* attr) {
    if (attr == nullptr || *attr == nullptr) {
        return POSIX_EINVAL;
    }
    (*attr)->suspend = 1;
    return 0;
}

int PS4_SYSV_ABI posix_pthread_attr_setschedpolicy(PthreadAttrT* attr, SchedPolicy policy) {
    if (attr == nullptr || *attr == nullptr) {
        return POSIX_EINVAL;
    } else if ((policy < SchedPolicy::Fifo) || (policy > SchedPolicy::RoundRobin)) {
        return POSIX_ENOTSUP;
    }
    (*attr)->sched_policy = policy;
    (*attr)->prio = ThrPriorities[u32(policy) - 1].pri_default;
    return 0;
}

int PS4_SYSV_ABI posix_pthread_attr_setscope(PthreadAttrT* attr, PthreadAttrFlags contentionscope) {
    if (attr == nullptr || *attr == nullptr) {
        return POSIX_EINVAL;
    }
    if (contentionscope != PthreadAttrFlags::ScopeProcess ||
        contentionscope != PthreadAttrFlags::ScopeSystem) {
        return POSIX_EINVAL;
    }
    if (contentionscope == PthreadAttrFlags::ScopeSystem) {
        (*attr)->flags |= contentionscope;
    } else {
        (*attr)->flags &= ~PthreadAttrFlags::ScopeSystem;
    }
    return 0;
}

int PS4_SYSV_ABI posix_pthread_attr_setstack(PthreadAttrT* attr, void* stackaddr,
                                             size_t stacksize) {
    if (attr == nullptr || *attr == nullptr || stackaddr == nullptr ||
        stacksize < PthreadStackMin) {
        return POSIX_EINVAL;
    }
    (*attr)->stackaddr_attr = stackaddr;
    (*attr)->stacksize_attr = stacksize;
    return 0;
}

int PS4_SYSV_ABI posix_pthread_attr_setstackaddr(PthreadAttrT* attr, void* stackaddr) {
    if (attr == nullptr || *attr == nullptr || stackaddr == nullptr) {
        return POSIX_EINVAL;
    }
    (*attr)->stackaddr_attr = stackaddr;
    return 0;
}

int PS4_SYSV_ABI posix_pthread_attr_setstacksize(PthreadAttrT* attr, size_t stacksize) {
    if (attr == nullptr || *attr == nullptr || stacksize < PthreadStackMin) {
        return POSIX_EINVAL;
    }
    (*attr)->stacksize_attr = stacksize;
    return 0;
}

int PS4_SYSV_ABI posix_pthread_attr_setdetachstate(PthreadAttrT* attr, int detachstate) {
    if (attr == nullptr || *attr == nullptr || (detachstate != 1 && detachstate != 0)) {
        return POSIX_EINVAL;
    }
    if (detachstate) {
        (*attr)->flags |= PthreadAttrFlags::Detached;
    } else {
        (*attr)->flags &= ~PthreadAttrFlags::Detached;
    }
    return 0;
}

int PS4_SYSV_ABI posix_pthread_attr_setschedparam(PthreadAttrT* attr, SchedParam* param) {
    if (attr == nullptr || *attr == nullptr) {
        return POSIX_EINVAL;
    }
    if (param == nullptr) {
        return POSIX_ENOTSUP;
    }

    const auto policy = (*attr)->sched_policy;
    if (policy == SchedPolicy::Fifo || policy == SchedPolicy::RoundRobin) {
        if (param->sched_priority < ThrPriorities[u32(policy) - 1].pri_min ||
            param->sched_priority > ThrPriorities[u32(policy) - 1].pri_max) {
            return POSIX_ENOTSUP;
        }
    }
    (*attr)->prio = param->sched_priority;
    return 0;
}

int PS4_SYSV_ABI posix_pthread_attr_setinheritsched(PthreadAttrT* attr, int sched_inherit) {
    if (attr == nullptr || *attr == nullptr) {
        return POSIX_EINVAL;
    }
    if (sched_inherit != 4 && sched_inherit != 0) {
        return POSIX_ENOTSUP;
    }

    (*attr)->sched_inherit = sched_inherit;
    return 0;
}

int PS4_SYSV_ABI posix_pthread_attr_setguardsize(PthreadAttrT* attr, size_t guardsize) {
    if (attr == nullptr || *attr == nullptr) {
        return POSIX_EINVAL;
    }
    (*attr)->guardsize_attr = guardsize;
    return 0;
}

int PS4_SYSV_ABI posix_pthread_attr_get_np(PthreadT pthread, PthreadAttrT* dstattr) {
    PthreadAttr* dst;
    if (pthread == nullptr || dstattr == nullptr || (dst = *dstattr) == nullptr) {
        return POSIX_EINVAL;
    }
    auto* thread_state = ThrState::Instance();
    const int ret = thread_state->FindThread(pthread, /*include dead*/ false);
    if (ret != 0) {
        return ret;
    }
    PthreadAttr attr = pthread->attr;
    if (True(pthread->flags & ThreadFlags::Detached)) {
        attr.flags |= PthreadAttrFlags::Detached;
    }
    pthread->lock->unlock();
    memcpy(dst, &attr, sizeof(PthreadAttr));
    return ret;
}

int PS4_SYSV_ABI posix_pthread_attr_getaffinity_np(const PthreadAttrT* pattr, size_t cpusetsize,
                                                   Cpuset* cpusetp) {
    if (pattr == nullptr) {
        return POSIX_EINVAL;
    }
    PthreadAttrT attr = *pattr;
    if (attr == nullptr) {
        return POSIX_EINVAL;
    }
    if (attr->cpuset != nullptr)
        memcpy(cpusetp, attr->cpuset, std::min(cpusetsize, attr->cpusetsize));
    else
        memset(cpusetp, -1, cpusetsize);
    return 0;
}

int PS4_SYSV_ABI posix_pthread_attr_setaffinity_np(PthreadAttrT* pattr, size_t cpusetsize,
                                                   const Cpuset* cpusetp) {
    if (pattr == nullptr) {
        return POSIX_EINVAL;
    }
    PthreadAttrT attr = *pattr;
    if (attr == nullptr) {
        return POSIX_EINVAL;
    }
    if (cpusetsize == 0 || cpusetp == nullptr) {
        if (attr->cpuset != nullptr) {
            free(attr->cpuset);
            attr->cpuset = nullptr;
            attr->cpusetsize = 0;
        }
        return 0;
    }
    if (attr->cpuset == nullptr) {
        attr->cpuset = static_cast<Cpuset*>(calloc(1, sizeof(Cpuset)));
        attr->cpusetsize = sizeof(Cpuset);
    }
    memcpy(attr->cpuset, cpusetp, std::min(cpusetsize, sizeof(Cpuset)));
    return 0;
}

int PS4_SYSV_ABI scePthreadAttrGetaffinity(PthreadAttrT* attr, u64* mask) {
    Cpuset cpuset;
    const int ret = posix_pthread_attr_getaffinity_np(attr, sizeof(Cpuset), &cpuset);
    if (ret == 0) {
        *mask = cpuset.bits;
    }
    return ret;
}

int PS4_SYSV_ABI scePthreadAttrSetaffinity(PthreadAttrT* attr, const u64 mask) {
    const Cpuset cpuset = {.bits = mask};
    return posix_pthread_attr_setaffinity_np(attr, sizeof(Cpuset), &cpuset);
}

void RegisterThreadAttr(HleModuleDefinition& module) {
    auto& libScePosix = module.AddLibrary("libScePosix", 1, "libkernel");
    auto& libkernel = module.AddLibrary("libkernel", 1, "libkernel");
    // Posix
    LIB_FUNCTION(libScePosix, "wtkt-teR1so", posix_pthread_attr_init);
    LIB_FUNCTION(libScePosix, "wtkt-teR1so", posix_pthread_attr_init);
    LIB_FUNCTION(libScePosix, "Ucsu-OK+els", posix_pthread_attr_get_np);
    LIB_FUNCTION(libScePosix, "-wzZ7dvA7UU", posix_pthread_attr_getaffinity_np);
    LIB_FUNCTION(libScePosix, "VUT1ZSrHT0I", posix_pthread_attr_getdetachstate);
    LIB_FUNCTION(libScePosix, "JNkVVsVDmOk", posix_pthread_attr_getguardsize);
    LIB_FUNCTION(libScePosix, "oLjPqUKhzes", posix_pthread_attr_getinheritsched);
    LIB_FUNCTION(libScePosix, "qlk9pSLsUmM", posix_pthread_attr_getschedparam);
    LIB_FUNCTION(libScePosix, "RtLRV-pBTTY", posix_pthread_attr_getschedpolicy);
    LIB_FUNCTION(libScePosix, "e2G+cdEkOmU", posix_pthread_attr_getscope);
    LIB_FUNCTION(libScePosix, "vQm4fDEsWi8", posix_pthread_attr_getstack);
    LIB_FUNCTION(libScePosix, "DxmIMUQ-wXY", posix_pthread_attr_getstackaddr);
    LIB_FUNCTION(libScePosix, "0qOtCR-ZHck", posix_pthread_attr_getstacksize);
    LIB_FUNCTION(libScePosix, "o8pd4juNbgc", posix_pthread_attr_setaffinity_np);
    LIB_FUNCTION(libScePosix, "Q2y5IqSDZGs", posix_pthread_attr_setcreatesuspend_np);
    LIB_FUNCTION(libScePosix, "E+tyo3lp5Lw", posix_pthread_attr_setdetachstate);
    LIB_FUNCTION(libScePosix, "JKyG3SWyA10", posix_pthread_attr_setguardsize);
    LIB_FUNCTION(libScePosix, "7ZlAakEf0Qg", posix_pthread_attr_setinheritsched);
    LIB_FUNCTION(libScePosix, "euKRgm0Vn2M", posix_pthread_attr_setschedparam);
    LIB_FUNCTION(libScePosix, "JarMIy8kKEY", posix_pthread_attr_setschedpolicy);
    LIB_FUNCTION(libScePosix, "xesmlSI-KCI", posix_pthread_attr_setscope);
    LIB_FUNCTION(libScePosix, "-SrbXpGR1f0", posix_pthread_attr_setstack);
    LIB_FUNCTION(libScePosix, "suCrEbr0xIQ", posix_pthread_attr_setstackaddr);
    LIB_FUNCTION(libScePosix, "2Q0z6rnBrTE", posix_pthread_attr_setstacksize);
    LIB_FUNCTION(libScePosix, "zHchY8ft5pk", posix_pthread_attr_destroy);

    // Posix-Kernel
    LIB_FUNCTION(libkernel, "wtkt-teR1so", posix_pthread_attr_init);
    LIB_FUNCTION(libkernel, "Ucsu-OK+els", posix_pthread_attr_get_np);
    LIB_FUNCTION(libkernel, "-wzZ7dvA7UU", posix_pthread_attr_getaffinity_np);
    LIB_FUNCTION(libkernel, "VUT1ZSrHT0I", posix_pthread_attr_getdetachstate);
    LIB_FUNCTION(libkernel, "JNkVVsVDmOk", posix_pthread_attr_getguardsize);
    LIB_FUNCTION(libkernel, "oLjPqUKhzes", posix_pthread_attr_getinheritsched);
    LIB_FUNCTION(libkernel, "qlk9pSLsUmM", posix_pthread_attr_getschedparam);
    LIB_FUNCTION(libkernel, "RtLRV-pBTTY", posix_pthread_attr_getschedpolicy);
    LIB_FUNCTION(libkernel, "e2G+cdEkOmU", posix_pthread_attr_getscope);
    LIB_FUNCTION(libkernel, "vQm4fDEsWi8", posix_pthread_attr_getstack);
    LIB_FUNCTION(libkernel, "DxmIMUQ-wXY", posix_pthread_attr_getstackaddr);
    LIB_FUNCTION(libkernel, "0qOtCR-ZHck", posix_pthread_attr_getstacksize);
    LIB_FUNCTION(libkernel, "o8pd4juNbgc", posix_pthread_attr_setaffinity_np);
    LIB_FUNCTION(libkernel, "Q2y5IqSDZGs", posix_pthread_attr_setcreatesuspend_np);
    LIB_FUNCTION(libkernel, "E+tyo3lp5Lw", posix_pthread_attr_setdetachstate);
    LIB_FUNCTION(libkernel, "JKyG3SWyA10", posix_pthread_attr_setguardsize);
    LIB_FUNCTION(libkernel, "7ZlAakEf0Qg", posix_pthread_attr_setinheritsched);
    LIB_FUNCTION(libkernel, "euKRgm0Vn2M", posix_pthread_attr_setschedparam);
    LIB_FUNCTION(libkernel, "JarMIy8kKEY", posix_pthread_attr_setschedpolicy);
    LIB_FUNCTION(libkernel, "xesmlSI-KCI", posix_pthread_attr_setscope);
    LIB_FUNCTION(libkernel, "-SrbXpGR1f0", posix_pthread_attr_setstack);
    LIB_FUNCTION(libkernel, "suCrEbr0xIQ", posix_pthread_attr_setstackaddr);
    LIB_FUNCTION(libkernel, "2Q0z6rnBrTE", posix_pthread_attr_setstacksize);
    LIB_FUNCTION(libkernel, "zHchY8ft5pk", posix_pthread_attr_destroy);

    // Orbis
    ORBIS_FUNCTION(libkernel, "nsYoNRywwNg", posix_pthread_attr_init);
    ORBIS_FUNCTION(libkernel, "x1X76arYMxU", posix_pthread_attr_get_np);
    ORBIS_FUNCTION(libkernel, "8+s5BzZjxSg", scePthreadAttrGetaffinity);
    ORBIS_FUNCTION(libkernel, "JaRMy+QcpeU", posix_pthread_attr_getdetachstate);
    ORBIS_FUNCTION(libkernel, "txHtngJ+eyc", posix_pthread_attr_getguardsize);
    ORBIS_FUNCTION(libkernel, "lpMP8HhkBbg", posix_pthread_attr_getinheritsched);
    ORBIS_FUNCTION(libkernel, "FXPWHNk8Of0", posix_pthread_attr_getschedparam);
    ORBIS_FUNCTION(libkernel, "NMyIQ9WgWbU", posix_pthread_attr_getschedpolicy);
    ORBIS_FUNCTION(libkernel, "+7B2AEKKns8", posix_pthread_attr_getscope);
    ORBIS_FUNCTION(libkernel, "-quPa4SEJUw", posix_pthread_attr_getstack);
    ORBIS_FUNCTION(libkernel, "Ru36fiTtJzA", posix_pthread_attr_getstackaddr);
    ORBIS_FUNCTION(libkernel, "-fA+7ZlGDQs", posix_pthread_attr_getstacksize);
    ORBIS_FUNCTION(libkernel, "3qxgM4ezETA", scePthreadAttrSetaffinity);
    ORBIS_FUNCTION(libkernel, "GZSR0Ooae9Q", posix_pthread_attr_setcreatesuspend_np);
    ORBIS_FUNCTION(libkernel, "-Wreprtu0Qs", posix_pthread_attr_setdetachstate);
    ORBIS_FUNCTION(libkernel, "El+cQ20DynU", posix_pthread_attr_setguardsize);
    ORBIS_FUNCTION(libkernel, "eXbUSpEaTsA", posix_pthread_attr_setinheritsched);
    ORBIS_FUNCTION(libkernel, "DzES9hQF4f4", posix_pthread_attr_setschedparam);
    ORBIS_FUNCTION(libkernel, "4+h9EzwKF4I", posix_pthread_attr_setschedpolicy);
    ORBIS_FUNCTION(libkernel, "YdZfEZfRnPk", posix_pthread_attr_setscope);
    ORBIS_FUNCTION(libkernel, "Bvn74vj6oLo", posix_pthread_attr_setstack);
    ORBIS_FUNCTION(libkernel, "F+yfmduIBB8", posix_pthread_attr_setstackaddr);
    ORBIS_FUNCTION(libkernel, "UTXzJbWhhTE", posix_pthread_attr_setstacksize);
    ORBIS_FUNCTION(libkernel, "62KCwEMmzcM", posix_pthread_attr_destroy);
}

} // namespace Libraries::Kernel
