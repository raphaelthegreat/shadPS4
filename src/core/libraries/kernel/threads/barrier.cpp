// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include <new>

#include "core/libraries/kernel/kernel.h"
#include "core/libraries/kernel/posix_error.h"
#include "core/libraries/kernel/threads/pthread.h"
#include "core/libraries/libs.h"

namespace Libraries::Kernel {

static s32 BarrierInit(PthreadBarrierT* barrier, u32 count) {
    if (barrier == nullptr || count == 0) {
        return POSIX_EINVAL;
    }
    auto* value = new (std::nothrow) PthreadBarrier{};
    if (value == nullptr) {
        return POSIX_ENOMEM;
    }
    try {
        value->state = std::make_shared<PthreadBarrier::State>();
    } catch (const std::bad_alloc&) {
        delete value;
        return POSIX_ENOMEM;
    }
    value->state->count = count;
    *barrier = value;
    return 0;
}

s32 PS4_SYSV_ABI posix_pthread_barrier_init(PthreadBarrierT* barrier, const PthreadBarrierAttrT*,
                                            u32 count) {
    return BarrierInit(barrier, count);
}

s32 PS4_SYSV_ABI scePthreadBarrierInit(PthreadBarrierT* barrier, const PthreadBarrierAttrT*,
                                       u32 count, const char*) {
    return BarrierInit(barrier, count);
}

s32 PS4_SYSV_ABI posix_pthread_barrier_wait(PthreadBarrierT* barrier) {
    if (barrier == nullptr || *barrier == nullptr) {
        return POSIX_EINVAL;
    }
    const auto value = (*barrier)->state;
    std::unique_lock lock{value->mutex};
    if (++value->arrived == value->count) {
        value->arrived = 0;
        ++value->generation;
        value->cv.notify_all();
        return PthreadBarrierSerialThread;
    }
    const u64 generation = value->generation;
    value->cv.wait(lock, [&] { return value->generation != generation; });
    return 0;
}

s32 PS4_SYSV_ABI scePthreadBarrierWait(PthreadBarrierT* barrier) {
    const s32 ret = posix_pthread_barrier_wait(barrier);
    return ret > 0 ? ErrnoToSceKernelError(ret) : ret;
}

s32 PS4_SYSV_ABI posix_pthread_barrier_destroy(PthreadBarrierT* barrier) {
    if (barrier == nullptr || *barrier == nullptr) {
        return POSIX_EINVAL;
    }
    auto* handle = *barrier;
    const auto value = handle->state;
    std::unique_lock lock{value->mutex};
    if (value->arrived != 0) {
        return POSIX_EBUSY;
    }
    *barrier = nullptr;
    delete handle;
    return 0;
}

s32 PS4_SYSV_ABI posix_pthread_barrierattr_init(PthreadBarrierAttrT* attr) {
    if (attr == nullptr) {
        return POSIX_EINVAL;
    }
    auto* value = new (std::nothrow) PthreadBarrierAttr{};
    if (value == nullptr) {
        return POSIX_ENOMEM;
    }
    *attr = value;
    return 0;
}

s32 PS4_SYSV_ABI posix_pthread_barrierattr_destroy(PthreadBarrierAttrT* attr) {
    if (attr == nullptr || *attr == nullptr) {
        return POSIX_EINVAL;
    }
    delete *attr;
    return 0;
}

s32 PS4_SYSV_ABI posix_pthread_barrierattr_getpshared(const PthreadBarrierAttrT* attr,
                                                      s32* pshared) {
    if (attr == nullptr || *attr == nullptr) {
        return POSIX_EINVAL;
    }
    *pshared = (*attr)->pshared;
    return 0;
}

s32 PS4_SYSV_ABI posix_pthread_barrierattr_setpshared(PthreadBarrierAttrT* attr, s32 pshared) {
    if (attr == nullptr || *attr == nullptr || pshared != 0) {
        return POSIX_EINVAL;
    }
    (*attr)->pshared = pshared;
    return 0;
}

void RegisterBarrier(HleModuleDefinition& module) {
    module.AddExports("libkernel", 1, "libkernel",
                      Hle::Export::Func<&posix_pthread_barrier_init, "ZsXLFtd2jqQ">,
                      Hle::Export::Func<&posix_pthread_barrier_wait, "CawZgCYqXWk">,
                      Hle::Export::Func<&posix_pthread_barrier_destroy, "+Pqub9HZCPo">,
                      Hle::Export::Func<&posix_pthread_barrierattr_init, "4nqCnLJSvck">,
                      Hle::Export::Func<&posix_pthread_barrierattr_destroy, "AsCQCYTbe80">,
                      Hle::Export::Func<&posix_pthread_barrierattr_getpshared, "a5JZMyjFV68">,
                      Hle::Export::Func<&posix_pthread_barrierattr_setpshared, "jqrGJJxFhmU">,
                      Hle::Export::Orbis<&scePthreadBarrierInit, "5dgOEPsEGqw">,
                      Hle::Export::Func<&scePthreadBarrierWait, "t9vVyTglqHQ">,
                      Hle::Export::Orbis<&posix_pthread_barrier_destroy, "HudB2Jv2MPY">,
                      Hle::Export::Orbis<&posix_pthread_barrierattr_init, "SDkV9xhINKI">,
                      Hle::Export::Orbis<&posix_pthread_barrierattr_destroy, "oT-j4DqJHY8">,
                      Hle::Export::Orbis<&posix_pthread_barrierattr_getpshared, "SkutDtgqJ9g">,
                      Hle::Export::Orbis<&posix_pthread_barrierattr_setpshared, "NpfpcLf5PYM">);

    module.AddExports("libScePosix", 1, "libkernel",
                      Hle::Export::Func<&posix_pthread_barrier_init, "ZsXLFtd2jqQ">,
                      Hle::Export::Func<&posix_pthread_barrier_wait, "CawZgCYqXWk">,
                      Hle::Export::Func<&posix_pthread_barrier_destroy, "+Pqub9HZCPo">,
                      Hle::Export::Func<&posix_pthread_barrierattr_init, "4nqCnLJSvck">,
                      Hle::Export::Func<&posix_pthread_barrierattr_destroy, "AsCQCYTbe80">,
                      Hle::Export::Func<&posix_pthread_barrierattr_getpshared, "a5JZMyjFV68">,
                      Hle::Export::Func<&posix_pthread_barrierattr_setpshared, "jqrGJJxFhmU">);
}

} // namespace Libraries::Kernel
