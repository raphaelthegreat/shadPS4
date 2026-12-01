// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <cstddef>
#include <string_view>
#include <tuple>
#include <type_traits>
#include <utility>

#include "common/types.h"
#include "core/memory/dynlib.h"
#include "core/memory/errno.h"
#include "core/memory/time.h"

namespace Core {

struct KThread;
KThread& CurThread();

/// Number of entries in the FreeBSD/PS4 syscall dispatch table (sysent).
constexpr u32 MaxSyscalls = 700;

/// Register and return state exchanged between the Xbyak SYSCALL trampoline and C++ dispatch.
/// Layout is ABI-fixed and verified by static_asserts in cpu_patches.cpp.
struct SyscallFrame {
    u64 num{};              // +0x00: rax (syscall number)
    u64 args[6]{};          // +0x08: rdi, rsi, rdx, r10, r8, r9
    u64 ret0{};             // +0x38: rax on success
    u64 ret1{};             // +0x40: rdx on success (dual-value syscalls)
    u64 guest_rsp{};        // +0x48: guest rsp at SYSCALL (for stack arguments / indirect syscall)
    u64 guest_rip{};        // +0x50: guest rip of SYSCALL instruction
    s32 error{};            // +0x58: 0 = success (CF=0), >0 = POSIX errno (CF=1, rax=error),
                            //        KernelError::JustReturn = leave rax/rdx/CF untouched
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
    u64 pad{};              // +0xB8: padding to 16-byte multiple
};

static_assert(sizeof(SyscallFrame) == 0xC0);
static_assert(offsetof(SyscallFrame, num) == 0x00);
static_assert(offsetof(SyscallFrame, args) == 0x08);
static_assert(offsetof(SyscallFrame, ret0) == 0x38);
static_assert(offsetof(SyscallFrame, ret1) == 0x40);
static_assert(offsetof(SyscallFrame, guest_rsp) == 0x48);
static_assert(offsetof(SyscallFrame, guest_rip) == 0x50);
static_assert(offsetof(SyscallFrame, error) == 0x58);
static_assert(offsetof(SyscallFrame, restore_context) == 0x5C);
static_assert(offsetof(SyscallFrame, guest_next_rip) == 0x60);
static_assert(offsetof(SyscallFrame, rbx) == 0x68);
static_assert(offsetof(SyscallFrame, rbp) == 0x70);
static_assert(offsetof(SyscallFrame, rcx) == 0x78);
static_assert(offsetof(SyscallFrame, r11) == 0x80);
static_assert(offsetof(SyscallFrame, r12) == 0x88);
static_assert(offsetof(SyscallFrame, r13) == 0x90);
static_assert(offsetof(SyscallFrame, r14) == 0x98);
static_assert(offsetof(SyscallFrame, r15) == 0xA0);
static_assert(offsetof(SyscallFrame, rflags) == 0xA8);
static_assert(offsetof(SyscallFrame, xmm_save) == 0xB0);

/// Return type for syscalls that produce a return value (FD, address, byte count, etc.)
/// separately from the FreeBSD error channel.
struct SyscallResult {
    KernelError error{KernelError::Ok};
    u64 ret0{0};
    u64 ret1{0};

    static constexpr SyscallResult Ok(u64 r0 = 0, u64 r1 = 0) noexcept {
        return {KernelError::Ok, r0, r1};
    }

    static constexpr SyscallResult Err(KernelError err) noexcept {
        return {err, 0, 0};
    }
};

using SyscallHandler = void (*)(SyscallFrame&);

struct SyscallEntry {
    std::string_view name{};
    SyscallHandler handler{};
};

namespace Detail {

template <typename T>
T UnpackSyscallArg(const SyscallFrame& frame, size_t index) noexcept {
    u64 raw = 0;
    if (index < 6) {
        raw = frame.args[index];
    } else {
        // FreeBSD amd64 syscall ABI: guest [rsp + 0] is caller return address,
        // additional stack arguments start at [rsp + 8].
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
decltype(auto) InvokeSyscallImpl(SyscallFrame& frame, std::index_sequence<Indices...>) {
    using Traits = SyscallFnTraits<decltype(Fn)>;
    if constexpr (Traits::TakesThread) {
        return Fn(CurThread(),
                  UnpackSyscallArg<std::tuple_element_t<Indices + 1, ArgsTuple>>(frame, Indices)...);
    } else {
        return Fn(UnpackSyscallArg<std::tuple_element_t<Indices, ArgsTuple>>(frame, Indices)...);
    }
}

template <auto Fn>
void WrappedSyscallHandler(SyscallFrame& frame) {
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

/// Registers a raw SyscallFrame handler for syscall number `num`.
void RegisterSyscall(u32 num, std::string_view name, SyscallHandler handler);

/// Registers a typed C++ kernel function (optionally taking `KThread&` as first parameter)
/// as the handler for syscall number `num`.
template <auto Fn>
void RegisterSyscall(u32 num, std::string_view name) {
    RegisterSyscall(num, name, &Detail::WrappedSyscallHandler<Fn>);
}

/// Ensures built-in kernel syscalls are registered in the dispatch table.
void InitializeSyscalls();

/// C ABI entry point called by the patched SYSCALL trampoline.
extern "C" void DispatchSyscall(SyscallFrame* frame);

} // namespace Core
