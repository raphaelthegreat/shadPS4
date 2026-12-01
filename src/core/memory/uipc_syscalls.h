// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include "common/types.h"
#include "core/memory/errno.h"
#include "core/memory/syscalls.h"

namespace Libraries::Net {
struct OrbisNetMsghdr;
struct OrbisNetSockaddr;
} // namespace Libraries::Net

namespace Core {

struct KThread;

SyscallResult SysRecvmsg(KThread& td, s32 s, Libraries::Net::OrbisNetMsghdr* msg, s32 flags);
SyscallResult SysSendmsg(KThread& td, s32 s, const Libraries::Net::OrbisNetMsghdr* msg, s32 flags);
SyscallResult SysRecvfrom(KThread& td, s32 s, void* buf, u64 len, s32 flags,
                          Libraries::Net::OrbisNetSockaddr* from, u32* fromlenaddr);
SyscallResult SysAccept(KThread& td, s32 s, Libraries::Net::OrbisNetSockaddr* name, u32* anamelen);
KernelError SysGetpeername(KThread& td, s32 fdes, Libraries::Net::OrbisNetSockaddr* asa, u32* alen);
KernelError SysGetsockname(KThread& td, s32 fdes, Libraries::Net::OrbisNetSockaddr* asa, u32* alen);
SyscallResult SysSocket(KThread& td, s32 domain, s32 type, s32 protocol);
KernelError SysConnect(KThread& td, s32 s, const Libraries::Net::OrbisNetSockaddr* name,
                       u32 namelen);
KernelError SysNetabort(KThread& td, s32 s, s32 flags);
KernelError SysBind(KThread& td, s32 s, const Libraries::Net::OrbisNetSockaddr* name, u32 namelen);
KernelError SysSetsockopt(KThread& td, s32 s, s32 level, s32 name, const void* val, u32 valsize);
KernelError SysListen(KThread& td, s32 s, s32 backlog);
SyscallResult SysSocketex(KThread& td, const char* name, s32 domain, s32 type, s32 protocol);
KernelError SysSocketclose(KThread& td, s32 s);
KernelError SysGetsockopt(KThread& td, s32 s, s32 level, s32 name, void* val, u32* avalsize);
SyscallResult SysSendto(KThread& td, s32 s, const void* buf, u64 len, s32 flags,
                        const Libraries::Net::OrbisNetSockaddr* to, u32 tolen);
KernelError SysShutdown(KThread& td, s32 s, s32 how);
KernelError SysSocketpair(KThread& td, s32 domain, s32 type, s32 protocol, s32* rsv);

} // namespace Core
