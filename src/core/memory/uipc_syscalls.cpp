// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include "core/libraries/kernel/kernel.h"
#include "core/libraries/net/net_kernel.h"
#include "core/memory/uipc_syscalls.h"

namespace Core {

namespace {

KernelError LastNetError() {
    return static_cast<KernelError>(*Libraries::Kernel::__Error());
}

SyscallResult WrapNetResult(s64 ret) {
    return ret < 0 ? SyscallResult::Err(LastNetError()) : SyscallResult::Ok(static_cast<u64>(ret));
}

KernelError WrapNetError(s64 ret) {
    return ret < 0 ? LastNetError() : KernelError::Ok;
}

} // namespace

SyscallResult SysRecvmsg(KThread&, s32 s, Libraries::Net::OrbisNetMsghdr* msg, s32 flags) {
    return WrapNetResult(Libraries::Net::sys_recvmsg(s, msg, flags));
}

SyscallResult SysSendmsg(KThread&, s32 s, const Libraries::Net::OrbisNetMsghdr* msg, s32 flags) {
    return WrapNetResult(Libraries::Net::sys_sendmsg(s, msg, flags));
}

SyscallResult SysRecvfrom(KThread&, s32 s, void* buf, u64 len, s32 flags,
                          Libraries::Net::OrbisNetSockaddr* from, u32* fromlenaddr) {
    return WrapNetResult(Libraries::Net::sys_recvfrom(s, buf, len, flags, from, fromlenaddr));
}

SyscallResult SysAccept(KThread&, s32 s, Libraries::Net::OrbisNetSockaddr* name, u32* anamelen) {
    return WrapNetResult(Libraries::Net::sys_accept(s, name, anamelen));
}

KernelError SysGetpeername(KThread&, s32 fdes, Libraries::Net::OrbisNetSockaddr* asa, u32* alen) {
    return WrapNetError(Libraries::Net::sys_getpeername(fdes, asa, alen));
}

KernelError SysGetsockname(KThread&, s32 fdes, Libraries::Net::OrbisNetSockaddr* asa, u32* alen) {
    return WrapNetError(Libraries::Net::sys_getsockname(fdes, asa, alen));
}

SyscallResult SysSocket(KThread&, s32 domain, s32 type, s32 protocol) {
    return WrapNetResult(Libraries::Net::sys_socket(domain, type, protocol));
}

KernelError SysConnect(KThread&, s32 s, const Libraries::Net::OrbisNetSockaddr* name, u32 namelen) {
    return WrapNetError(Libraries::Net::sys_connect(s, name, namelen));
}

KernelError SysNetabort(KThread&, s32 s, s32 flags) {
    return WrapNetError(Libraries::Net::sys_netabort(s, flags));
}

KernelError SysBind(KThread&, s32 s, const Libraries::Net::OrbisNetSockaddr* name, u32 namelen) {
    return WrapNetError(Libraries::Net::sys_bind(s, name, namelen));
}

KernelError SysSetsockopt(KThread&, s32 s, s32 level, s32 name, const void* val, u32 valsize) {
    return WrapNetError(Libraries::Net::sys_setsockopt(s, level, name, val, valsize));
}

KernelError SysListen(KThread&, s32 s, s32 backlog) {
    return WrapNetError(Libraries::Net::sys_listen(s, backlog));
}

SyscallResult SysSocketex(KThread&, const char* name, s32 domain, s32 type, s32 protocol) {
    return WrapNetResult(Libraries::Net::sys_socketex(name, domain, type, protocol));
}

KernelError SysSocketclose(KThread&, s32 s) {
    return WrapNetError(Libraries::Net::sys_socketclose(s));
}

KernelError SysGetsockopt(KThread&, s32 s, s32 level, s32 name, void* val, u32* avalsize) {
    return WrapNetError(Libraries::Net::sys_getsockopt(s, level, name, val, avalsize));
}

SyscallResult SysSendto(KThread&, s32 s, const void* buf, u64 len, s32 flags,
                        const Libraries::Net::OrbisNetSockaddr* to, u32 tolen) {
    return WrapNetResult(Libraries::Net::sys_sendto(s, buf, len, flags, to, tolen));
}

KernelError SysShutdown(KThread&, s32 s, s32 how) {
    return WrapNetError(Libraries::Net::sys_shutdown(s, how));
}

KernelError SysSocketpair(KThread&, s32 domain, s32 type, s32 protocol, s32* rsv) {
    return WrapNetError(Libraries::Net::sys_socketpair(domain, type, protocol, rsv));
}

} // namespace Core
