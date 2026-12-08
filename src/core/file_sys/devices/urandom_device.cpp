// SPDX-FileCopyrightText: Copyright 2025 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include <cstdlib>
#include <cstring>
#include <ctime>
#include "common/logging/log.h"
#include "core/file_sys/devices/urandom_device.h"

namespace Core::Devices {

std::shared_ptr<BaseDevice> URandomDevice::Create(u32 handle, const char*, s32, u16) {
    std::srand(std::time(nullptr));
    return std::static_pointer_cast<BaseDevice>(std::make_shared<URandomDevice>(handle));
}

KernelError URandomDevice::ioctl(u32 cmd, void* args) {
    LOG_ERROR(Kernel_Fs, "(STUBBED) called, cmd = {:#x}", cmd);
    return KernelError::Ok;
}

KernelError URandomDevice::write(const void* buf, u64 nbytes, u64* out_bytes) {
    LOG_ERROR(Kernel_Fs, "(STUBBED) called");
    *out_bytes = 0;
    return KernelError::Ok;
}

KernelError URandomDevice::writev(const Libraries::Kernel::OrbisKernelIovec* iov, s32 iovcnt,
                                  u64* out_bytes) {
    LOG_ERROR(Kernel_Fs, "(STUBBED) called");
    *out_bytes = 0;
    return KernelError::Ok;
}

KernelError URandomDevice::readv(const Libraries::Kernel::OrbisKernelIovec* iov, s32 iovcnt,
                                 u64* out_bytes) {
    LOG_ERROR(Kernel_Fs, "(STUBBED) called");
    *out_bytes = 0;
    return KernelError::Ok;
}

KernelError URandomDevice::preadv(const Libraries::Kernel::OrbisKernelIovec* iov, s32 iovcnt,
                                  s64 offset, u64* out_bytes) {
    LOG_ERROR(Kernel_Fs, "(STUBBED) called");
    *out_bytes = 0;
    return KernelError::Ok;
}

KernelError URandomDevice::lseek(s64 offset, s32 whence, s64* out_offset) {
    LOG_ERROR(Kernel_Fs, "(STUBBED) called");
    *out_offset = 0;
    return KernelError::Ok;
}

KernelError URandomDevice::read(void* buf, u64 nbytes, u64* out_bytes) {
    auto rbuf = static_cast<s8*>(buf);
    for (u64 i = 0; i < nbytes; i++) {
        rbuf[i] = std::rand() & 0xFF;
    }
    *out_bytes = nbytes;
    return KernelError::Ok;
}

KernelError URandomDevice::fstat(Libraries::Kernel::OrbisKernelStat* sb) {
    LOG_ERROR(Kernel_Fs, "(STUBBED) called");
    std::memset(sb, 0, sizeof(Libraries::Kernel::OrbisKernelStat));
    sb->st_mode = 0000777u | 0020000u;
    return KernelError::Ok;
}

KernelError URandomDevice::fsync() {
    LOG_ERROR(Kernel_Fs, "(STUBBED) called");
    return KernelError::Ok;
}

KernelError URandomDevice::ftruncate(s64 length) {
    LOG_ERROR(Kernel_Fs, "(STUBBED) called");
    return KernelError::Ok;
}

KernelError URandomDevice::getdents(void* buf, u32 nbytes, s64* basep, u64* out_bytes) {
    LOG_ERROR(Kernel_Fs, "(STUBBED) called");
    *out_bytes = 0;
    return KernelError::Ok;
}

KernelError URandomDevice::pwrite(const void* buf, u64 nbytes, s64 offset, u64* out_bytes) {
    LOG_ERROR(Kernel_Fs, "(STUBBED) called");
    *out_bytes = 0;
    return KernelError::Ok;
}

} // namespace Core::Devices