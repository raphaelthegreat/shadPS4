// SPDX-FileCopyrightText: Copyright 2025 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include "common/logging/log.h"
#include "common/singleton.h"
#include "core/file_sys/directories/base_directory.h"
#include "core/file_sys/fs.h"

namespace Core::Directories {

BaseDirectory::BaseDirectory() = default;

BaseDirectory::~BaseDirectory() = default;

KernelError BaseDirectory::readv(const Libraries::Kernel::OrbisKernelIovec* iov, s32 iovcnt,
                                 u64* out_bytes) {
    u64 bytes_read = 0;
    for (s32 i = 0; i < iovcnt; i++) {
        u64 n = 0;
        if (const auto err = read(iov[i].iov_base, iov[i].iov_len, &n); err != KernelError::Ok) {
            return err;
        }
        bytes_read += n;
    }
    *out_bytes = bytes_read;
    return KernelError::Ok;
}

KernelError BaseDirectory::preadv(const Libraries::Kernel::OrbisKernelIovec* iov, s32 iovcnt,
                                  s64 offset, u64* out_bytes) {
    const s64 old_file_pointer = file_offset;
    file_offset = offset;
    const auto err = readv(iov, iovcnt, out_bytes);
    file_offset = old_file_pointer;
    return err;
}

KernelError BaseDirectory::lseek(s64 offset, s32 whence, s64* out_offset) {
    s64 file_offset_new = ((0 == whence) * offset) + ((1 == whence) * (file_offset + offset)) +
                          ((2 == whence) * (directory_size + offset));
    if (file_offset_new < 0)
        return KernelError::Inval;

    file_offset = file_offset_new;
    *out_offset = file_offset;
    return KernelError::Ok;
}

} // namespace Core::Directories