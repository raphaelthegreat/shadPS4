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

u32 TurnstileTrywait(std::atomic<u32>* futex);
void TurnstileWait(std::atomic<u32>* futex, u32 token);
void TurnstileCancel(std::atomic<u32>* futex);
void TurnstileUnpend(std::atomic<u32>* futex);

WaitResult MiSwitch(std::atomic<u32>* state, const u64* timeout_ns);
void SetRunnable(std::atomic<u32>* state);

void ForwardSignal(uintptr_t native_handle);

struct GuestContext {
    u64 rax, rbx, rcx, rdx;
    u64 rsi, rdi, rbp, rsp;
    u64 r8, r9, r10, r11;
    u64 r12, r13, r14, r15;
    u64 rip, rflags;
};

[[noreturn]] void RestoreGuestContext(const GuestContext& ctx, const void* fxstate = nullptr);
void FillGuestUcontextFromHost(Ucontext& dst, const void* host_siginfo, void* host_ucontext);
void SyncHostContextFromGuest(const Ucontext& src, void* host_ucontext);

[[noreturn]] void ExitCurrentThread();

} // namespace Core::Platform

extern "C" void SigcodeTrampoline() asm("_SigcodeTrampoline");
