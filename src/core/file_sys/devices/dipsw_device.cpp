// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include "common/logging/log.h"
#include "core/file_sys/devices/dipsw_device.h"

namespace Core::Devices {

std::shared_ptr<BaseDevice> DipswDevice::Create(u32 handle, const char*, s32, u16) {
    return std::make_shared<DipswDevice>(handle);
}

KernelError DipswDevice::ioctl(u32 cmd, void* args) {
    LOG_DEBUG(Kernel_Fs, "called, cmd = {:#x}", cmd);
    auto* data = reinterpret_cast<u32*>(args);

    switch (cmd) {
    case IsDevelopmentMode:
    case IsAssistMode:
        *data = 0;
        return KernelError::Ok;
    case IsDisableRazor:
    case DoNotCheckModuleParam:
        data[1] = 0;
        return KernelError::Ok;
    default:
        return KernelError::Inval;
    }
}

} // namespace Core::Devices
