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
    // Posix
    module.AddExports("libScePosix", 1, "libkernel",
                      Hle::Export::Func<&posix_pthread_attr_init, "wtkt-teR1so">,
                      Hle::Export::Func<&posix_pthread_attr_init, "wtkt-teR1so">,
                      Hle::Export::Func<&posix_pthread_attr_get_np, "Ucsu-OK+els">,
                      Hle::Export::Func<&posix_pthread_attr_getaffinity_np, "-wzZ7dvA7UU">,
                      Hle::Export::Func<&posix_pthread_attr_getdetachstate, "VUT1ZSrHT0I">,
                      Hle::Export::Func<&posix_pthread_attr_getguardsize, "JNkVVsVDmOk">,
                      Hle::Export::Func<&posix_pthread_attr_getinheritsched, "oLjPqUKhzes">,
                      Hle::Export::Func<&posix_pthread_attr_getschedparam, "qlk9pSLsUmM">,
                      Hle::Export::Func<&posix_pthread_attr_getschedpolicy, "RtLRV-pBTTY">,
                      Hle::Export::Func<&posix_pthread_attr_getscope, "e2G+cdEkOmU">,
                      Hle::Export::Func<&posix_pthread_attr_getstack, "vQm4fDEsWi8">,
                      Hle::Export::Func<&posix_pthread_attr_getstackaddr, "DxmIMUQ-wXY">,
                      Hle::Export::Func<&posix_pthread_attr_getstacksize, "0qOtCR-ZHck">,
                      Hle::Export::Func<&posix_pthread_attr_setaffinity_np, "o8pd4juNbgc">,
                      Hle::Export::Func<&posix_pthread_attr_setcreatesuspend_np, "Q2y5IqSDZGs">,
                      Hle::Export::Func<&posix_pthread_attr_setdetachstate, "E+tyo3lp5Lw">,
                      Hle::Export::Func<&posix_pthread_attr_setguardsize, "JKyG3SWyA10">,
                      Hle::Export::Func<&posix_pthread_attr_setinheritsched, "7ZlAakEf0Qg">,
                      Hle::Export::Func<&posix_pthread_attr_setschedparam, "euKRgm0Vn2M">,
                      Hle::Export::Func<&posix_pthread_attr_setschedpolicy, "JarMIy8kKEY">,
                      Hle::Export::Func<&posix_pthread_attr_setscope, "xesmlSI-KCI">,
                      Hle::Export::Func<&posix_pthread_attr_setstack, "-SrbXpGR1f0">,
                      Hle::Export::Func<&posix_pthread_attr_setstackaddr, "suCrEbr0xIQ">,
                      Hle::Export::Func<&posix_pthread_attr_setstacksize, "2Q0z6rnBrTE">,
                      Hle::Export::Func<&posix_pthread_attr_destroy, "zHchY8ft5pk">);

    // Posix-Kernel
    module.AddExports("libkernel", 1, "libkernel",
                      Hle::Export::Func<&posix_pthread_attr_init, "wtkt-teR1so">,
                      Hle::Export::Func<&posix_pthread_attr_get_np, "Ucsu-OK+els">,
                      Hle::Export::Func<&posix_pthread_attr_getaffinity_np, "-wzZ7dvA7UU">,
                      Hle::Export::Func<&posix_pthread_attr_getdetachstate, "VUT1ZSrHT0I">,
                      Hle::Export::Func<&posix_pthread_attr_getguardsize, "JNkVVsVDmOk">,
                      Hle::Export::Func<&posix_pthread_attr_getinheritsched, "oLjPqUKhzes">,
                      Hle::Export::Func<&posix_pthread_attr_getschedparam, "qlk9pSLsUmM">,
                      Hle::Export::Func<&posix_pthread_attr_getschedpolicy, "RtLRV-pBTTY">,
                      Hle::Export::Func<&posix_pthread_attr_getscope, "e2G+cdEkOmU">,
                      Hle::Export::Func<&posix_pthread_attr_getstack, "vQm4fDEsWi8">,
                      Hle::Export::Func<&posix_pthread_attr_getstackaddr, "DxmIMUQ-wXY">,
                      Hle::Export::Func<&posix_pthread_attr_getstacksize, "0qOtCR-ZHck">,
                      Hle::Export::Func<&posix_pthread_attr_setaffinity_np, "o8pd4juNbgc">,
                      Hle::Export::Func<&posix_pthread_attr_setcreatesuspend_np, "Q2y5IqSDZGs">,
                      Hle::Export::Func<&posix_pthread_attr_setdetachstate, "E+tyo3lp5Lw">,
                      Hle::Export::Func<&posix_pthread_attr_setguardsize, "JKyG3SWyA10">,
                      Hle::Export::Func<&posix_pthread_attr_setinheritsched, "7ZlAakEf0Qg">,
                      Hle::Export::Func<&posix_pthread_attr_setschedparam, "euKRgm0Vn2M">,
                      Hle::Export::Func<&posix_pthread_attr_setschedpolicy, "JarMIy8kKEY">,
                      Hle::Export::Func<&posix_pthread_attr_setscope, "xesmlSI-KCI">,
                      Hle::Export::Func<&posix_pthread_attr_setstack, "-SrbXpGR1f0">,
                      Hle::Export::Func<&posix_pthread_attr_setstackaddr, "suCrEbr0xIQ">,
                      Hle::Export::Func<&posix_pthread_attr_setstacksize, "2Q0z6rnBrTE">,
                      Hle::Export::Func<&posix_pthread_attr_destroy, "zHchY8ft5pk">);

    // Orbis
    module.AddExports("libkernel", 1, "libkernel",
                      Hle::Export::Orbis<&posix_pthread_attr_init, "nsYoNRywwNg">,
                      Hle::Export::Orbis<&posix_pthread_attr_get_np, "x1X76arYMxU">,
                      Hle::Export::Orbis<&scePthreadAttrGetaffinity, "8+s5BzZjxSg">,
                      Hle::Export::Orbis<&posix_pthread_attr_getdetachstate, "JaRMy+QcpeU">,
                      Hle::Export::Orbis<&posix_pthread_attr_getguardsize, "txHtngJ+eyc">,
                      Hle::Export::Orbis<&posix_pthread_attr_getinheritsched, "lpMP8HhkBbg">,
                      Hle::Export::Orbis<&posix_pthread_attr_getschedparam, "FXPWHNk8Of0">,
                      Hle::Export::Orbis<&posix_pthread_attr_getschedpolicy, "NMyIQ9WgWbU">,
                      Hle::Export::Orbis<&posix_pthread_attr_getscope, "+7B2AEKKns8">,
                      Hle::Export::Orbis<&posix_pthread_attr_getstack, "-quPa4SEJUw">,
                      Hle::Export::Orbis<&posix_pthread_attr_getstackaddr, "Ru36fiTtJzA">,
                      Hle::Export::Orbis<&posix_pthread_attr_getstacksize, "-fA+7ZlGDQs">,
                      Hle::Export::Orbis<&scePthreadAttrSetaffinity, "3qxgM4ezETA">,
                      Hle::Export::Orbis<&posix_pthread_attr_setcreatesuspend_np, "GZSR0Ooae9Q">,
                      Hle::Export::Orbis<&posix_pthread_attr_setdetachstate, "-Wreprtu0Qs">,
                      Hle::Export::Orbis<&posix_pthread_attr_setguardsize, "El+cQ20DynU">,
                      Hle::Export::Orbis<&posix_pthread_attr_setinheritsched, "eXbUSpEaTsA">,
                      Hle::Export::Orbis<&posix_pthread_attr_setschedparam, "DzES9hQF4f4">,
                      Hle::Export::Orbis<&posix_pthread_attr_setschedpolicy, "4+h9EzwKF4I">,
                      Hle::Export::Orbis<&posix_pthread_attr_setscope, "YdZfEZfRnPk">,
                      Hle::Export::Orbis<&posix_pthread_attr_setstack, "Bvn74vj6oLo">,
                      Hle::Export::Orbis<&posix_pthread_attr_setstackaddr, "F+yfmduIBB8">,
                      Hle::Export::Orbis<&posix_pthread_attr_setstacksize, "UTXzJbWhhTE">,
                      Hle::Export::Orbis<&posix_pthread_attr_destroy, "62KCwEMmzcM">);
}

} // namespace Libraries::Kernel
