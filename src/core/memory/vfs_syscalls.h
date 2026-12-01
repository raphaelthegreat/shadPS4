// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include "common/types.h"
#include "core/libraries/kernel/file_system.h"
#include "core/memory/errno.h"
#include "core/memory/syscalls.h"

namespace Core {

struct KThread;

struct KernelFdSet {
    u64 bits[1024 / 64];
};
static_assert(sizeof(KernelFdSet) == 128);

SyscallResult SysOpen(KThread& td, const char* path, s32 flags, u16 mode);
SyscallResult SysOpenat(KThread& td, s32 fd, const char* path, s32 flags, u16 mode);
KernelError SysClose(KThread& td, s32 fd);
SyscallResult SysFcntl(KThread& td, s32 fd, s32 cmd, s64 arg);
SyscallResult SysDup(KThread& td, s32 old_fd);
SyscallResult SysDup2(KThread& td, s32 old_fd, s32 new_fd);
SyscallResult SysPipe(KThread& td);

SyscallResult SysRead(KThread& td, s32 fd, void* buf, u64 nbytes);
SyscallResult SysWrite(KThread& td, s32 fd, const void* buf, u64 nbytes);
SyscallResult SysReadv(KThread& td, s32 fd, const Libraries::Kernel::OrbisKernelIovec* iov,
                       s32 iovcnt);
SyscallResult SysWritev(KThread& td, s32 fd, const Libraries::Kernel::OrbisKernelIovec* iov,
                        s32 iovcnt);
SyscallResult SysPread(KThread& td, s32 fd, void* buf, u64 nbytes, s64 offset);
SyscallResult SysPwrite(KThread& td, s32 fd, const void* buf, u64 nbytes, s64 offset);
SyscallResult SysPreadv(KThread& td, s32 fd, const Libraries::Kernel::OrbisKernelIovec* iov,
                        s32 iovcnt, s64 offset);
SyscallResult SysPwritev(KThread& td, s32 fd, const Libraries::Kernel::OrbisKernelIovec* iov,
                         s32 iovcnt, s64 offset);
SyscallResult SysLseek(KThread& td, s32 fd, s64 offset, s32 whence);

KernelError SysMkdir(KThread& td, const char* path, u16 mode);
KernelError SysRmdir(KThread& td, const char* path);
KernelError SysUnlink(KThread& td, const char* path);
KernelError SysRename(KThread& td, const char* from, const char* to);
KernelError SysAccess(KThread& td, const char* path, s32 mode);
KernelError SysChdir(KThread& td, const char* path);

KernelError SysStat(KThread& td, const char* path, Libraries::Kernel::OrbisKernelStat* sb);
KernelError SysLstat(KThread& td, const char* path, Libraries::Kernel::OrbisKernelStat* sb);
KernelError SysFstat(KThread& td, s32 fd, Libraries::Kernel::OrbisKernelStat* sb);
SyscallResult SysPathconf(KThread& td, const char* path, s32 name);
SyscallResult SysFpathconf(KThread& td, s32 fd, s32 name);
KernelError SysStatfs(KThread& td, const char* path, Libraries::Kernel::OrbisKernelStatfs* buf);
KernelError SysFstatfs(KThread& td, s32 fd, Libraries::Kernel::OrbisKernelStatfs* buf);

KernelError SysTruncate(KThread& td, const char* path, s64 length);
KernelError SysFtruncate(KThread& td, s32 fd, s64 length);
KernelError SysChmod(KThread& td, const char* path, u32 mode);
KernelError SysFchmod(KThread& td, s32 fd, u32 mode);
KernelError SysUtimes(KThread& td, const char* path, const KernelTimeval* times);
KernelError SysFutimes(KThread& td, s32 fd, const KernelTimeval* times);

KernelError SysFsync(KThread& td, s32 fd);
KernelError SysFdatasync(KThread& td, s32 fd);
void SysSync(KThread& td);
KernelError SysFlock(KThread& td, s32 fd, s32 operation);

SyscallResult SysGetdents(KThread& td, s32 fd, char* buf, u64 nbytes);
SyscallResult SysGetdirentries(KThread& td, s32 fd, char* buf, u64 nbytes, s64* basep);
SyscallResult SysSelect(KThread& td, s32 nfds, KernelFdSet* readfds, KernelFdSet* writefds,
                        KernelFdSet* exceptfds, KernelTimeval* timeout);

KernelError KernCheckReachability(const char* path);

} // namespace Core
