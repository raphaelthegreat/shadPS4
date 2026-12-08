// SPDX-FileCopyrightText: Copyright 2025 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once
#include <memory>
#include "core/file_sys/devices/base_device.h"

namespace Core::Devices {

class RngDevice final : public BaseDevice {
    u32 handle;

public:
    static std::shared_ptr<BaseDevice> Create(u32 handle, const char*, s32, u16);
    explicit RngDevice(u32 handle) : handle(handle) {}

    ~RngDevice() override = default;

    KernelError ioctl(u32 cmd, void* args) override;
    KernelError write(const void* buf, u64 nbytes, u64* out_bytes) override;
    KernelError readv(const Libraries::Kernel::OrbisKernelIovec* iov, s32 iovcnt,
                      u64* out_bytes) override;
    KernelError writev(const Libraries::Kernel::OrbisKernelIovec* iov, s32 iovcnt,
                       u64* out_bytes) override;
    KernelError preadv(const Libraries::Kernel::OrbisKernelIovec* iov, s32 iovcnt, s64 offset,
                       u64* out_bytes) override;
    KernelError lseek(s64 offset, s32 whence, s64* out_offset) override;
    KernelError read(void* buf, u64 nbytes, u64* out_bytes) override;
    KernelError fstat(Libraries::Kernel::OrbisKernelStat* sb) override;
    KernelError fsync() override;
    KernelError ftruncate(s64 length) override;
    KernelError getdents(void* buf, u32 nbytes, s64* basep, u64* out_bytes) override;
    KernelError pwrite(const void* buf, u64 nbytes, s64 offset, u64* out_bytes) override;

private:
    struct GetRandomArgs {
        s32 result;
        s8 buf[64];
    };
};

} // namespace Core::Devices