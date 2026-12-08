// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <memory>
#include "core/file_sys/devices/base_device.h"

namespace Core::Devices {

class DipswDevice final : public BaseDevice {
    u32 handle;

public:
    static std::shared_ptr<BaseDevice> Create(u32 handle, const char*, s32, u16);
    explicit DipswDevice(u32 handle) : handle(handle) {}

    enum DipswIoctls : u32 {
        IsDevelopmentMode = 0x40048806,
        IsAssistMode = 0x40048807,
        IsDisableRazor = 0x40088808,
        DoNotCheckModuleParam = 0x40088809,
    };

    ~DipswDevice() override = default;

    KernelError ioctl(u32 cmd, void* args) override;

    s64 read(void*, u64) override {
        return ORBIS_KERNEL_ERROR_ENODEV;
    }

    s64 write(const void*, u64) override {
        return ORBIS_KERNEL_ERROR_ENODEV;
    }

    s64 readv(const Libraries::Kernel::OrbisKernelIovec*, s32) override {
        return ORBIS_KERNEL_ERROR_ENODEV;
    }

    s64 writev(const Libraries::Kernel::OrbisKernelIovec*, s32) override {
        return ORBIS_KERNEL_ERROR_ENODEV;
    }

    s64 preadv(const Libraries::Kernel::OrbisKernelIovec*, s32, s64) override {
        return ORBIS_KERNEL_ERROR_ENODEV;
    }

    s64 pwritev(const Libraries::Kernel::OrbisKernelIovec*, s32, s64) override {
        return ORBIS_KERNEL_ERROR_ENODEV;
    }

    s64 pwrite(const void*, u64, s64) override {
        return ORBIS_KERNEL_ERROR_ENODEV;
    }
};

} // namespace Core::Devices
