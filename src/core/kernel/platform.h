// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <atomic>

#include "common/types.h"

namespace Core {
struct TrapFrame;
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

using KernelStackFn = void PS4_SYSV_ABI (*)(void*);

void CallOnKernelStack(void* kstack_base, void* kstack_top, KernelStackFn fn, void* arg);
[[noreturn]] void Iret(const TrapFrame& tf, const void* fxstate = nullptr);
void FillTrapFrameFromHost(TrapFrame& dst, const void* host_siginfo, void* host_ucontext);
void CommitTrapFrame(const TrapFrame& src, void* host_ucontext);

[[noreturn]] void ExitCurrentThread(void* kstack_to_free = nullptr);

} // namespace Core::Platform

extern "C" void Sigcode() asm("_Sigcode");
