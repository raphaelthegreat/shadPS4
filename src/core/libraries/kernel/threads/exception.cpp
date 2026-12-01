// SPDX-FileCopyrightText: Copyright 2024-2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include <array>
#include <cstring>
#include <unordered_set>

#include "common/assert.h"
#include "core/libraries/kernel/kernel.h"
#include "core/libraries/kernel/orbis_error.h"
#include "core/libraries/kernel/posix_error.h"
#include "core/libraries/kernel/threads/exception.h"
#include "core/libraries/kernel/threads/pthread.h"
#include "core/libraries/libs.h"
#include "core/memory/dynlib.h"
#include "core/memory/thr.h"
#include "core/memory/syscalls.h"

namespace Libraries::Kernel {

static std::array<OrbisKernelExceptionHandler, 32> sceSigactionCallbacks{};
Sigset g_sigintr{};

s32 PS4_SYSV_ABI posix_sigemptyset(Sigset* s) {
    s->bits[0] = 0;
    s->bits[1] = 0;
    s->bits[2] = 0;
    s->bits[3] = 0;
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI posix_sigfillset(Sigset* s) {
    s->bits[0] = ~0U;
    s->bits[1] = ~0U;
    s->bits[2] = ~0U;
    s->bits[3] = ~0U;
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI posix_sigaddset(Sigset* s, s32 sig) {
    s32 const val = sig - 1;
    if (val < 0 || val >= 0x80) {
        *Libraries::Kernel::__Error() = POSIX_EINVAL;
        return ORBIS_FAIL;
    }
    s->bits[val >> 5] |= 1U << (val & 0x1f);
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI posix_sigdelset(Sigset* s, s32 sig) {
    s32 const val = sig - 1;
    if (val < 0 || val >= 0x80) {
        *Libraries::Kernel::__Error() = POSIX_EINVAL;
        return ORBIS_FAIL;
    }
    s->bits[val >> 5] &= ~(1U << (val & 0x1f));
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI posix_sigismember(Sigset const* s, s32 sig) {
    s32 const val = sig - 1;
    if (val < 0 || val >= 0x80) {
        *Libraries::Kernel::__Error() = POSIX_EINVAL;
        return ORBIS_FAIL;
    }
    return ((s->bits[val >> 5] >> (val & 0x1f)) & 1) != 0;
}

bool PS4_SYSV_ABI posix_sigisemptyset(Sigset* s) {
    return s->bits[0] == 0 && s->bits[1] == 0 && s->bits[2] == 0 && s->bits[3] == 0;
}

// Matches libkernel.c sigaltstack (syscall 53 / 0x35)
s32 PS4_SYSV_ABI posix_sigaltstack(const OrbisKernelExceptionHandlerStack* ss,
                                   OrbisKernelExceptionHandlerStack* old_ss) {
    const Core::KernelError err = Core::SysSigaltstack(Core::CurThread(), ss, old_ss);
    if (err != Core::KernelError::Ok) {
        *__Error() = Core::ToErrno(err);
        return -1;
    }
    return 0;
}

// Matches libkernel.c sigaction (syscall 416 / 0x1a0)
s32 PS4_SYSV_ABI posix_sigaction(s32 sig, Sigaction* act, Sigaction* oact) {
    if (sig == POSIX_SIGTHR || static_cast<u32>(sig - 1) >= 0x80) {
        *__Error() = POSIX_EINVAL;
        return -1;
    }

    Core::SigAction kern_act{};
    Core::SigAction kern_oact{};
    const Core::SigAction* act_ptr = nullptr;
    if (act != nullptr) {
        kern_act.handler = reinterpret_cast<u64>(act->__sigaction_handler.handler);
        kern_act.flags = static_cast<u32>(act->sa_flags);
        kern_act.mask = act->sa_mask;
        kern_act.mask.bits[0] &= ~0x80000000U; // Clear SIGTHR (32)
        act_ptr = &kern_act;
    }

    const Core::KernelError err =
        Core::SysSigaction(Core::CurThread(), sig, act_ptr, oact != nullptr ? &kern_oact : nullptr);
    if (err != Core::KernelError::Ok) {
        *__Error() = Core::ToErrno(err);
        return -1;
    }

    if (oact != nullptr) {
        oact->__sigaction_handler.handler = reinterpret_cast<SigHandler>(kern_oact.handler);
        oact->sa_flags = static_cast<int>(kern_oact.flags);
        oact->sa_mask = kern_oact.mask;
    }
    return 0;
}

// Matches libkernel.c sigprocmask (syscall 340 / 0x154)
s32 PS4_SYSV_ABI posix_sigprocmask(s32 how, const Sigset* set, Sigset* oset) {
    Sigset filtered{};
    const Sigset* set_ptr = set;
    if (how != POSIX_SIG_UNBLOCK && set != nullptr) {
        filtered = *set;
        filtered.bits[0] &= ~0x80000000U; // Clear SIGTHR (32)
        set_ptr = &filtered;
    }

    const Core::KernelError err = Core::InvokeHleSyscall(
        [&] { return Core::SysSigprocmask(Core::CurThread(), how, set_ptr, oset); });
    if (err != Core::KernelError::Ok) {
        *__Error() = Core::ToErrno(err);
        return -1;
    }
    return 0;
}

// Matches libkernel.c pthread_sigmask
s32 PS4_SYSV_ABI posix_pthread_sigmask(s32 how, const Sigset* set, Sigset* oset) {
    if (posix_sigprocmask(how, set, oset) == 0) {
        return 0;
    }
    return *__Error();
}

// Matches libkernel.c sigpending (syscall 343 / 0x157)
s32 PS4_SYSV_ABI posix_sigpending(Sigset* set) {
    const Core::KernelError err = Core::SysSigpending(Core::CurThread(), set);
    if (err != Core::KernelError::Ok) {
        *__Error() = Core::ToErrno(err);
        return -1;
    }
    return 0;
}

// Matches libkernel.c sigsuspend (syscall 341 / 0x155)
s32 PS4_SYSV_ABI posix_sigsuspend(const Sigset* sigmask) {
    if (sigmask == nullptr) {
        *__Error() = POSIX_EFAULT;
        return -1;
    }
    Sigset filtered = *sigmask;
    filtered.bits[0] &= ~0x80000000U; // Clear SIGTHR (32)
    const Core::KernelError err =
        Core::InvokeHleSyscall([&] { return Core::SysSigsuspend(Core::CurThread(), &filtered); });
    if (err != Core::KernelError::Ok) {
        *__Error() = Core::ToErrno(err);
        return -1;
    }
    return 0;
}

// Matches libkernel.c sigwait (syscall 429 / 0x1ad)
s32 PS4_SYSV_ABI posix_sigwait(const Sigset* set, s32* sig) {
    if (set == nullptr || sig == nullptr) {
        return POSIX_EINVAL;
    }
    const Core::SyscallResult res =
        Core::InvokeHleSyscall([&] { return Core::SysSigwait(Core::CurThread(), set, sig); });
    if (res.error != Core::KernelError::Ok) {
        return Core::ToErrno(res.error);
    }
    return static_cast<s32>(res.ret0);
}

// Matches libkernel.c signal
SigHandler PS4_SYSV_ABI posix_signal(s32 sig, SigHandler func) {
    Sigaction act{};
    act.__sigaction_handler.handler = func;
    posix_sigemptyset(&act.sa_mask);
    act.sa_flags = 0;
    if (posix_sigismember(&g_sigintr, sig) == 0) {
        act.sa_flags |= POSIX_SA_RESTART;
    }
    Sigaction oact{};
    s32 const result = posix_sigaction(sig, &act, &oact);
    if (result >= ORBIS_OK) {
        return oact.__sigaction_handler.handler;
    }
    return reinterpret_cast<SigHandler>(-1);
}

// Matches libkernel.c pthread_kill (syscall 433 / 0x1b1 sys_thr_kill)
s32 PS4_SYSV_ABI posix_pthread_kill(PthreadT thread, s32 sig) {
    if (static_cast<u32>(sig) > 0x80) {
        return POSIX_EINVAL;
    }
    if (thread == nullptr) {
        return POSIX_ESRCH;
    }
    const s32 tid = thread->tid.load(std::memory_order_acquire);
    if (tid == TidTerminated) {
        return POSIX_ESRCH;
    }
    if (sig == 0) {
        return 0;
    }
    LOG_INFO(Lib_Kernel, "Raising signal {} on thread '{}' (tid={})", sig, thread->name, tid);
    const Core::KernelError err =
        Core::InvokeHleSyscall([&] { return Core::SysThrKill(Core::CurThread(), tid, sig); });
    if (err != Core::KernelError::Ok) {
        return Core::ToErrno(err);
    }
    return 0;
}

// Matches libkernel.c raise (syscall 433 / 0x1b1 sys_thr_kill on self)
s32 PS4_SYSV_ABI posix_raise(s32 sig) {
    s64 self_tid = 0;
    Core::SysThrSelf(Core::CurThread(), &self_tid);
    const Core::KernelError err =
        Core::InvokeHleSyscall([&] { return Core::SysThrKill(Core::CurThread(), self_tid, sig); });
    if (err != Core::KernelError::Ok) {
        *__Error() = Core::ToErrno(err);
        return -1;
    }
    return 0;
}

// Matches libkernel.c FUN_01021460 (exception handler trampoline)
void PS4_SYSV_ABI sceCallbackHandler(int sig, Siginfo* info, Ucontext* context) {
    (void)info;
    const u32 idx = static_cast<u32>(sig - 1);
    if (idx >= sceSigactionCallbacks.size()) {
        return;
    }
    auto const cb = sceSigactionCallbacks[idx];
    if (!cb) {
        return;
    }
    cb(sig, context);
}

static const std::unordered_set<s32> orbis_allowed_signals{
    POSIX_SIGHUP, POSIX_SIGILL, POSIX_SIGFPE, POSIX_SIGBUS, POSIX_SIGSEGV, POSIX_SIGUSR1,
};

// Matches libkernel.c sceKernelInstallExceptionHandler / FUN_010211e0
s32 PS4_SYSV_ABI sceKernelInstallExceptionHandler(s32 signum, OrbisKernelExceptionHandler handler) {
    const u32 idx = static_cast<u32>(signum - 1);
    if (idx >= sceSigactionCallbacks.size() || !orbis_allowed_signals.contains(signum)) {
        return ORBIS_KERNEL_ERROR_EINVAL;
    }
    if (sceSigactionCallbacks[idx] != nullptr) {
        return ORBIS_KERNEL_ERROR_EAGAIN;
    }
    sceSigactionCallbacks[idx] = handler;
    LOG_INFO(Lib_Kernel, "Installing signal handler for {}", signum);
    Sigaction act{};
    act.sa_flags = POSIX_SA_SIGINFO | POSIX_SA_RESTART;
    act.__sigaction_handler.sigaction = &sceCallbackHandler;
    posix_sigemptyset(&act.sa_mask);
    s32 const ret = posix_sigaction(signum, &act, nullptr);
    if (ret < 0) {
        sceSigactionCallbacks[idx] = nullptr;
        LOG_ERROR(Lib_Kernel, "Failed to add handler for signal {}: {}", signum,
                  strerror(*__Error()));
        return ErrnoToSceKernelError(*__Error());
    }
    return ORBIS_OK;
}

// Matches libkernel.c sceKernelRemoveExceptionHandler
s32 PS4_SYSV_ABI sceKernelRemoveExceptionHandler(s32 signum) {
    const u32 idx = static_cast<u32>(signum - 1);
    if (idx >= sceSigactionCallbacks.size() || !orbis_allowed_signals.contains(signum) ||
        sceSigactionCallbacks[idx] == nullptr) {
        return ORBIS_KERNEL_ERROR_EINVAL;
    }
    sceSigactionCallbacks[idx] = nullptr;
    Sigaction act{};
    act.__sigaction_handler.handler = reinterpret_cast<SigHandler>(POSIX_SIG_DFL);
    act.sa_flags = POSIX_SA_RESETHAND;
    posix_sigemptyset(&act.sa_mask);
    s32 const ret = posix_sigaction(signum, &act, nullptr);
    if (ret < 0) {
        LOG_ERROR(Lib_Kernel, "Failed to remove handler for signal {}: {}", signum,
                  strerror(*__Error()));
        return ErrnoToSceKernelError(*__Error());
    }
    return ORBIS_OK;
}

// Matches libkernel.c sceKernelRaiseException
s32 PS4_SYSV_ABI sceKernelRaiseException(PthreadT thread, s32 signum) {
    if (signum != POSIX_SIGUSR1) {
        return ORBIS_KERNEL_ERROR_EINVAL;
    }
    s32 const ret = posix_pthread_kill(thread, POSIX_SIGUSR1);
    if (ret != 0) {
        return ErrnoToSceKernelError(ret);
    }
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceKernelDebugRaiseException(u32 error, s64 unk) {
    if (unk != 0) {
        return ORBIS_KERNEL_ERROR_EINVAL;
    }
    UNREACHABLE_MSG("error {:#x}", error);
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceKernelDebugRaiseExceptionOnReleaseMode(u32 error, s64 unk) {
    if (unk != 0) {
        return ORBIS_KERNEL_ERROR_EINVAL;
    }
    UNREACHABLE_MSG("error {:#x}", error);
    return ORBIS_OK;
}

void RegisterException(HleModuleDefinition& module) {
    module.AddExports("libkernel", 1, "libkernel", Hle::Export::Obj<&g_sigintr, "nQVWJEGHObc">,
                      Hle::Export::Func<&sceKernelDebugRaiseException, "OMDRKKAZ8I4">,
                      Hle::Export::Func<&sceKernelDebugRaiseExceptionOnReleaseMode, "zE-wXIZjLoM">,
                      Hle::Export::Func<&sceKernelInstallExceptionHandler, "WkwEd3N7w0Y">,
                      Hle::Export::Func<&sceKernelRemoveExceptionHandler, "Qhv5ARAoOEc">,
                      Hle::Export::Func<&posix_sigaction, "KiJEPEWRyUY">,
                      Hle::Export::Func<&posix_signal, "VADc3MNQ3cM">,
                      Hle::Export::Func<&posix_sigemptyset, "+F7C-hdk7+E">,
                      Hle::Export::Func<&posix_sigfillset, "VkTAsrZDcJ0">,
                      Hle::Export::Func<&posix_sigaddset, "JUimFtKe0Kc">,
                      Hle::Export::Func<&posix_sigdelset, "Nd-u09VFSCA">,
                      Hle::Export::Func<&posix_sigismember, "JnNl8Xr-z4Y">,
                      Hle::Export::Func<&posix_sigprocmask, "aPcyptbOiZs">,
                      Hle::Export::Func<&posix_pthread_kill, "yH-uQW3LbX0">,
                      Hle::Export::Func<&posix_sigaltstack, "sHziAegVp74">,
                      Hle::Export::Func<&posix_pthread_sigmask, "JZKw5+Wrnaw">,
                      Hle::Export::Func<&posix_sigsuspend, "KZ-4qlqlpmo">,
                      Hle::Export::Func<&posix_sigwait, "mrbHXqK8wkg">,
                      Hle::Export::Func<&posix_sigpending, "hpoDTzy9Yy0">,
                      Hle::Export::Func<&posix_raise, "0t0-MxQNwK4">);

    module.AddExports("libkernel_unity", 1, "libkernel",
                      Hle::Export::Func<&sceKernelRaiseException, "il03nluKfMk">,
                      Hle::Export::Func<&sceKernelInstallExceptionHandler, "WkwEd3N7w0Y">,
                      Hle::Export::Func<&sceKernelRemoveExceptionHandler, "Qhv5ARAoOEc">);

    module.AddExports("libkernel_psmkit", 1, "libkernel",
                      Hle::Export::Func<&posix_sigaction, "KiJEPEWRyUY">,
                      Hle::Export::Func<&posix_signal, "VADc3MNQ3cM">,
                      Hle::Export::Func<&posix_sigemptyset, "+F7C-hdk7+E">,
                      Hle::Export::Func<&posix_sigfillset, "VkTAsrZDcJ0">,
                      Hle::Export::Func<&posix_sigaddset, "JUimFtKe0Kc">,
                      Hle::Export::Func<&posix_sigdelset, "Nd-u09VFSCA">,
                      Hle::Export::Func<&posix_sigismember, "JnNl8Xr-z4Y">,
                      Hle::Export::Func<&posix_sigprocmask, "aPcyptbOiZs">,
                      Hle::Export::Func<&posix_pthread_kill, "yH-uQW3LbX0">,
                      Hle::Export::Func<&posix_sigaltstack, "sHziAegVp74">);

    module.AddExports("libScePosix", 1, "libkernel",
                      Hle::Export::Func<&posix_sigaction, "KiJEPEWRyUY">,
                      Hle::Export::Func<&posix_signal, "VADc3MNQ3cM">,
                      Hle::Export::Func<&posix_sigemptyset, "+F7C-hdk7+E">,
                      Hle::Export::Func<&posix_sigfillset, "VkTAsrZDcJ0">,
                      Hle::Export::Func<&posix_sigaddset, "JUimFtKe0Kc">,
                      Hle::Export::Func<&posix_sigdelset, "Nd-u09VFSCA">,
                      Hle::Export::Func<&posix_sigismember, "JnNl8Xr-z4Y">,
                      Hle::Export::Func<&posix_sigprocmask, "aPcyptbOiZs">,
                      Hle::Export::Func<&posix_pthread_kill, "yH-uQW3LbX0">,
                      Hle::Export::Func<&posix_sigaltstack, "sHziAegVp74">,
                      Hle::Export::Func<&posix_pthread_sigmask, "JZKw5+Wrnaw">,
                      Hle::Export::Func<&posix_sigpending, "hpoDTzy9Yy0">,
                      Hle::Export::Func<&posix_raise, "0t0-MxQNwK4">);
}

} // namespace Libraries::Kernel
