// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <atomic>

#include "common/types.h"

namespace Core {
struct Ucontext;
} // namespace Core

namespace Core::Platform {

enum class WaitResult {
    Woken,
    TimedOut,
};

// Cross-process futex wait/wake for contended mutexes (untimed), backing kern_mutex.cpp in place
// of FreeBSD subr_turnstile.c. On Linux uses non-private FUTEX_WAIT/FUTEX_WAKE; on macOS uses
// UL_COMPARE_AND_WAIT_SHARED; on Windows uses a shared NtCreateKeyedEvent handle.
u32 TurnstileTrywait(std::atomic<u32>* futex);
void TurnstileWait(std::atomic<u32>* futex, u32 token);
void TurnstileCancel(std::atomic<u32>* futex);
void TurnstileUnpend(std::atomic<u32>* futex);

// Cross-process single-waiter thread park/unpark with optional relative timeout in nanoseconds,
// backing subr_sleepqueue.cpp in place of FreeBSD mi_switch()/setrunnable().
// `state` must be set to 1 by the waiter before calling MiSwitch; SetRunnable transitions
// 1 -> 0 and wakes the waiter.
WaitResult MiSwitch(std::atomic<u32>* state, const u64* timeout_ns);
void SetRunnable(std::atomic<u32>* state);

// Matches FreeBSD forward_signal(): interrupts a running target thread to deliver pending
// signals (SIGUSR1 via pthread_kill on POSIX; special user APC via NtQueueApcThreadEx on Windows).
void ForwardSignal(uintptr_t native_handle);

struct GuestContext {
    u64 rax, rbx, rcx, rdx;
    u64 rsi, rdi, rbp, rsp;
    u64 r8, r9, r10, r11;
    u64 r12, r13, r14, r15;
    u64 rip, rflags;
};

// Restores full x86-64 GP registers, rflags, rsp, rip, and optional 512-byte FXSAVE area
// without returning (for sys_sigreturn / sys_setcontext / sys_swapcontext).
[[noreturn]] void RestoreGuestContext(const GuestContext& ctx, const void* fxstate = nullptr);

// Host OS signal/context conversion for guest Ucontext delivery and sigreturn.
void FillGuestUcontextFromHost(Ucontext& dst, const void* host_siginfo, void* host_ucontext);
void SyncHostContextFromGuest(const Ucontext& src, void* host_ucontext);

// Terminates the calling host thread (detaching on POSIX).
[[noreturn]] void ExitCurrentThread();

} // namespace Core::Platform
