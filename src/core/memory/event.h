// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include "common/types.h"
#include "core/memory/errno.h"
#include "core/memory/syscalls.h"

namespace Core {

struct KThread;

// Matches FreeBSD / Orbis struct kevent (32 bytes, 0x20)
struct Kevent {
    u64 ident{};
    s16 filter{};
    u16 flags{};
    u32 fflags{};
    s64 data{};
    void* udata{};
};
static_assert(sizeof(Kevent) == 0x20);

// Matches kernel.c sys_kqueue (362)
SyscallResult SysKqueue(KThread& td);

// Matches kernel.c sys_kqueueex (583)
SyscallResult SysKqueueex(KThread& td, const char* name, s32 flags);

// Matches kernel.c sys_kevent (363)
SyscallResult SysKevent(KThread& td, s32 fd, const Kevent* changelist, s32 nchanges,
                        Kevent* eventlist, s32 nevents, const void* timeout);

// Called on close(fd) for DTYPE_KQUEUE descriptors (matches kernel.c kqueue_close)
KernelError KqueueClose(s32 fd);

// Detaches and drops all fd-backed knotes referencing fd across open kqueues (matches kernel.c knote_fdclose)
void KnoteFdClose(s32 fd);

// Returns true if fd refers to an open kernel kqueue
bool HasKqueue(s32 fd);

// Notifies all kqueues subscribed to EVFILT_DISPLAY for the given event ident
void KqueueNotifyDisplay(u64 ident, u64 event_hint);

} // namespace Core
