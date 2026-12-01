// SPDX-FileCopyrightText: Copyright 2024-2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include "common/types.h"
#include "core/memory/thr.h"
#include "exception_codes.h"

namespace Libraries {
struct HleModuleDefinition;
}

namespace Libraries::Kernel {

using OrbisKernelExceptionHandler = PS4_SYSV_ABI void (*)(int, void*);
using OrbisKernelExceptionHandlerStack = Core::StackT;

using Mcontext = Core::Mcontext;
using ExStack = Core::StackT;
using Sigset = Core::SigSet;
using Sigval = Core::Sigval;
using Siginfo = Core::Siginfo;
using Ucontext = Core::Ucontext;

using SigHandler = void PS4_SYSV_ABI (*)(int);

struct Sigaction {
    union {
        void PS4_SYSV_ABI (*handler)(int);
        void PS4_SYSV_ABI (*sigaction)(int, struct Core::Siginfo*, Core::Ucontext*);
    } __sigaction_handler;
    int sa_flags;
    Sigset sa_mask;
};
static_assert(sizeof(Sigaction) == sizeof(Core::SigAction));

s32 PS4_SYSV_ABI posix_sigemptyset(Sigset* s);
s32 PS4_SYSV_ABI posix_sigfillset(Sigset* s);
s32 PS4_SYSV_ABI posix_sigaddset(Sigset* s, s32 sig);
s32 PS4_SYSV_ABI posix_sigdelset(Sigset* s, s32 sig);
s32 PS4_SYSV_ABI posix_sigismember(Sigset const* s, s32 sig);
bool PS4_SYSV_ABI posix_sigisemptyset(Sigset* s);

void RegisterException(HleModuleDefinition& module);

} // namespace Libraries::Kernel
