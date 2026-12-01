// SPDX-FileCopyrightText: Copyright 2024-2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include "common/logging/log.h"
#include "core/libraries/kernel/kernel.h"
#include "core/libraries/kernel/orbis_error.h"
#include "core/libraries/libs.h"
#include "core/memory/dynlib.h"
#include "core/memory/errno.h"
#include "core/memory/thr.h"
#include "core/memory/orbis_evf.h"

namespace Libraries::Kernel {

using OrbisKernelUseconds = u32;
using OrbisKernelEventFlag = s64;

struct OrbisKernelEventFlagOptParam {
    size_t size;
};

int PS4_SYSV_ABI sceKernelCreateEventFlag(OrbisKernelEventFlag* ef, const char* pName, u32 attr,
                                          u64 initPattern,
                                          const OrbisKernelEventFlagOptParam* pOptParam) {
    if (pOptParam != nullptr || ef == nullptr) {
        return ORBIS_KERNEL_ERROR_EINVAL;
    }
    const auto res = Core::SysEvfCreate(Core::CurThread(), pName, attr, initPattern);
    if (res.error != Core::KernelError::Ok) {
        return ErrnoToSceKernelError(Core::ToErrno(res.error));
    }
    *ef = static_cast<OrbisKernelEventFlag>(static_cast<s32>(res.ret0));
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceKernelDeleteEventFlag(OrbisKernelEventFlag ef) {
    const auto err = Core::SysEvfDelete(Core::CurThread(), static_cast<s32>(ef));
    if (err != Core::KernelError::Ok) {
        return ErrnoToSceKernelError(Core::ToErrno(err));
    }
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceKernelOpenEventFlag(OrbisKernelEventFlag* ef, const char* pName) {
    if (ef == nullptr) {
        return ORBIS_KERNEL_ERROR_EINVAL;
    }
    const auto res = Core::SysEvfOpen(Core::CurThread(), pName);
    if (res.error != Core::KernelError::Ok) {
        return ErrnoToSceKernelError(Core::ToErrno(res.error));
    }
    *ef = static_cast<OrbisKernelEventFlag>(static_cast<s32>(res.ret0));
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceKernelCloseEventFlag(OrbisKernelEventFlag ef) {
    const auto err = Core::SysEvfClose(Core::CurThread(), static_cast<s32>(ef));
    if (err != Core::KernelError::Ok) {
        return ErrnoToSceKernelError(Core::ToErrno(err));
    }
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceKernelWaitEventFlag(OrbisKernelEventFlag ef, u64 bitPattern, u32 waitMode,
                                        u64* pResultPat, OrbisKernelUseconds* pTimeout) {
    Core::KernelError err;
    do {
        err = Core::InvokeHleSyscall([&] {
            return Core::SysEvfWait(Core::CurThread(), static_cast<s32>(ef), bitPattern, waitMode,
                                    pResultPat, pTimeout);
        });
    } while (err == Core::KernelError::Intr);
    if (err != Core::KernelError::Ok) {
        return ErrnoToSceKernelError(Core::ToErrno(err));
    }
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceKernelPollEventFlag(OrbisKernelEventFlag ef, u64 bitPattern, u32 waitMode,
                                        u64* pResultPat) {
    const auto err =
        Core::SysEvfTrywait(Core::CurThread(), static_cast<s32>(ef), bitPattern, waitMode, pResultPat);
    if (err != Core::KernelError::Ok) {
        return ErrnoToSceKernelError(Core::ToErrno(err));
    }
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceKernelSetEventFlag(OrbisKernelEventFlag ef, u64 bitPattern) {
    const auto err = Core::SysEvfSet(Core::CurThread(), static_cast<s32>(ef), bitPattern);
    if (err != Core::KernelError::Ok) {
        return ErrnoToSceKernelError(Core::ToErrno(err));
    }
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceKernelClearEventFlag(OrbisKernelEventFlag ef, u64 bitPattern) {
    const auto err = Core::SysEvfClear(Core::CurThread(), static_cast<s32>(ef), bitPattern);
    if (err != Core::KernelError::Ok) {
        return ErrnoToSceKernelError(Core::ToErrno(err));
    }
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceKernelCancelEventFlag(OrbisKernelEventFlag ef, u64 setPattern,
                                          int* pNumWaitThreads) {
    const auto err =
        Core::SysEvfCancel(Core::CurThread(), static_cast<s32>(ef), setPattern, pNumWaitThreads);
    if (err != Core::KernelError::Ok) {
        return ErrnoToSceKernelError(Core::ToErrno(err));
    }
    return ORBIS_OK;
}

void RegisterKernelEventFlag(HleModuleDefinition& module) {
    module.AddExports("libkernel", 1, "libkernel",
                      Hle::Export::Func<&sceKernelCancelEventFlag, "PZku4ZrXJqg">,
                      Hle::Export::Func<&sceKernelClearEventFlag, "7uhBFWRAS60">,
                      Hle::Export::Func<&sceKernelCloseEventFlag, "s9-RaxukuzQ">,
                      Hle::Export::Func<&sceKernelCreateEventFlag, "BpFoboUJoZU">,
                      Hle::Export::Func<&sceKernelDeleteEventFlag, "8mql9OcQnd4">,
                      Hle::Export::Func<&sceKernelOpenEventFlag, "1vDaenmJtyA">,
                      Hle::Export::Func<&sceKernelPollEventFlag, "9lvj5DjHZiA">,
                      Hle::Export::Func<&sceKernelSetEventFlag, "IOnSvHzqu6A">,
                      Hle::Export::Func<&sceKernelWaitEventFlag, "JTvBflhYazQ">);
}

} // namespace Libraries::Kernel
