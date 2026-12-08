// SPDX-FileCopyrightText: Copyright 2025 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include <cstdlib>
#include <ctime>
#include "common/logging/log.h"
#include "common/va_ctx.h"
#include "core/file_sys/devices/rng_device.h"

namespace Core::Devices {

std::shared_ptr<BaseDevice> RngDevice::Create(u32 handle, const char*, s32, u16) {
    std::srand(std::time(nullptr));
    return std::static_pointer_cast<BaseDevice>(std::make_shared<RngDevice>(handle));
}

KernelError RngDevice::ioctl(u32 cmd, void* args) {
    LOG_INFO(Kernel_Pthread, "called, cmd = {:#x}", cmd);
    // Both commands are for generating a random number
    if (cmd == 0x40445301 || cmd == 0x40445302) {
        auto* data = reinterpret_cast<GetRandomArgs*>(args);
        data->result = 0;
        for (u64 i = 0; i < 64; i++) {
            data->buf[i] = std::rand();
        }
    } else {
        return KernelError::NotTy;
    }
    return KernelError::Ok;
}

KernelError RngDevice::write(const void* buf, u64 nbytes, u64* out_bytes) {
    LOG_ERROR(Kernel_Fs, "(STUBBED) called");
    *out_bytes = 0;
    return KernelError::Ok;
}

KernelError RngDevice::writev(const Libraries::Kernel::OrbisKernelIovec* iov, s32 iovcnt,
                              u64* out_bytes) {
    LOG_ERROR(Kernel_Fs, "(STUBBED) called");
    *out_bytes = 0;
    return KernelError::Ok;
}

KernelError RngDevice::readv(const Libraries::Kernel::OrbisKernelIovec* iov, s32 iovcnt,
                             u64* out_bytes) {
    LOG_ERROR(Kernel_Fs, "(STUBBED) called");
    *out_bytes = 0;
    return KernelError::Ok;
}

KernelError RngDevice::preadv(const Libraries::Kernel::OrbisKernelIovec* iov, s32 iovcnt, s64 offset,
                              u64* out_bytes) {
    LOG_ERROR(Kernel_Fs, "(STUBBED) called");
    *out_bytes = 0;
    return KernelError::Ok;
}

KernelError RngDevice::lseek(s64 offset, s32 whence, s64* out_offset) {
    LOG_ERROR(Kernel_Fs, "(STUBBED) called");
    *out_offset = 0;
    return KernelError::Ok;
}

KernelError RngDevice::read(void* buf, u64 nbytes, u64* out_bytes) {
    LOG_ERROR(Kernel_Fs, "(STUBBED) called");
    *out_bytes = 0;
    return KernelError::Ok;
}

KernelError RngDevice::fstat(Libraries::Kernel::OrbisKernelStat* sb) {
    LOG_ERROR(Kernel_Fs, "(STUBBED) called");
    return KernelError::Ok;
}

KernelError RngDevice::fsync() {
    LOG_ERROR(Kernel_Fs, "(STUBBED) called");
    return KernelError::Ok;
}

KernelError RngDevice::ftruncate(s64 length) {
    LOG_ERROR(Kernel_Fs, "(STUBBED) called");
    return KernelError::Ok;
}

KernelError RngDevice::getdents(void* buf, u32 nbytes, s64* basep, u64* out_bytes) {
    LOG_ERROR(Kernel_Fs, "(STUBBED) called");
    *out_bytes = 0;
    return KernelError::Ok;
}

KernelError RngDevice::pwrite(const void* buf, u64 nbytes, s64 offset, u64* out_bytes) {
    LOG_ERROR(Kernel_Fs, "(STUBBED) called");
    *out_bytes = 0;
    return KernelError::Ok;
}

} // namespace Core::Devices