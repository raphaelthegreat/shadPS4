// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include "common/logging/log.h"
#include "core/file_sys/devices/deci_tty_device.h"

namespace Core::Devices {

std::shared_ptr<BaseDevice> DeciTtyDevice::Create(u32 handle, const char*, s32, u16) {
    return std::static_pointer_cast<BaseDevice>(std::make_shared<DeciTtyDevice>(handle));
}

KernelError DeciTtyDevice::ioctl(u32 cmd, void* args) {
    LOG_ERROR(Kernel_Fs, "(STUBBED) called, cmd = {:#x}", cmd);
    return KernelError::Ok;
}

KernelError DeciTtyDevice::write(const void* buf, u64 nbytes, u64* out_bytes) {
    LOG_ERROR(Kernel_Fs, "(STUBBED) called");
    *out_bytes = 0;
    return KernelError::Ok;
}

KernelError DeciTtyDevice::writev(const Libraries::Kernel::OrbisKernelIovec* iov, s32 iovcnt,
                                  u64* out_bytes) {
    LOG_ERROR(Kernel_Fs, "(STUBBED) called");
    *out_bytes = 0;
    return KernelError::Ok;
}

KernelError DeciTtyDevice::readv(const Libraries::Kernel::OrbisKernelIovec* iov, s32 iovcnt,
                                 u64* out_bytes) {
    LOG_ERROR(Kernel_Fs, "(STUBBED) called");
    *out_bytes = 0;
    return KernelError::Ok;
}

KernelError DeciTtyDevice::preadv(const Libraries::Kernel::OrbisKernelIovec* iov, s32 iovcnt,
                                  s64 offset, u64* out_bytes) {
    LOG_ERROR(Kernel_Fs, "(STUBBED) called");
    *out_bytes = 0;
    return KernelError::Ok;
}

KernelError DeciTtyDevice::lseek(s64 offset, s32 whence, s64* out_offset) {
    LOG_ERROR(Kernel_Fs, "(STUBBED) called");
    *out_offset = 0;
    return KernelError::Ok;
}

KernelError DeciTtyDevice::read(void* buf, u64 nbytes, u64* out_bytes) {
    LOG_ERROR(Kernel_Fs, "(STUBBED) called");
    *out_bytes = 0;
    return KernelError::Ok;
}

KernelError DeciTtyDevice::fstat(Libraries::Kernel::OrbisKernelStat* sb) {
    LOG_ERROR(Kernel_Fs, "(STUBBED) called");
    return KernelError::Ok;
}

KernelError DeciTtyDevice::fsync() {
    LOG_ERROR(Kernel_Fs, "(STUBBED) called");
    return KernelError::Ok;
}

KernelError DeciTtyDevice::ftruncate(s64 length) {
    LOG_ERROR(Kernel_Fs, "(STUBBED) called");
    return KernelError::Ok;
}

KernelError DeciTtyDevice::getdents(void* buf, u32 nbytes, s64* basep, u64* out_bytes) {
    LOG_ERROR(Kernel_Fs, "(STUBBED) called");
    *out_bytes = 0;
    return KernelError::Ok;
}

KernelError DeciTtyDevice::pwrite(const void* buf, u64 nbytes, s64 offset, u64* out_bytes) {
    LOG_ERROR(Kernel_Fs, "(STUBBED) called");
    *out_bytes = 0;
    return KernelError::Ok;
}

} // namespace Core::Devices