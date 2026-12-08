// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include "common/enum.h"
#include "common/types.h"
#include "core/kernel/errno.h"

namespace Core {

struct KThread;

enum class KeventFlags : u16 {
    Add = 0x0001u,
    Delete = 0x0002u,
    Enable = 0x0004u,
    Disable = 0x0008u,
    OneShot = 0x0010u,
    Clear = 0x0020u,
    Receipt = 0x0040u,
    Dispatch = 0x0080u,
    SysFlags = 0xf000u,
    Error = 0x4000u,
    Eof = 0x8000u,
};
DECLARE_ENUM_FLAG_OPERATORS(KeventFlags)

struct Kevent {
    u64 ident{};
    s16 filter{};
    KeventFlags flags{};
    u32 fflags{};
    s64 data{};
    void* udata{};
};
static_assert(sizeof(Kevent) == 0x20);

SyscallResult SysKqueue(KThread& td);
SyscallResult SysKqueueex(KThread& td, const char* name, s32 flags);
SyscallResult SysKevent(KThread& td, s32 fd, const Kevent* changelist, s32 nchanges,
                        Kevent* eventlist, s32 nevents, const void* timeout);

KernelError KqueueClose(s32 fd);
void KnoteFdClose(s32 fd);
bool HasKqueue(s32 fd);

void KqueueNotifyDisplay(u64 ident, u64 event_hint);

} // namespace Core
