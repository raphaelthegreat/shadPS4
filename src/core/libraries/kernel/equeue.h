// SPDX-FileCopyrightText: Copyright 2024-2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include "common/types.h"

namespace Libraries {
struct HleModuleDefinition;
}

namespace Libraries::Kernel {

struct OrbisKernelTimespec;

struct OrbisKernelBintime {
    s64 sec;
    s64 frac;
};

using OrbisKernelUseconds = u32;
using OrbisKernelEqueue = s64;

struct OrbisKernelEvent {
    enum Filter : s16 {
        None = 0,
        Read = -1,
        Write = -2,
        Aio = -3,
        Vnode = -4,
        Proc = -5,
        Signal = -6,
        Timer = -7,
        Fs = -9,
        Lio = -10,
        User = -11,
        Polling = -12,
        VideoOut = -13,
        GraphicsCore = -14,
        HrTimer = -15,
    };

    enum Flags : u16 {
        Add = 1u,
        Delete = 2u,
        Enable = 4u,
        Disable = 8u,
        OneShot = 0x10u,
        Clear = 0x20u,
        Receipt = 0x40u,
        Dispatch = 0x80u,
        Flag1 = 0x2000u,
        Error = 0x4000u,
        Eof = 0x8000u,
        System = 0xf000u,
    };

    u64 ident = 0;                /* identifier for this event */
    Filter filter = Filter::None; /* filter for event */
    u16 flags = 0;
    u32 fflags = 0;
    u64 data = 0;
    void* udata = nullptr; /* opaque user data identifier */
};
static_assert(sizeof(OrbisKernelEvent) == 0x20);

s32 PS4_SYSV_ABI posix_kqueue();
s32 PS4_SYSV_ABI posix_kevent(s32 kq, const OrbisKernelEvent* changelist, s32 nchanges,
                              OrbisKernelEvent* eventlist, s32 nevents,
                              const OrbisKernelTimespec* timeout);
u64 PS4_SYSV_ABI sceKernelGetEventData(const OrbisKernelEvent* ev);

void RegisterEventQueue(HleModuleDefinition& module);

} // namespace Libraries::Kernel
