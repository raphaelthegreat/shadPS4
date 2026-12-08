// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <memory>
#include "core/file_sys/devices/base_device.h"

namespace Core::Devices {

class BlockpoolDevice final : public BaseDevice {
    u32 handle;

public:
    static std::shared_ptr<BaseDevice> Create(u32 handle, const char*, s32, u16);
    explicit BlockpoolDevice(u32 handle) : handle(handle) {}

    ~BlockpoolDevice() override = default;

    enum BlockpoolDevIoctls : u32 {
        GetBlockStats = 0x4010a802,
        PoolExpand = 0xc020a801,
    };

    struct PoolExpandArgs {
        u64 size;
        u64 start;
        u64 end;
        u32 flags;
    };

    KernelError ioctl(u32 cmd, void* args) override;
    KernelError fstat(Libraries::Kernel::OrbisKernelStat* sb) override;

    KernelError write(const void* buf, u64 nbytes, u64* out_bytes) override {
        return KernelError::NxIo;
    }

    KernelError readv(const Libraries::Kernel::OrbisKernelIovec* iov, s32 iovcnt,
                      u64* out_bytes) override {
        return KernelError::NxIo;
    }

    KernelError writev(const Libraries::Kernel::OrbisKernelIovec* iov, s32 iovcnt,
                       u64* out_bytes) override {
        return KernelError::NxIo;
    }

    KernelError preadv(const Libraries::Kernel::OrbisKernelIovec* iov, s32 iovcnt, s64 offset,
                       u64* out_bytes) override {
        return KernelError::NxIo;
    }

    KernelError pwritev(const Libraries::Kernel::OrbisKernelIovec* iov, s32 iovcnt, s64 offset,
                        u64* out_bytes) override {
        return KernelError::NxIo;
    }

    KernelError pwrite(const void* buf, u64 nbytes, s64 offset, u64* out_bytes) override {
        return KernelError::NxIo;
    }

    KernelError read(void* buf, u64 nbytes, u64* out_bytes) override {
        return KernelError::NxIo;
    }

private:
};

} // namespace Core::Devices
