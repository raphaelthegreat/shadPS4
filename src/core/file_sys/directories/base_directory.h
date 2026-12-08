// SPDX-FileCopyrightText: Copyright 2025 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <vector>
#include "common/types.h"
#include "core/kernel/errno.h"
#include "core/libraries/kernel/file_system.h"

namespace Libraries::Kernel {
struct OrbisKernelStat;
struct OrbisKernelIovec;
struct OrbisKernelDirent;
} // namespace Libraries::Kernel

namespace Core::Directories {

class BaseDirectory {
protected:
    static inline u32 fileno_pool{10};

    static u32 next_fileno() {
        return ++fileno_pool;
    }

    s64 file_offset = 0;
    u64 directory_size = 0;
    std::vector<u8> dirent_cache_bin{};

public:
    explicit BaseDirectory();

    virtual ~BaseDirectory() = 0;

    virtual KernelError read(void* buf, u64 nbytes, u64* out_bytes) {
        return KernelError::IsDir;
    }

    virtual KernelError readv(const Libraries::Kernel::OrbisKernelIovec* iov, s32 iovcnt,
                              u64* out_bytes);
    virtual KernelError preadv(const Libraries::Kernel::OrbisKernelIovec* iov, s32 iovcnt,
                               s64 offset, u64* out_bytes);

    virtual KernelError write(const void* buf, u64 nbytes, u64* out_bytes) {
        return KernelError::IsDir;
    }

    virtual KernelError writev(const Libraries::Kernel::OrbisKernelIovec* iov, s32 iovcnt,
                               u64* out_bytes) {
        return KernelError::IsDir;
    }

    virtual KernelError pwritev(const Libraries::Kernel::OrbisKernelIovec* iov, s32 iovcnt,
                                s64 offset, u64* out_bytes) {
        return KernelError::IsDir;
    }

    virtual KernelError lseek(s64 offset, s32 whence, s64* out_offset);

    virtual KernelError fstat(Libraries::Kernel::OrbisKernelStat* stat) {
        return KernelError::BadF;
    }

    virtual KernelError getdents(void* buf, u64 nbytes, s64* basep, u64* out_bytes) {
        return KernelError::BadF;
    }
};

} // namespace Core::Directories