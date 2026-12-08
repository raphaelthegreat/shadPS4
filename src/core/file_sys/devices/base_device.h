// SPDX-FileCopyrightText: Copyright 2025 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <memory>
#include "common/types.h"
#include "core/kernel/errno.h"

namespace Core {
struct VmObject;
enum class MemoryProt : u8;
enum class MemoryMapFlags : u32;
} // namespace Core

namespace Libraries::Kernel {
struct OrbisKernelStat;
struct OrbisKernelIovec;
} // namespace Libraries::Kernel

namespace Core::Devices {

class BaseDevice {
public:
    explicit BaseDevice();

    virtual ~BaseDevice() = 0;

    virtual KernelError ioctl(u32 cmd, void* args) {
        return KernelError::NotTy;
    }

    virtual KernelError mmap(u64 offset, u64 size, Core::MemoryProt prot,
                             Core::MemoryProt* max_prot, Core::MemoryMapFlags flags,
                             std::shared_ptr<VmObject>* out_object) {
        return KernelError::NoDev;
    }

    virtual KernelError write(const void* buf, u64 nbytes, u64* out_bytes) {
        return KernelError::BadF;
    }

    virtual KernelError readv(const Libraries::Kernel::OrbisKernelIovec* iov, s32 iovcnt,
                              u64* out_bytes) {
        return KernelError::BadF;
    }

    virtual KernelError writev(const Libraries::Kernel::OrbisKernelIovec* iov, s32 iovcnt,
                               u64* out_bytes) {
        return KernelError::BadF;
    }

    virtual KernelError preadv(const Libraries::Kernel::OrbisKernelIovec* iov, s32 iovcnt,
                               s64 offset, u64* out_bytes) {
        return KernelError::BadF;
    }

    virtual KernelError pwritev(const Libraries::Kernel::OrbisKernelIovec* iov, s32 iovcnt,
                                s64 offset, u64* out_bytes) {
        return KernelError::BadF;
    }

    virtual KernelError lseek(s64 offset, s32 whence, s64* out_offset) {
        return KernelError::BadF;
    }

    virtual KernelError read(void* buf, u64 nbytes, u64* out_bytes) {
        return KernelError::BadF;
    }

    virtual KernelError fstat(Libraries::Kernel::OrbisKernelStat* sb) {
        return KernelError::BadF;
    }

    virtual KernelError fsync() {
        return KernelError::BadF;
    }

    virtual KernelError ftruncate(s64 length) {
        return KernelError::BadF;
    }

    virtual KernelError getdents(void* buf, u32 nbytes, s64* basep, u64* out_bytes) {
        return KernelError::BadF;
    }

    virtual KernelError pwrite(const void* buf, u64 nbytes, s64 offset, u64* out_bytes) {
        return KernelError::BadF;
    }
};

} // namespace Core::Devices
