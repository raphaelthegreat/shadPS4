// SPDX-FileCopyrightText: Copyright 2025-2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <cstring>
#include <memory>
#include "core/file_sys/devices/base_device.h"
#include "core/libraries/kernel/file_system.h"

namespace Core::Devices {

class NopDevice final : public BaseDevice {
    u32 handle;

public:
    static std::shared_ptr<BaseDevice> Create(u32 handle, const char*, s32, u16) {
        return std::make_shared<NopDevice>(handle);
    }

    explicit NopDevice(u32 handle) : handle(handle) {}

    ~NopDevice() override = default;

    KernelError ioctl(u32 cmd, void* args) override {
        return KernelError::Ok;
    }

    KernelError write(const void* buf, u64 nbytes, u64* out_bytes) override {
        *out_bytes = nbytes;
        return KernelError::Ok;
    }

    KernelError readv(const Libraries::Kernel::OrbisKernelIovec* iov, s32 iovcnt,
                      u64* out_bytes) override {
        *out_bytes = 0;
        return KernelError::Ok;
    }

    KernelError writev(const Libraries::Kernel::OrbisKernelIovec* iov, s32 iovcnt,
                       u64* out_bytes) override {
        if (!iov || iovcnt <= 0) {
            *out_bytes = 0;
            return KernelError::Ok;
        }
        u64 total = 0;
        for (s32 i = 0; i < iovcnt; ++i) {
            total += iov[i].iov_len;
        }
        *out_bytes = total;
        return KernelError::Ok;
    }

    KernelError preadv(const Libraries::Kernel::OrbisKernelIovec* iov, s32 iovcnt, s64 offset,
                       u64* out_bytes) override {
        *out_bytes = 0;
        return KernelError::Ok;
    }

    KernelError pwritev(const Libraries::Kernel::OrbisKernelIovec* iov, s32 iovcnt, s64 offset,
                        u64* out_bytes) override {
        return writev(iov, iovcnt, out_bytes);
    }

    KernelError lseek(s64 offset, s32 whence, s64* out_offset) override {
        *out_offset = 0;
        return KernelError::Ok;
    }

    KernelError read(void* buf, u64 nbytes, u64* out_bytes) override {
        *out_bytes = 0;
        return KernelError::Ok;
    }

    KernelError fstat(Libraries::Kernel::OrbisKernelStat* sb) override {
        if (sb) {
            std::memset(sb, 0, sizeof(Libraries::Kernel::OrbisKernelStat));
            sb->st_mode = 0000666u | 0020000u; // S_IFCHR
            sb->st_nlink = 1;
        }
        return KernelError::Ok;
    }

    KernelError fsync() override {
        return KernelError::Ok;
    }

    KernelError ftruncate(s64 length) override {
        return KernelError::Inval;
    }

    KernelError getdents(void* buf, u32 nbytes, s64* basep, u64* out_bytes) override {
        return KernelError::NotDir;
    }

    KernelError pwrite(const void* buf, u64 nbytes, s64 offset, u64* out_bytes) override {
        *out_bytes = nbytes;
        return KernelError::Ok;
    }
};

} // namespace Core::Devices
