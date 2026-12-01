// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include "common/logging/log.h"
#include "core/file_sys/devices/dipsw_device.h"
#include "core/libraries/kernel/orbis_error.h"

namespace Core::Devices {

std::shared_ptr<BaseDevice> DipswDevice::Create(u32 handle, const char*, s32, u16) {
    return std::make_shared<DipswDevice>(handle);
}

// Matches kernel.c dipsw_ioctl (0xffffffff82853ba0) for non-system retail processes
// (sceSblACMgrIsSystemUcred == 0, sceSblAIMgrIsTestKit == 0, sceSblAIMgrIsDevKit == 0).
s32 DipswDevice::ioctl(u32 cmd, void* args) {
    LOG_DEBUG(Kernel_Fs, "dipsw_ioctl: cmd = {:#x}", cmd);
    auto* data = reinterpret_cast<u32*>(args);

    switch (cmd) {
    case IsDevelopmentMode:
    case IsAssistMode:
        *data = 0;
        return ORBIS_OK;
    case IsDisableRazor:
    case DoNotCheckModuleParam:
        data[1] = 0;
        return ORBIS_OK;
    default:
        return ORBIS_KERNEL_ERROR_EINVAL;
    }
}

} // namespace Core::Devices
