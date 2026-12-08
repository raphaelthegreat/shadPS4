// SPDX-FileCopyrightText: Copyright 2025 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include <cstdlib>
#include <cstring>
#include <ctime>
#include "common/logging/log.h"
#include "core/file_sys/devices/random_device.h"

namespace Core::Devices {

std::shared_ptr<BaseDevice> RandomDevice::Create(u32 handle, const char*, s32, u16) {
    std::srand(std::time(nullptr));
    return std::static_pointer_cast<BaseDevice>(std::make_shared<RandomDevice>(handle));
}

KernelError RandomDevice::ioctl(u32 cmd, void* args) {
    LOG_ERROR(Kernel_Fs, "(STUBBED) called, cmd = {:#x}", cmd);
    return KernelError::Ok;
}

KernelError RandomDevice::write(const void* buf, u64 nbytes, u64* out_bytes) {
    LOG_ERROR(Kernel_Fs, "(STUBBED) called");
    *out_bytes = 0;
    return KernelError::Ok;
}

KernelError RandomDevice::writev(const Libraries::Kernel::OrbisKernelIovec* iov, s32 iovcnt,
                                 u64* out_bytes) {
    LOG_ERROR(Kernel_Fs, "(STUBBED) called");
    *out_bytes = 0;
    return KernelError::Ok;
}

KernelError RandomDevice::readv(const Libraries::Kernel::OrbisKernelIovec* iov, s32 iovcnt,
                                u64* out_bytes) {
    LOG_ERROR(Kernel_Fs, "(STUBBED) called");
    *out_bytes = 0;
    return KernelError::Ok;
}

KernelError RandomDevice::preadv(const Libraries::Kernel::OrbisKernelIovec* iov, s32 iovcnt,
                                 s64 offset, u64* out_bytes) {
    LOG_ERROR(Kernel_Fs, "(STUBBED) called");
    *out_bytes = 0;
    return KernelError::Ok;
}

KernelError RandomDevice::lseek(s64 offset, s32 whence, s64* out_offset) {
    LOG_ERROR(Kernel_Fs, "(STUBBED) called");
    *out_offset = 0;
    return KernelError::Ok;
}

KernelError RandomDevice::read(void* buf, u64 nbytes, u64* out_bytes) {
    auto rbuf = static_cast<s8*>(buf);
    for (u64 i = 0; i < nbytes; i++) {
        rbuf[i] = std::rand() & 0xFF;
    }
    *out_bytes = nbytes;
    return KernelError::Ok;
}

KernelError RandomDevice::fstat(Libraries::Kernel::OrbisKernelStat* sb) {
    LOG_ERROR(Kernel_Fs, "(STUBBED) called");
    std::memset(sb, 0, sizeof(Libraries::Kernel::OrbisKernelStat));
    sb->st_mode = 0000777u | 0020000u;
    return KernelError::Ok;
}

KernelError RandomDevice::fsync() {
    LOG_ERROR(Kernel_Fs, "(STUBBED) called");
    return KernelError::Ok;
}

KernelError RandomDevice::ftruncate(s64 length) {
    LOG_ERROR(Kernel_Fs, "(STUBBED) called");
    return KernelError::Ok;
}

KernelError RandomDevice::getdents(void* buf, u32 nbytes, s64* basep, u64* out_bytes) {
    LOG_ERROR(Kernel_Fs, "(STUBBED) called");
    *out_bytes = 0;
    return KernelError::Ok;
}

KernelError RandomDevice::pwrite(const void* buf, u64 nbytes, s64 offset, u64* out_bytes) {
    LOG_ERROR(Kernel_Fs, "(STUBBED) called");
    *out_bytes = 0;
    return KernelError::Ok;
}

} // namespace Core::Devices