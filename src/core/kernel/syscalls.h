// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <cstddef>
#include <string_view>
#include <tuple>
#include <type_traits>
#include <utility>

#include "common/types.h"
#include "core/kernel/errno.h"
#include "core/kernel/time.h"

namespace Core {

struct KThread;
KThread& CurThread();

constexpr u32 MaxSyscalls = 700;

struct TrapFrame {
    u64 num{};              // +0x00: rax (syscall number)
    u64 args[6]{};          // +0x08: rdi, rsi, rdx, r10, r8, r9
    u64 ret0{};             // +0x38: rax on success
    u64 ret1{};             // +0x40: rdx on success (dual-value syscalls)
    u64 guest_rsp{};        // +0x48: guest rsp at SYSCALL (stack arguments / indirect syscall)
    u64 guest_rip{};        // +0x50: guest rip of SYSCALL instruction
    s32 error{};            // +0x58: 0 = success (CF=0), >0 = POSIX errno (CF=1, rax=error),
    u32 restore_context{};  // +0x5C: non-zero when set_mcontext replaced full guest context
    u64 guest_next_rip{};   // +0x60: continuation rip after SYSCALL trampoline (tf_rip)
    u64 rbx{};              // +0x68: guest rbx
    u64 rbp{};              // +0x70: guest rbp
    u64 rcx{};              // +0x78: guest rcx
    u64 r11{};              // +0x80: guest r11
    u64 r12{};              // +0x88: guest r12
    u64 r13{};              // +0x90: guest r13
    u64 r14{};              // +0x98: guest r14
    u64 r15{};              // +0xA0: guest r15
    u64 rflags{};           // +0xA8: guest rflags
    const void* xmm_save{}; // +0xB0: pointer to 16x16 saved guest XMM registers on thunk stack
    u64 tf_addr{};          // +0xB8: faulting address for traps (0 for syscalls)
};

static_assert(sizeof(TrapFrame) == 0xC0);
static_assert(offsetof(TrapFrame, num) == 0x00);
static_assert(offsetof(TrapFrame, args) == 0x08);
static_assert(offsetof(TrapFrame, ret0) == 0x38);
static_assert(offsetof(TrapFrame, ret1) == 0x40);
static_assert(offsetof(TrapFrame, guest_rsp) == 0x48);
static_assert(offsetof(TrapFrame, guest_rip) == 0x50);
static_assert(offsetof(TrapFrame, error) == 0x58);
static_assert(offsetof(TrapFrame, restore_context) == 0x5C);
static_assert(offsetof(TrapFrame, guest_next_rip) == 0x60);
static_assert(offsetof(TrapFrame, rbx) == 0x68);
static_assert(offsetof(TrapFrame, rbp) == 0x70);
static_assert(offsetof(TrapFrame, rcx) == 0x78);
static_assert(offsetof(TrapFrame, r11) == 0x80);
static_assert(offsetof(TrapFrame, r12) == 0x88);
static_assert(offsetof(TrapFrame, r13) == 0x90);
static_assert(offsetof(TrapFrame, r14) == 0x98);
static_assert(offsetof(TrapFrame, r15) == 0xA0);
static_assert(offsetof(TrapFrame, rflags) == 0xA8);
static_assert(offsetof(TrapFrame, xmm_save) == 0xB0);

using SyscallHandler = void (*)(TrapFrame&);

struct SyscallEntry {
    std::string_view name{};
    SyscallHandler handler{};
};

namespace Detail {

template <typename T>
T UnpackSyscallArg(const TrapFrame& frame, size_t index) noexcept {
    u64 raw = 0;
    if (index < 6) {
        raw = frame.args[index];
    } else {
        // FreeBSD amd64 syscall ABI: additional stack arguments start at [rsp + 8].
        const auto* stack_args = reinterpret_cast<const u64*>(frame.guest_rsp);
        raw = stack_args[1 + (index - 6)];
    }

    if constexpr (std::is_pointer_v<T>) {
        return reinterpret_cast<T>(raw);
    } else if constexpr (std::is_enum_v<T>) {
        return static_cast<T>(static_cast<std::underlying_type_t<T>>(raw));
    } else {
        return static_cast<T>(raw);
    }
}

template <typename FnType>
struct SyscallFnTraits;

template <typename Ret, typename... Args>
struct SyscallFnTraits<Ret (*)(Args...)> {
    using ReturnType = Ret;
    using ArgsTuple = std::tuple<Args...>;
    static constexpr bool TakesThread =
        sizeof...(Args) > 0 && std::is_same_v<std::tuple_element_t<0, ArgsTuple>, KThread&>;
};

template <typename Ret, typename... Args>
struct SyscallFnTraits<Ret(Args...)> : SyscallFnTraits<Ret (*)(Args...)> {};

template <auto Fn, typename ArgsTuple, size_t... Indices>
decltype(auto) InvokeSyscallImpl(TrapFrame& frame, std::index_sequence<Indices...>) {
    using Traits = SyscallFnTraits<decltype(Fn)>;
    if constexpr (Traits::TakesThread) {
        return Fn(CurThread(), UnpackSyscallArg<std::tuple_element_t<Indices + 1, ArgsTuple>>(
                                   frame, Indices)...);
    } else {
        return Fn(UnpackSyscallArg<std::tuple_element_t<Indices, ArgsTuple>>(frame, Indices)...);
    }
}

template <auto Fn>
void WrappedSyscallHandler(TrapFrame& frame) {
    using Traits = SyscallFnTraits<decltype(Fn)>;
    using ArgsTuple = typename Traits::ArgsTuple;
    using Ret = typename Traits::ReturnType;
    constexpr size_t GuestArgCount = std::tuple_size_v<ArgsTuple> - (Traits::TakesThread ? 1 : 0);

    if constexpr (std::is_void_v<Ret>) {
        InvokeSyscallImpl<Fn, ArgsTuple>(frame, std::make_index_sequence<GuestArgCount>{});
        frame.error = 0;
        frame.ret0 = 0;
    } else if constexpr (std::is_same_v<Ret, SyscallResult>) {
        const SyscallResult result =
            InvokeSyscallImpl<Fn, ArgsTuple>(frame, std::make_index_sequence<GuestArgCount>{});
        frame.error = ToErrno(result.error);
        frame.ret0 = result.ret0;
        frame.ret1 = result.ret1;
    } else if constexpr (std::is_same_v<Ret, KernelError>) {
        const KernelError err =
            InvokeSyscallImpl<Fn, ArgsTuple>(frame, std::make_index_sequence<GuestArgCount>{});
        frame.error = ToErrno(err);
        frame.ret0 = 0;
    } else {
        static_assert(std::is_same_v<Ret, KernelError>,
                      "Syscall handler must return void, KernelError, or SyscallResult");
    }
}

} // namespace Detail

void RegisterSyscall(u32 num, std::string_view name, SyscallHandler handler);

template <auto Fn>
void RegisterSyscall(u32 num, std::string_view name) {
    RegisterSyscall(num, name, &Detail::WrappedSyscallHandler<Fn>);
}

void InitializeSyscalls();

// Byte length of `lea rsp, [rsp-128]; call thunk; lea rsp, [rsp+128]` in EmitSyscallWindow.
constexpr size_t SyscallRestartRewindBytes = 18;

extern "C" void FastSyscall(TrapFrame* frame);

} // namespace Core
