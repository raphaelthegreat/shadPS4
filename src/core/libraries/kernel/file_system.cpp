// SPDX-FileCopyrightText: Copyright 2024-2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include "common/logging/log.h"
#include "core/libraries/error_codes.h"
#include "core/libraries/kernel/file_system.h"
#include "core/libraries/kernel/kernel.h"
#include "core/libraries/kernel/orbis_error.h"
#include "core/libraries/kernel/posix_error.h"
#include "core/libraries/libs.h"
#include "core/memory/dynlib.h"
#include "core/memory/thr.h"
#include "core/memory/vfs_syscalls.h"

namespace Libraries::Kernel {

namespace {

template <typename Ret>
Ret PosixResult(const Core::SyscallResult& res) {
    if (res.error != Core::KernelError::Ok) {
        *__Error() = Core::ToErrno(res.error);
        return static_cast<Ret>(-1);
    }
    return static_cast<Ret>(res.ret0);
}

s32 PosixError(Core::KernelError err) {
    if (err != Core::KernelError::Ok) {
        *__Error() = Core::ToErrno(err);
        return -1;
    }
    return 0;
}

template <typename Ret>
Ret SceResult(const Core::SyscallResult& res) {
    if (res.error != Core::KernelError::Ok) {
        return static_cast<Ret>(ErrnoToSceKernelError(Core::ToErrno(res.error)));
    }
    return static_cast<Ret>(res.ret0);
}

s32 SceError(Core::KernelError err) {
    if (err != Core::KernelError::Ok) {
        return ErrnoToSceKernelError(Core::ToErrno(err));
    }
    return ORBIS_OK;
}

} // namespace

s32 PS4_SYSV_ABI open(const char* raw_path, s32 flags, u16 mode) {
    return PosixResult<s32>(Core::SysOpen(Core::CurThread(), raw_path, flags, mode));
}

s32 PS4_SYSV_ABI posix_open(const char* filename, s32 flags, u16 mode) {
    return open(filename, flags, mode);
}

s32 PS4_SYSV_ABI posix_openat(s32 fd, const char* path, s32 flags, u16 mode) {
    return PosixResult<s32>(Core::SysOpenat(Core::CurThread(), fd, path, flags, mode));
}

s32 PS4_SYSV_ABI posix_creat(const char* path, u16 mode) {
    return posix_open(path, ORBIS_KERNEL_O_WRONLY | ORBIS_KERNEL_O_CREAT | ORBIS_KERNEL_O_TRUNC,
                      mode);
}

s32 PS4_SYSV_ABI posix_pipe(s32 fildes[2]) {
    if (fildes == nullptr) {
        *__Error() = POSIX_EFAULT;
        return -1;
    }
    const auto res = Core::SysPipe(Core::CurThread());
    if (res.error != Core::KernelError::Ok) {
        *__Error() = Core::ToErrno(res.error);
        return -1;
    }
    fildes[0] = static_cast<s32>(res.ret0);
    fildes[1] = static_cast<s32>(res.ret1);
    return 0;
}

s32 PS4_SYSV_ABI sceKernelOpen(const char* path, s32 flags, /* SceKernelMode*/ u16 mode) {
    return SceResult<s32>(Core::SysOpen(Core::CurThread(), path, flags, mode));
}

s32 PS4_SYSV_ABI close(s32 fd) {
    return PosixError(Core::SysClose(Core::CurThread(), fd));
}

s32 PS4_SYSV_ABI posix_close(s32 fd) {
    return close(fd);
}

s32 PS4_SYSV_ABI sceKernelClose(s32 fd) {
    return SceError(Core::SysClose(Core::CurThread(), fd));
}

s32 PS4_SYSV_ABI posix_fcntl(s32 fd, s32 cmd, s64 arg) {
    return PosixResult<s32>(Core::SysFcntl(Core::CurThread(), fd, cmd, arg));
}

s32 PS4_SYSV_ABI sceKernelFcntl(s32 fd, s32 cmd, s64 arg) {
    return SceResult<s32>(Core::SysFcntl(Core::CurThread(), fd, cmd, arg));
}

s32 PS4_SYSV_ABI posix_dup(s32 old_fd) {
    return PosixResult<s32>(Core::SysDup(Core::CurThread(), old_fd));
}

s32 PS4_SYSV_ABI posix_dup2(s32 old_fd, s32 new_fd) {
    return PosixResult<s32>(Core::SysDup2(Core::CurThread(), old_fd, new_fd));
}

s64 PS4_SYSV_ABI write(s32 fd, const void* buf, u64 nbytes) {
    return PosixResult<s64>(Core::SysWrite(Core::CurThread(), fd, buf, nbytes));
}

s64 PS4_SYSV_ABI posix_write(s32 fd, const void* buf, u64 nbytes) {
    return write(fd, buf, nbytes);
}

s64 PS4_SYSV_ABI sceKernelWrite(s32 fd, const void* buf, u64 nbytes) {
    return SceResult<s64>(Core::SysWrite(Core::CurThread(), fd, buf, nbytes));
}

s64 PS4_SYSV_ABI readv(s32 fd, const OrbisKernelIovec* iov, s32 iovcnt) {
    return PosixResult<s64>(Core::SysReadv(Core::CurThread(), fd, iov, iovcnt));
}

s64 PS4_SYSV_ABI posix_readv(s32 fd, const OrbisKernelIovec* iov, s32 iovcnt) {
    return readv(fd, iov, iovcnt);
}

s64 PS4_SYSV_ABI sceKernelReadv(s32 fd, const OrbisKernelIovec* iov, s32 iovcnt) {
    return SceResult<s64>(Core::SysReadv(Core::CurThread(), fd, iov, iovcnt));
}

s64 PS4_SYSV_ABI writev(s32 fd, const OrbisKernelIovec* iov, s32 iovcnt) {
    return PosixResult<s64>(Core::SysWritev(Core::CurThread(), fd, iov, iovcnt));
}

s64 PS4_SYSV_ABI posix_writev(s32 fd, const OrbisKernelIovec* iov, s32 iovcnt) {
    return writev(fd, iov, iovcnt);
}

s64 PS4_SYSV_ABI sceKernelWritev(s32 fd, const OrbisKernelIovec* iov, s32 iovcnt) {
    return SceResult<s64>(Core::SysWritev(Core::CurThread(), fd, iov, iovcnt));
}

s64 PS4_SYSV_ABI posix_lseek(s32 fd, s64 offset, s32 whence) {
    return PosixResult<s64>(Core::SysLseek(Core::CurThread(), fd, offset, whence));
}

s64 PS4_SYSV_ABI sceKernelLseek(s32 fd, s64 offset, s32 whence) {
    return SceResult<s64>(Core::SysLseek(Core::CurThread(), fd, offset, whence));
}

s64 PS4_SYSV_ABI read(s32 fd, void* buf, u64 nbytes) {
    return PosixResult<s64>(Core::SysRead(Core::CurThread(), fd, buf, nbytes));
}

s64 PS4_SYSV_ABI posix_read(s32 fd, void* buf, u64 nbytes) {
    return read(fd, buf, nbytes);
}

s64 PS4_SYSV_ABI sceKernelRead(s32 fd, void* buf, u64 nbytes) {
    return SceResult<s64>(Core::SysRead(Core::CurThread(), fd, buf, nbytes));
}

s32 PS4_SYSV_ABI posix_mkdir(const char* path, u16 mode) {
    return PosixError(Core::SysMkdir(Core::CurThread(), path, mode));
}

s32 PS4_SYSV_ABI sceKernelMkdir(const char* path, u16 mode) {
    return SceError(Core::SysMkdir(Core::CurThread(), path, mode));
}

s32 PS4_SYSV_ABI posix_rmdir(const char* path) {
    return PosixError(Core::SysRmdir(Core::CurThread(), path));
}

s32 PS4_SYSV_ABI sceKernelRmdir(const char* path) {
    return SceError(Core::SysRmdir(Core::CurThread(), path));
}

s32 PS4_SYSV_ABI posix_access(const char* path, s32 mode) {
    return PosixError(Core::SysAccess(Core::CurThread(), path, mode));
}

s32 PS4_SYSV_ABI posix_chdir(const char* path) {
    return PosixError(Core::SysChdir(Core::CurThread(), path));
}

s32 PS4_SYSV_ABI posix_stat(const char* path, OrbisKernelStat* sb) {
    return PosixError(Core::SysStat(Core::CurThread(), path, sb));
}

s32 PS4_SYSV_ABI posix_lstat(const char* path, OrbisKernelStat* sb) {
    return PosixError(Core::SysLstat(Core::CurThread(), path, sb));
}

s32 PS4_SYSV_ABI sceKernelStat(const char* path, OrbisKernelStat* sb) {
    return SceError(Core::SysStat(Core::CurThread(), path, sb));
}

s32 PS4_SYSV_ABI sceKernelCheckReachability(const char* path) {
    return SceError(Core::KernCheckReachability(path));
}

s32 PS4_SYSV_ABI fstat(s32 fd, OrbisKernelStat* sb) {
    return PosixError(Core::SysFstat(Core::CurThread(), fd, sb));
}

s32 PS4_SYSV_ABI posix_fstat(s32 fd, OrbisKernelStat* sb) {
    return fstat(fd, sb);
}

s32 PS4_SYSV_ABI sceKernelFstat(s32 fd, OrbisKernelStat* sb) {
    return SceError(Core::SysFstat(Core::CurThread(), fd, sb));
}

s64 PS4_SYSV_ABI posix_fpathconf(s32 fd, s32 name) {
    return PosixResult<s64>(Core::SysFpathconf(Core::CurThread(), fd, name));
}

s64 PS4_SYSV_ABI posix_pathconf(const char* path, s32 name) {
    return PosixResult<s64>(Core::SysPathconf(Core::CurThread(), path, name));
}

s32 PS4_SYSV_ABI posix_fstatfs(s32 fd, OrbisKernelStatfs* buf) {
    return PosixError(Core::SysFstatfs(Core::CurThread(), fd, buf));
}

s32 PS4_SYSV_ABI posix_statfs(const char* path, OrbisKernelStatfs* buf) {
    return PosixError(Core::SysStatfs(Core::CurThread(), path, buf));
}

s32 PS4_SYSV_ABI posix_ftruncate(s32 fd, s64 length) {
    return PosixError(Core::SysFtruncate(Core::CurThread(), fd, length));
}

s32 PS4_SYSV_ABI sceKernelFtruncate(s32 fd, s64 length) {
    return SceError(Core::SysFtruncate(Core::CurThread(), fd, length));
}

s32 PS4_SYSV_ABI posix_truncate(const char* path, s64 length) {
    return PosixError(Core::SysTruncate(Core::CurThread(), path, length));
}

s32 PS4_SYSV_ABI sceKernelTruncate(const char* path, s64 length) {
    return SceError(Core::SysTruncate(Core::CurThread(), path, length));
}

s32 PS4_SYSV_ABI posix_chmod(const char* path, u32 mode) {
    return PosixError(Core::SysChmod(Core::CurThread(), path, mode));
}

s32 PS4_SYSV_ABI sceKernelChmod(const char* path, u32 mode) {
    return SceError(Core::SysChmod(Core::CurThread(), path, mode));
}

s32 PS4_SYSV_ABI posix_fchmod(s32 fd, u32 mode) {
    return PosixError(Core::SysFchmod(Core::CurThread(), fd, mode));
}

s32 PS4_SYSV_ABI sceKernelFchmod(s32 fd, u32 mode) {
    return SceError(Core::SysFchmod(Core::CurThread(), fd, mode));
}

s32 PS4_SYSV_ABI posix_utimes(const char* path, const OrbisKernelTimeval* times) {
    return PosixError(Core::SysUtimes(Core::CurThread(), path,
                                      reinterpret_cast<const Core::KernelTimeval*>(times)));
}

s32 PS4_SYSV_ABI sceKernelUtimes(const char* path, const OrbisKernelTimeval* times) {
    return SceError(Core::SysUtimes(Core::CurThread(), path,
                                    reinterpret_cast<const Core::KernelTimeval*>(times)));
}

s32 PS4_SYSV_ABI posix_futimes(s32 fd, const OrbisKernelTimeval* times) {
    return PosixError(Core::SysFutimes(Core::CurThread(), fd,
                                       reinterpret_cast<const Core::KernelTimeval*>(times)));
}

s32 PS4_SYSV_ABI sceKernelFutimes(s32 fd, const OrbisKernelTimeval* times) {
    return SceError(Core::SysFutimes(Core::CurThread(), fd,
                                     reinterpret_cast<const Core::KernelTimeval*>(times)));
}

s32 PS4_SYSV_ABI posix_rename(const char* from, const char* to) {
    return PosixError(Core::SysRename(Core::CurThread(), from, to));
}

s32 PS4_SYSV_ABI sceKernelRename(const char* from, const char* to) {
    return SceError(Core::SysRename(Core::CurThread(), from, to));
}

s64 PS4_SYSV_ABI posix_preadv(s32 fd, const OrbisKernelIovec* iov, s32 iovcnt, s64 offset) {
    return PosixResult<s64>(Core::SysPreadv(Core::CurThread(), fd, iov, iovcnt, offset));
}

s64 PS4_SYSV_ABI sceKernelPreadv(s32 fd, const OrbisKernelIovec* iov, s32 iovcnt, s64 offset) {
    return SceResult<s64>(Core::SysPreadv(Core::CurThread(), fd, iov, iovcnt, offset));
}

s64 PS4_SYSV_ABI posix_pread(s32 fd, void* buf, u64 nbytes, s64 offset) {
    return PosixResult<s64>(Core::SysPread(Core::CurThread(), fd, buf, nbytes, offset));
}

s64 PS4_SYSV_ABI sceKernelPread(s32 fd, void* buf, u64 nbytes, s64 offset) {
    return SceResult<s64>(Core::SysPread(Core::CurThread(), fd, buf, nbytes, offset));
}

s32 PS4_SYSV_ABI posix_fsync(s32 fd) {
    return PosixError(Core::SysFsync(Core::CurThread(), fd));
}

s32 PS4_SYSV_ABI sceKernelFsync(s32 fd) {
    return SceError(Core::SysFsync(Core::CurThread(), fd));
}

s32 PS4_SYSV_ABI posix_fdatasync(s32 fd) {
    return PosixError(Core::SysFdatasync(Core::CurThread(), fd));
}

s32 PS4_SYSV_ABI sceKernelFdatasync(s32 fd) {
    return SceError(Core::SysFdatasync(Core::CurThread(), fd));
}

void PS4_SYSV_ABI posix_sync() {
    Core::SysSync(Core::CurThread());
}

void PS4_SYSV_ABI sceKernelSync() {
    Core::SysSync(Core::CurThread());
}

s32 PS4_SYSV_ABI posix_flock(s32 fd, s32 operation) {
    return PosixError(Core::SysFlock(Core::CurThread(), fd, operation));
}

s32 PS4_SYSV_ABI sceKernelFlock(s32 fd, s32 operation) {
    return SceError(Core::SysFlock(Core::CurThread(), fd, operation));
}

s64 PS4_SYSV_ABI posix_getdents(s32 fd, char* buf, u64 nbytes) {
    return PosixResult<s64>(Core::SysGetdents(Core::CurThread(), fd, buf, nbytes));
}

s64 PS4_SYSV_ABI sceKernelGetdents(s32 fd, char* buf, u64 nbytes) {
    return SceResult<s64>(Core::SysGetdents(Core::CurThread(), fd, buf, nbytes));
}

s64 PS4_SYSV_ABI getdirentries(s32 fd, char* buf, u64 nbytes, s64* basep) {
    return PosixResult<s64>(Core::SysGetdirentries(Core::CurThread(), fd, buf, nbytes, basep));
}

s64 PS4_SYSV_ABI posix_getdirentries(s32 fd, char* buf, u64 nbytes, s64* basep) {
    return getdirentries(fd, buf, nbytes, basep);
}

s64 PS4_SYSV_ABI sceKernelGetdirentries(s32 fd, char* buf, u64 nbytes, s64* basep) {
    return SceResult<s64>(Core::SysGetdirentries(Core::CurThread(), fd, buf, nbytes, basep));
}

s64 PS4_SYSV_ABI posix_pwritev(s32 fd, const OrbisKernelIovec* iov, s32 iovcnt, s64 offset) {
    return PosixResult<s64>(Core::SysPwritev(Core::CurThread(), fd, iov, iovcnt, offset));
}

s64 PS4_SYSV_ABI posix_pwrite(s32 fd, void* buf, u64 nbytes, s64 offset) {
    return PosixResult<s64>(Core::SysPwrite(Core::CurThread(), fd, buf, nbytes, offset));
}

s64 PS4_SYSV_ABI sceKernelPwrite(s32 fd, void* buf, u64 nbytes, s64 offset) {
    return SceResult<s64>(Core::SysPwrite(Core::CurThread(), fd, buf, nbytes, offset));
}

s64 PS4_SYSV_ABI sceKernelPwritev(s32 fd, const OrbisKernelIovec* iov, s32 iovcnt, s64 offset) {
    return SceResult<s64>(Core::SysPwritev(Core::CurThread(), fd, iov, iovcnt, offset));
}

s32 PS4_SYSV_ABI posix_unlink(const char* path) {
    return PosixError(Core::SysUnlink(Core::CurThread(), path));
}

s32 PS4_SYSV_ABI sceKernelUnlink(const char* path) {
    return SceError(Core::SysUnlink(Core::CurThread(), path));
}

s32 PS4_SYSV_ABI posix_select(s32 nfds, Core::KernelFdSet* readfds, Core::KernelFdSet* writefds,
                              Core::KernelFdSet* exceptfds, OrbisKernelTimeval* timeout) {
    return PosixResult<s32>(Core::SysSelect(Core::CurThread(), nfds, readfds, writefds, exceptfds,
                                            reinterpret_cast<Core::KernelTimeval*>(timeout)));
}

void RegisterFileSystem(HleModuleDefinition& module) {
    module.AddExports(
        "libkernel", 1, "libkernel", Hle::Export::Func<&open, "6c3rCVE-fTU">,
        Hle::Export::Func<&posix_open, "wuCroIGjt2g">,
        Hle::Export::Func<&sceKernelOpen, "1G3lF1Gg1k8">, Hle::Export::Func<&close, "NNtFaKJbPt0">,
        Hle::Export::Func<&posix_close, "bY-PO6JhzhQ">,
        Hle::Export::Func<&sceKernelClose, "UK2Tl2DWUns">, Hle::Export::Func<&write, "FxVZqBAA7ks">,
        Hle::Export::Func<&posix_write, "FN4gaPmuFV8">,
        Hle::Export::Func<&sceKernelWrite, "4wSze92BhLI">, Hle::Export::Func<&readv, "+WRlkKjZvag">,
        Hle::Export::Func<&readv, "I7ImcLds-uU">, Hle::Export::Func<&sceKernelReadv, "QqxBetgJH+g">,
        Hle::Export::Func<&writev, "YSHRBRLn2pI">, Hle::Export::Func<&writev, "Z2aKdxzS4KE">,
        Hle::Export::Func<&sceKernelWritev, "kAt6VDbHmro">,
        Hle::Export::Func<&posix_lseek, "Oy6IpwgtYOk">,
        Hle::Export::Func<&sceKernelLseek, "oib76F-12fk">, Hle::Export::Func<&read, "DRuBt2pvICk">,
        Hle::Export::Func<&posix_read, "AqBioC2vF3I">,
        Hle::Export::Func<&sceKernelRead, "Cg4srZ6TKbU">,
        Hle::Export::Func<&posix_mkdir, "JGMio+21L4c">,
        Hle::Export::Func<&sceKernelMkdir, "1-LFLmRFxxM">,
        Hle::Export::Func<&posix_rmdir, "c7ZnT7V1B98">,
        Hle::Export::Func<&sceKernelRmdir, "naInUjYt3so">,
        Hle::Export::Func<&posix_chdir, "6mMQ1MSPW-Q">,
        Hle::Export::Func<&posix_lstat, "DRGXpDDh8Ng">,
        Hle::Export::Func<&posix_stat, "E6ao34wPw+U">,
        Hle::Export::Func<&sceKernelStat, "eV9wAD2riIA">,
        Hle::Export::Func<&sceKernelCheckReachability, "uWyW3v98sU4">,
        Hle::Export::Func<&posix_fstat, "mqQMh1zPPT8">,
        Hle::Export::Func<&posix_fstat, "A0O5kF5x4LQ">,
        Hle::Export::Func<&sceKernelFstat, "kBwCPsYX-m4">,
        Hle::Export::Func<&posix_ftruncate, "ih4CD9-gghM">,
        Hle::Export::Func<&sceKernelFtruncate, "VW3TVZiM4-E">,
        Hle::Export::Func<&posix_truncate, "ayrtszI7GBg">,
        Hle::Export::Func<&sceKernelTruncate, "WlyEA-sLDf0">,
        Hle::Export::Func<&posix_chmod, "z0dtnPxYgtg">,
        Hle::Export::Func<&sceKernelChmod, "fgIsQ10xYVA">,
        Hle::Export::Func<&posix_fchmod, "n01yNbQO5W4">,
        Hle::Export::Func<&sceKernelFchmod, "UtszJWHrDcA">,
        Hle::Export::Func<&posix_utimes, "GDuV00CHrUg">,
        Hle::Export::Func<&sceKernelUtimes, "0Cq8ipKr9n0">,
        Hle::Export::Func<&posix_futimes, "+0EDo7YzcoU">,
        Hle::Export::Func<&sceKernelFutimes, "NLq2b1jOaN0">,
        Hle::Export::Func<&posix_rename, "NN01qLRhiqU">,
        Hle::Export::Func<&sceKernelRename, "52NcYU9+lEo">,
        Hle::Export::Func<&posix_preadv, "ZaRzaapAZwM">,
        Hle::Export::Func<&sceKernelPreadv, "yTj62I7kw4s">,
        Hle::Export::Func<&posix_pread, "ezv-RSBNKqI">,
        Hle::Export::Func<&sceKernelPread, "+r3rMFwItV4">,
        Hle::Export::Func<&posix_fsync, "juWbTNM+8hw">,
        Hle::Export::Func<&sceKernelFsync, "fTx66l5iWIA">,
        Hle::Export::Func<&posix_fdatasync, "KIbJFQ0I1Cg">,
        Hle::Export::Func<&sceKernelFdatasync, "30Rh4ixbKy4">,
        Hle::Export::Func<&posix_sync, "Y2OqwJQ3lr8">,
        Hle::Export::Func<&sceKernelSync, "uvT2iYBBnkY">,
        Hle::Export::Func<&sceKernelGetdents, "j2AIqSqJP0w">,
        Hle::Export::Func<&getdirentries, "sfKygSjIbI8">,
        Hle::Export::Func<&getdirentries, "f09KvIPy-QY">,
        Hle::Export::Func<&posix_getdents, "2G6i6hMIUUY">,
        Hle::Export::Func<&sceKernelGetdirentries, "taRWhTJFTgE">,
        Hle::Export::Func<&posix_pwrite, "C2kJ-byS5rM">,
        Hle::Export::Func<&posix_pwritev, "FCcmRZhWtOk">,
        Hle::Export::Func<&sceKernelPwrite, "nKWi-N2HBV4">);

    module.AddExports(
        "libkernel", 1, "libkernel", Hle::Export::Func<&sceKernelPwritev, "mBd4AfLP+u8">,
        Hle::Export::Func<&posix_unlink, "VAzswvTOCzI">,
        Hle::Export::Func<&posix_flock, "9eMlfusH4sU">,
        Hle::Export::Func<&sceKernelFlock, "YDg-SQj66AQ">,
        Hle::Export::Func<&sceKernelUnlink, "AUXVxWeJU-A">,
        Hle::Export::Func<&posix_select, "T8fER+tIGgk">,
        Hle::Export::Func<&posix_fcntl, "8nY19bKoiZk">,
        Hle::Export::Func<&posix_fcntl, "t0fXUzq61Z4">,
        Hle::Export::Func<&sceKernelFcntl, "SoZkxZkCHaw">,
        Hle::Export::Func<&posix_dup, "iiQjzvfWDq0">, Hle::Export::Func<&posix_dup2, "wdUufa9g-D8">,
        Hle::Export::Func<&posix_dup2, "W8f1adVl+48">,
        Hle::Export::Func<&posix_openat, "bGVEgWXy6dg">,
        Hle::Export::Func<&posix_openat, "A8Yk5AhNDck">,
        Hle::Export::Func<&posix_creat, "5AMS0IntU8I">,
        Hle::Export::Func<&posix_pipe, "-Jp7F+pXxNg">,
        Hle::Export::Func<&posix_fpathconf, "cZq1zIzFN7s">,
        Hle::Export::Func<&posix_fpathconf, "FKPT9p58MAQ">,
        Hle::Export::Func<&posix_pathconf, "oc98+zOImus">,
        Hle::Export::Func<&posix_fstatfs, "17Mfe1B3X6U">,
        Hle::Export::Func<&posix_fstatfs, "+rWFNYiNaEM">,
        Hle::Export::Func<&posix_statfs, "ngZnQWyUvGI">);

    module.AddExports("libScePosix", 1, "libkernel", Hle::Export::Func<&posix_open, "wuCroIGjt2g">,
                      Hle::Export::Func<&posix_close, "bY-PO6JhzhQ">,
                      Hle::Export::Func<&posix_write, "FN4gaPmuFV8">,
                      Hle::Export::Func<&posix_lseek, "Oy6IpwgtYOk">,
                      Hle::Export::Func<&posix_read, "AqBioC2vF3I">,
                      Hle::Export::Func<&posix_mkdir, "JGMio+21L4c">,
                      Hle::Export::Func<&posix_rmdir, "c7ZnT7V1B98">,
                      Hle::Export::Func<&posix_stat, "E6ao34wPw+U">,
                      Hle::Export::Func<&posix_fstat, "mqQMh1zPPT8">,
                      Hle::Export::Func<&posix_ftruncate, "ih4CD9-gghM">,
                      Hle::Export::Func<&posix_truncate, "ayrtszI7GBg">,
                      Hle::Export::Func<&posix_chmod, "z0dtnPxYgtg">,
                      Hle::Export::Func<&posix_fchmod, "n01yNbQO5W4">,
                      Hle::Export::Func<&posix_utimes, "GDuV00CHrUg">,
                      Hle::Export::Func<&posix_futimes, "+0EDo7YzcoU">,
                      Hle::Export::Func<&posix_rename, "NN01qLRhiqU">,
                      Hle::Export::Func<&posix_pread, "ezv-RSBNKqI">,
                      Hle::Export::Func<&posix_fsync, "juWbTNM+8hw">,
                      Hle::Export::Func<&posix_fdatasync, "KIbJFQ0I1Cg">,
                      Hle::Export::Func<&posix_sync, "Y2OqwJQ3lr8">,
                      Hle::Export::Func<&posix_pwrite, "C2kJ-byS5rM">,
                      Hle::Export::Func<&posix_pwritev, "FCcmRZhWtOk">,
                      Hle::Export::Func<&posix_unlink, "VAzswvTOCzI">,
                      Hle::Export::Func<&posix_flock, "9eMlfusH4sU">,
                      Hle::Export::Func<&posix_select, "T8fER+tIGgk">,
                      Hle::Export::Func<&posix_fcntl, "8nY19bKoiZk">,
                      Hle::Export::Func<&posix_fcntl, "t0fXUzq61Z4">,
                      Hle::Export::Func<&posix_dup, "iiQjzvfWDq0">,
                      Hle::Export::Func<&posix_dup2, "wdUufa9g-D8">,
                      Hle::Export::Func<&posix_openat, "bGVEgWXy6dg">,
                      Hle::Export::Func<&posix_openat, "A8Yk5AhNDck">,
                      Hle::Export::Func<&posix_creat, "5AMS0IntU8I">,
                      Hle::Export::Func<&posix_pipe, "-Jp7F+pXxNg">,
                      Hle::Export::Func<&posix_fpathconf, "cZq1zIzFN7s">,
                      Hle::Export::Func<&posix_fpathconf, "FKPT9p58MAQ">,
                      Hle::Export::Func<&posix_pathconf, "oc98+zOImus">,
                      Hle::Export::Func<&posix_fstatfs, "17Mfe1B3X6U">,
                      Hle::Export::Func<&posix_fstatfs, "+rWFNYiNaEM">,
                      Hle::Export::Func<&posix_statfs, "ngZnQWyUvGI">);

    module.AddExports("libkernel_psmkit", 1, "libkernel",
                      Hle::Export::Func<&posix_access, "8vE6Z6VEYyk">,
                      Hle::Export::Func<&posix_chdir, "6mMQ1MSPW-Q">,
                      Hle::Export::Func<&posix_lstat, "DRGXpDDh8Ng">,
                      Hle::Export::Func<&posix_pipe, "-Jp7F+pXxNg">);
}

} // namespace Libraries::Kernel
