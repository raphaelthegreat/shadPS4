// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include "core/kernel/platform.h"

#include <cerrno>
#include <climits>
#include <cstring>

#include "common/arch.h"
#include "core/kernel/thr.h"

#if defined(__linux__)
#include <ctime>
#include <linux/futex.h>
#include <pthread.h>
#include <signal.h>
#include <sys/syscall.h>
#include <sys/ucontext.h>
#include <unistd.h>
#elif defined(__APPLE__)
#include <chrono>
#include <cstdint>
#include <pthread.h>
#include <signal.h>
#include <sys/errno.h>
#include <sys/ucontext.h>
extern "C" int __ulock_wait2(uint32_t operation, void* addr, uint64_t value, uint64_t timeout_ns,
                             uint64_t value2);
extern "C" int __ulock_wake(uint32_t operation, void* addr, uint64_t wake_value);
#elif defined(_WIN32)
#include <windows.h>
#else
#include <pthread.h>
#include <signal.h>
#include <sys/ucontext.h>
#endif

namespace Core::Platform {

namespace {

// Match FreeBSD tvtohz() INT_MAX-tick cap (~24.8 days at 1000 Hz) per host wait slice;
// longer timeouts re-arm in a loop so no duration is truncated and host time types never overflow.
constexpr u64 MaxWaitSliceNs = 0x7fffffffULL * 1'000'000ULL;

} // namespace

#if defined(__linux__)

namespace {

long FutexSyscall(std::atomic<u32>* addr, int op, u32 val, const timespec* timeout, u32 val3) {
    return syscall(SYS_futex, reinterpret_cast<u32*>(addr), op, val, timeout, nullptr, val3);
}

timespec MakeMonotonicDeadline(u64 timeout_ns) {
    timespec ts{};
    clock_gettime(CLOCK_MONOTONIC, &ts);
    const u64 sec = timeout_ns / 1'000'000'000ULL;
    const u64 nsec = timeout_ns % 1'000'000'000ULL;
    ts.tv_sec += static_cast<time_t>(sec);
    ts.tv_nsec += static_cast<long>(nsec);
    if (ts.tv_nsec >= 1'000'000'000L) {
        ts.tv_sec += 1;
        ts.tv_nsec -= 1'000'000'000L;
    }
    return ts;
}

} // namespace

u32 TurnstileTrywait(std::atomic<u32>* futex) {
    return futex->load(std::memory_order_acquire);
}

void TurnstileWait(std::atomic<u32>* futex, u32 token) {
    while (futex->load(std::memory_order_acquire) == token) {
        if (FutexSyscall(futex, FUTEX_WAIT, token, nullptr, 0) == 0) {
            return;
        }
        if (errno != EINTR) {
            return;
        }
    }
}

void TurnstileCancel(std::atomic<u32>*) {}

void TurnstileUnpend(std::atomic<u32>* futex) {
    futex->fetch_add(1, std::memory_order_release);
    FutexSyscall(futex, FUTEX_WAKE, INT_MAX, nullptr, 0);
}

WaitResult MiSwitch(std::atomic<u32>* state, const u64* timeout_ns) {
    if (timeout_ns == nullptr) {
        while (state->load(std::memory_order_acquire) == 1) {
            FutexSyscall(state, FUTEX_WAIT, 1, nullptr, 0);
        }
        return WaitResult::Woken;
    }

    u64 remaining = *timeout_ns;
    while (state->load(std::memory_order_acquire) == 1) {
        const u64 slice = remaining > MaxWaitSliceNs ? MaxWaitSliceNs : remaining;
        const timespec deadline = MakeMonotonicDeadline(slice);
        while (state->load(std::memory_order_acquire) == 1) {
            const long rc =
                FutexSyscall(state, FUTEX_WAIT_BITSET, 1, &deadline, FUTEX_BITSET_MATCH_ANY);
            if (rc != 0 && errno == ETIMEDOUT) {
                break;
            }
        }
        if (state->load(std::memory_order_acquire) != 1) {
            return WaitResult::Woken;
        }
        remaining -= slice;
        if (remaining == 0) {
            return WaitResult::TimedOut;
        }
    }
    return WaitResult::Woken;
}

void SetRunnable(std::atomic<u32>* state) {
    u32 expected = 1;
    if (state->compare_exchange_strong(expected, 0, std::memory_order_release,
                                       std::memory_order_relaxed)) {
        FutexSyscall(state, FUTEX_WAKE, 1, nullptr, 0);
    }
}

void ForwardSignal(uintptr_t native_handle) {
    if (native_handle != 0) {
        pthread_kill(reinterpret_cast<pthread_t>(native_handle), SIGUSR1);
    }
}

#elif defined(__APPLE__)

namespace {

constexpr uint32_t UlCompareAndWaitShared = 3;
constexpr uint32_t UlfWakeAll = 0x00000100;
constexpr uint32_t UlfNoErrno = 0x01000000;

} // namespace

u32 TurnstileTrywait(std::atomic<u32>* futex) {
    return futex->load(std::memory_order_acquire);
}

void TurnstileWait(std::atomic<u32>* futex, u32 token) {
    while (futex->load(std::memory_order_acquire) == token) {
        const int rc = __ulock_wait2(UlCompareAndWaitShared | UlfNoErrno,
                                     reinterpret_cast<void*>(futex), token, 0, 0);
        if (rc >= 0 || rc != -EINTR) {
            return;
        }
    }
}

void TurnstileCancel(std::atomic<u32>*) {}

void TurnstileUnpend(std::atomic<u32>* futex) {
    futex->fetch_add(1, std::memory_order_release);
    __ulock_wake(UlCompareAndWaitShared | UlfWakeAll | UlfNoErrno, reinterpret_cast<void*>(futex),
                 0);
}

WaitResult MiSwitch(std::atomic<u32>* state, const u64* timeout_ns) {
    if (timeout_ns == nullptr) {
        while (state->load(std::memory_order_acquire) == 1) {
            __ulock_wait2(UlCompareAndWaitShared | UlfNoErrno, reinterpret_cast<void*>(state), 1, 0,
                          0);
        }
        return WaitResult::Woken;
    }

    if (*timeout_ns == 0) {
        return state->load(std::memory_order_acquire) == 0 ? WaitResult::Woken
                                                           : WaitResult::TimedOut;
    }

    using Clock = std::chrono::steady_clock;
    u64 remaining = *timeout_ns;
    while (state->load(std::memory_order_acquire) == 1) {
        const u64 slice = remaining > MaxWaitSliceNs ? MaxWaitSliceNs : remaining;
        const auto deadline = Clock::now() + std::chrono::nanoseconds(slice);
        while (state->load(std::memory_order_acquire) == 1) {
            const auto now = Clock::now();
            if (now >= deadline) {
                break;
            }
            const u64 rem_ns = static_cast<u64>(
                std::chrono::duration_cast<std::chrono::nanoseconds>(deadline - now).count());
            const int rc = __ulock_wait2(UlCompareAndWaitShared | UlfNoErrno,
                                         reinterpret_cast<void*>(state), 1, rem_ns, 0);
            if (rc == -ETIMEDOUT) {
                break;
            }
        }
        if (state->load(std::memory_order_acquire) != 1) {
            return WaitResult::Woken;
        }
        remaining -= slice;
        if (remaining == 0) {
            return WaitResult::TimedOut;
        }
    }
    return WaitResult::Woken;
}

void SetRunnable(std::atomic<u32>* state) {
    u32 expected = 1;
    if (state->compare_exchange_strong(expected, 0, std::memory_order_release,
                                       std::memory_order_relaxed)) {
        __ulock_wake(UlCompareAndWaitShared | UlfNoErrno, reinterpret_cast<void*>(state), 0);
    }
}

void ForwardSignal(uintptr_t native_handle) {
    if (native_handle != 0) {
        pthread_kill(reinterpret_cast<pthread_t>(native_handle), SIGUSR1);
    }
}

#elif defined(_WIN32)

namespace {

using NTSTATUS = LONG;
constexpr NTSTATUS StatusSuccess = 0x00000000L;
constexpr NTSTATUS StatusTimeout = 0x00000102L;

using NtCreateKeyedEventFn = NTSTATUS(NTAPI*)(PHANDLE, ACCESS_MASK, PVOID, ULONG);
using NtWaitForKeyedEventFn = NTSTATUS(NTAPI*)(HANDLE, PVOID, BOOLEAN, PLARGE_INTEGER);
using NtReleaseKeyedEventFn = NTSTATUS(NTAPI*)(HANDLE, PVOID, BOOLEAN, PLARGE_INTEGER);

struct KeyedEventApi {
    HANDLE handle{};
    NtWaitForKeyedEventFn wait{};
    NtReleaseKeyedEventFn release{};

    KeyedEventApi() {
        HMODULE ntdll = GetModuleHandleW(L"ntdll.dll");
        auto create =
            reinterpret_cast<NtCreateKeyedEventFn>(GetProcAddress(ntdll, "NtCreateKeyedEvent"));
        wait =
            reinterpret_cast<NtWaitForKeyedEventFn>(GetProcAddress(ntdll, "NtWaitForKeyedEvent"));
        release =
            reinterpret_cast<NtReleaseKeyedEventFn>(GetProcAddress(ntdll, "NtReleaseKeyedEvent"));
        if (create != nullptr) {
            create(&handle, GENERIC_READ | GENERIC_WRITE, nullptr, 0);
        }
    }
};

KeyedEventApi& GetKeyedEvent() {
    static KeyedEventApi api;
    return api;
}

// Key must be even-aligned for NtWaitForKeyedEvent; std::atomic<u32> is 4-byte aligned.
PVOID AddrToKey(std::atomic<u32>* addr) {
    return reinterpret_cast<PVOID>(addr);
}

} // namespace

u32 TurnstileTrywait(std::atomic<u32>* futex) {
    return futex->fetch_add(1, std::memory_order_acq_rel);
}

void TurnstileWait(std::atomic<u32>* futex, u32) {
    auto& api = GetKeyedEvent();
    api.wait(api.handle, AddrToKey(futex), FALSE, nullptr);
}

void TurnstileCancel(std::atomic<u32>* futex) {
    u32 count = futex->load(std::memory_order_acquire);
    while (count > 0) {
        if (futex->compare_exchange_weak(count, count - 1, std::memory_order_acq_rel,
                                         std::memory_order_acquire)) {
            return;
        }
    }
    // Unlocker already consumed our waiter count in TurnstileUnpend; complete the rendezvous.
    auto& api = GetKeyedEvent();
    api.wait(api.handle, AddrToKey(futex), FALSE, nullptr);
}

void TurnstileUnpend(std::atomic<u32>* futex) {
    const u32 waiters = futex->exchange(0, std::memory_order_acq_rel);
    auto& api = GetKeyedEvent();
    for (u32 i = 0; i < waiters; ++i) {
        api.release(api.handle, AddrToKey(futex), FALSE, nullptr);
    }
}

WaitResult MiSwitch(std::atomic<u32>* state, const u64* timeout_ns) {
    auto& api = GetKeyedEvent();
    if (timeout_ns == nullptr) {
        api.wait(api.handle, AddrToKey(state), FALSE, nullptr);
        return WaitResult::Woken;
    }

    u64 remaining = *timeout_ns;
    for (;;) {
        const u64 slice = remaining > MaxWaitSliceNs ? MaxWaitSliceNs : remaining;
        LARGE_INTEGER li{};
        // Negative value = relative timeout in 100ns intervals.
        li.QuadPart = -static_cast<LONGLONG>((slice + 99ULL) / 100ULL);

        const NTSTATUS st = api.wait(api.handle, AddrToKey(state), FALSE, &li);
        if (st != StatusTimeout) {
            return WaitResult::Woken;
        }
        remaining -= slice;
        if (remaining == 0) {
            u32 expected = 1;
            if (state->compare_exchange_strong(expected, 0, std::memory_order_acq_rel,
                                               std::memory_order_acquire)) {
                return WaitResult::TimedOut;
            }
            api.wait(api.handle, AddrToKey(state), FALSE, nullptr);
            return WaitResult::Woken;
        }
    }
}

void SetRunnable(std::atomic<u32>* state) {
    u32 expected = 1;
    if (state->compare_exchange_strong(expected, 0, std::memory_order_release,
                                       std::memory_order_relaxed)) {
        auto& api = GetKeyedEvent();
        api.release(api.handle, AddrToKey(state), FALSE, nullptr);
    }
}

namespace {

constexpr ULONG QueueUserApcFlagsSpecialUserApc = 1;
using PpsApcRoutine = void(NTAPI*)(PVOID, PVOID, PVOID, PCONTEXT);
using NtQueueApcThreadExFn = NTSTATUS(NTAPI*)(HANDLE, HANDLE, PpsApcRoutine, PVOID, PVOID, PVOID);

void NTAPI ForwardSignalApc(PVOID, PVOID, PVOID, PCONTEXT ctx) {
    Core::AstInterrupt(nullptr, ctx);
}

} // namespace

void ForwardSignal(uintptr_t native_handle) {
    if (native_handle == 0) {
        return;
    }
    static auto queue_apc = reinterpret_cast<NtQueueApcThreadExFn>(
        GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "NtQueueApcThreadEx"));
    if (queue_apc != nullptr) {
        queue_apc(reinterpret_cast<HANDLE>(native_handle),
                  reinterpret_cast<HANDLE>(static_cast<uintptr_t>(QueueUserApcFlagsSpecialUserApc)),
                  ForwardSignalApc, nullptr, nullptr, nullptr);
    }
}

#endif

#if defined(_WIN32)
[[noreturn]] void RestoreGuestContext(const GuestContext& ctx, const void* fxstate) {
    CONTEXT win_ctx{};
    win_ctx.ContextFlags = CONTEXT_CONTROL | CONTEXT_INTEGER;
    if (fxstate != nullptr) {
        win_ctx.ContextFlags |= CONTEXT_FLOATING_POINT;
    }
    RtlCaptureContext(&win_ctx);
    if (fxstate != nullptr) {
        std::memcpy(&win_ctx.FltSave, fxstate, sizeof(win_ctx.FltSave));
    }
    win_ctx.Rax = ctx.rax;
    win_ctx.Rbx = ctx.rbx;
    win_ctx.Rcx = ctx.rcx;
    win_ctx.Rdx = ctx.rdx;
    win_ctx.Rsi = ctx.rsi;
    win_ctx.Rdi = ctx.rdi;
    win_ctx.Rbp = ctx.rbp;
    win_ctx.Rsp = ctx.rsp;
    win_ctx.R8 = ctx.r8;
    win_ctx.R9 = ctx.r9;
    win_ctx.R10 = ctx.r10;
    win_ctx.R11 = ctx.r11;
    win_ctx.R12 = ctx.r12;
    win_ctx.R13 = ctx.r13;
    win_ctx.R14 = ctx.r14;
    win_ctx.R15 = ctx.r15;
    win_ctx.Rip = ctx.rip;
    win_ctx.EFlags = static_cast<DWORD>((ctx.rflags & 0x00000cd5ULL) | 0x202ULL);
    RtlRestoreContext(&win_ctx, nullptr);
    __builtin_unreachable();
}
#elif defined(__x86_64__)
[[noreturn]] void RestoreGuestContext(const GuestContext& ctx, const void* fxstate) {
    // Store in TLS so switching rsp to target stack can never overlap the source struct.
    static thread_local GuestContext tls_ctx;
    alignas(16) static thread_local u8 tls_fxstate[512];
    tls_ctx = ctx;
    tls_ctx.rflags = (tls_ctx.rflags & 0x00000cd5ULL) | 0x202ULL;
    const void* fx_ptr = nullptr;
    if (fxstate != nullptr) {
        std::memcpy(tls_fxstate, fxstate, sizeof(tls_fxstate));
        fx_ptr = tls_fxstate;
    }
    if (fx_ptr != nullptr) {
        asm volatile("fxrstor64 (%[fx])\n\t" : : [fx] "r"(fx_ptr) : "memory");
    }
    asm volatile("movq 56(%[c]), %%rax\n\t" // rax = tls_ctx.rsp
                 "subq $16, %%rax\n\t"
                 "movq 136(%[c]), %%rcx\n\t" // rcx = tls_ctx.rflags
                 "movq %%rcx, 0(%%rax)\n\t"
                 "movq 128(%[c]), %%rcx\n\t" // rcx = tls_ctx.rip
                 "movq %%rcx, 8(%%rax)\n\t"
                 "movq 8(%[c]), %%rbx\n\t"
                 "movq 16(%[c]), %%rcx\n\t"
                 "movq 24(%[c]), %%rdx\n\t"
                 "movq 32(%[c]), %%rsi\n\t"
                 "movq 48(%[c]), %%rbp\n\t"
                 "movq 64(%[c]), %%r8\n\t"
                 "movq 72(%[c]), %%r9\n\t"
                 "movq 80(%[c]), %%r10\n\t"
                 "movq 88(%[c]), %%r11\n\t"
                 "movq 96(%[c]), %%r12\n\t"
                 "movq 104(%[c]), %%r13\n\t"
                 "movq 112(%[c]), %%r14\n\t"
                 "movq 120(%[c]), %%r15\n\t"
                 "movq %%rax, %%rsp\n\t"
                 "popfq\n\t"
                 "movq 0(%[c]), %%rax\n\t"
                 "movq 40(%[c]), %%rdi\n\t"
                 "ret\n\t"
                 :
                 : [c] "D"(&tls_ctx)
                 : "memory");
    __builtin_unreachable();
}
#endif

void FillGuestUcontextFromHost(Ucontext& dst, const void* host_siginfo, void* host_ucontext) {
    if (host_ucontext == nullptr) {
        return;
    }
#ifdef ARCH_X86_64
#ifdef _WIN32
    (void)host_siginfo;
    const auto* context = static_cast<PCONTEXT>(host_ucontext);
    dst.uc_mcontext.mc_r8 = context->R8;
    dst.uc_mcontext.mc_r9 = context->R9;
    dst.uc_mcontext.mc_r10 = context->R10;
    dst.uc_mcontext.mc_r11 = context->R11;
    dst.uc_mcontext.mc_r12 = context->R12;
    dst.uc_mcontext.mc_r13 = context->R13;
    dst.uc_mcontext.mc_r14 = context->R14;
    dst.uc_mcontext.mc_r15 = context->R15;
    dst.uc_mcontext.mc_rdi = context->Rdi;
    dst.uc_mcontext.mc_rsi = context->Rsi;
    dst.uc_mcontext.mc_rbp = context->Rbp;
    dst.uc_mcontext.mc_rbx = context->Rbx;
    dst.uc_mcontext.mc_rdx = context->Rdx;
    dst.uc_mcontext.mc_rax = context->Rax;
    dst.uc_mcontext.mc_rcx = context->Rcx;
    dst.uc_mcontext.mc_rsp = context->Rsp;
    dst.uc_mcontext.mc_rip = context->Rip;
    dst.uc_mcontext.mc_rflags = context->EFlags;
    dst.uc_mcontext.mc_fs = context->SegFs;
    dst.uc_mcontext.mc_gs = context->SegGs;
#elif defined(__APPLE__)
    const auto* inf = static_cast<const siginfo_t*>(host_siginfo);
    const auto* raw_context = static_cast<const ucontext_t*>(host_ucontext);
    const auto& regs = raw_context->uc_mcontext->__ss;
    dst.uc_mcontext.mc_r8 = regs.__r8;
    dst.uc_mcontext.mc_r9 = regs.__r9;
    dst.uc_mcontext.mc_r10 = regs.__r10;
    dst.uc_mcontext.mc_r11 = regs.__r11;
    dst.uc_mcontext.mc_r12 = regs.__r12;
    dst.uc_mcontext.mc_r13 = regs.__r13;
    dst.uc_mcontext.mc_r14 = regs.__r14;
    dst.uc_mcontext.mc_r15 = regs.__r15;
    dst.uc_mcontext.mc_rdi = regs.__rdi;
    dst.uc_mcontext.mc_rsi = regs.__rsi;
    dst.uc_mcontext.mc_rbp = regs.__rbp;
    dst.uc_mcontext.mc_rbx = regs.__rbx;
    dst.uc_mcontext.mc_rdx = regs.__rdx;
    dst.uc_mcontext.mc_rax = regs.__rax;
    dst.uc_mcontext.mc_rcx = regs.__rcx;
    dst.uc_mcontext.mc_rsp = regs.__rsp;
    dst.uc_mcontext.mc_fs = regs.__fs;
    dst.uc_mcontext.mc_gs = regs.__gs;
    dst.uc_mcontext.mc_rip = regs.__rip;
    dst.uc_mcontext.mc_rflags = regs.__rflags;
    dst.uc_mcontext.mc_addr = inf != nullptr ? reinterpret_cast<u64>(inf->si_addr) : 0;
#elif defined(__FreeBSD__)
    (void)host_siginfo;
    const auto* raw_context = static_cast<const ucontext_t*>(host_ucontext);
    const auto& regs = raw_context->uc_mcontext;
    dst.uc_mcontext.mc_r8 = regs.mc_r8;
    dst.uc_mcontext.mc_r9 = regs.mc_r9;
    dst.uc_mcontext.mc_r10 = regs.mc_r10;
    dst.uc_mcontext.mc_r11 = regs.mc_r11;
    dst.uc_mcontext.mc_r12 = regs.mc_r12;
    dst.uc_mcontext.mc_r13 = regs.mc_r13;
    dst.uc_mcontext.mc_r14 = regs.mc_r14;
    dst.uc_mcontext.mc_r15 = regs.mc_r15;
    dst.uc_mcontext.mc_rdi = regs.mc_rdi;
    dst.uc_mcontext.mc_rsi = regs.mc_rsi;
    dst.uc_mcontext.mc_rbp = regs.mc_rbp;
    dst.uc_mcontext.mc_rbx = regs.mc_rbx;
    dst.uc_mcontext.mc_rdx = regs.mc_rdx;
    dst.uc_mcontext.mc_rax = regs.mc_rax;
    dst.uc_mcontext.mc_rcx = regs.mc_rcx;
    dst.uc_mcontext.mc_rsp = regs.mc_rsp;
    dst.uc_mcontext.mc_fs = regs.mc_fs;
    dst.uc_mcontext.mc_gs = regs.mc_gs;
    dst.uc_mcontext.mc_rip = regs.mc_rip;
    dst.uc_mcontext.mc_rflags = regs.mc_rflags;
    dst.uc_mcontext.mc_addr = static_cast<u64>(regs.mc_addr);
#else
    const auto* inf = static_cast<const siginfo_t*>(host_siginfo);
    const auto* raw_context = static_cast<const ucontext_t*>(host_ucontext);
    const auto& regs = raw_context->uc_mcontext.gregs;
    dst.uc_mcontext.mc_r8 = regs[REG_R8];
    dst.uc_mcontext.mc_r9 = regs[REG_R9];
    dst.uc_mcontext.mc_r10 = regs[REG_R10];
    dst.uc_mcontext.mc_r11 = regs[REG_R11];
    dst.uc_mcontext.mc_r12 = regs[REG_R12];
    dst.uc_mcontext.mc_r13 = regs[REG_R13];
    dst.uc_mcontext.mc_r14 = regs[REG_R14];
    dst.uc_mcontext.mc_r15 = regs[REG_R15];
    dst.uc_mcontext.mc_rdi = regs[REG_RDI];
    dst.uc_mcontext.mc_rsi = regs[REG_RSI];
    dst.uc_mcontext.mc_rbp = regs[REG_RBP];
    dst.uc_mcontext.mc_rbx = regs[REG_RBX];
    dst.uc_mcontext.mc_rdx = regs[REG_RDX];
    dst.uc_mcontext.mc_rax = regs[REG_RAX];
    dst.uc_mcontext.mc_rcx = regs[REG_RCX];
    dst.uc_mcontext.mc_rsp = regs[REG_RSP];
    dst.uc_mcontext.mc_fs = (regs[REG_CSGSFS] >> 32) & 0xFFFF;
    dst.uc_mcontext.mc_gs = (regs[REG_CSGSFS] >> 16) & 0xFFFF;
    dst.uc_mcontext.mc_rip = regs[REG_RIP];
    dst.uc_mcontext.mc_rflags = regs[REG_EFL];
    dst.uc_mcontext.mc_addr = inf != nullptr ? reinterpret_cast<u64>(inf->si_addr) : 0;
#endif
#else
#error "ucontext_t conversion not implemented for current architecture."
#endif
}

void SyncHostContextFromGuest(const Ucontext& src, void* host_ucontext) {
    if (host_ucontext == nullptr) {
        return;
    }
#ifdef ARCH_X86_64
#ifdef _WIN32
    auto* ctx = static_cast<PCONTEXT>(host_ucontext);
    ctx->R8 = src.uc_mcontext.mc_r8;
    ctx->R9 = src.uc_mcontext.mc_r9;
    ctx->R10 = src.uc_mcontext.mc_r10;
    ctx->R11 = src.uc_mcontext.mc_r11;
    ctx->R12 = src.uc_mcontext.mc_r12;
    ctx->R13 = src.uc_mcontext.mc_r13;
    ctx->R14 = src.uc_mcontext.mc_r14;
    ctx->R15 = src.uc_mcontext.mc_r15;
    ctx->Rdi = src.uc_mcontext.mc_rdi;
    ctx->Rsi = src.uc_mcontext.mc_rsi;
    ctx->Rbp = src.uc_mcontext.mc_rbp;
    ctx->Rbx = src.uc_mcontext.mc_rbx;
    ctx->Rdx = src.uc_mcontext.mc_rdx;
    ctx->Rax = src.uc_mcontext.mc_rax;
    ctx->Rcx = src.uc_mcontext.mc_rcx;
    ctx->Rsp = src.uc_mcontext.mc_rsp;
    ctx->Rip = src.uc_mcontext.mc_rip;
    ctx->EFlags = (ctx->EFlags & ~0x00000cd5U) |
                  static_cast<DWORD>(src.uc_mcontext.mc_rflags & 0x00000cd5ULL);
#elif defined(__APPLE__)
    auto* raw_context = static_cast<ucontext_t*>(host_ucontext);
    auto& regs = raw_context->uc_mcontext->__ss;
    regs.__r8 = src.uc_mcontext.mc_r8;
    regs.__r9 = src.uc_mcontext.mc_r9;
    regs.__r10 = src.uc_mcontext.mc_r10;
    regs.__r11 = src.uc_mcontext.mc_r11;
    regs.__r12 = src.uc_mcontext.mc_r12;
    regs.__r13 = src.uc_mcontext.mc_r13;
    regs.__r14 = src.uc_mcontext.mc_r14;
    regs.__r15 = src.uc_mcontext.mc_r15;
    regs.__rdi = src.uc_mcontext.mc_rdi;
    regs.__rsi = src.uc_mcontext.mc_rsi;
    regs.__rbp = src.uc_mcontext.mc_rbp;
    regs.__rbx = src.uc_mcontext.mc_rbx;
    regs.__rdx = src.uc_mcontext.mc_rdx;
    regs.__rax = src.uc_mcontext.mc_rax;
    regs.__rcx = src.uc_mcontext.mc_rcx;
    regs.__rsp = src.uc_mcontext.mc_rsp;
    regs.__fs = src.uc_mcontext.mc_fs;
    regs.__gs = src.uc_mcontext.mc_gs;
    regs.__rip = src.uc_mcontext.mc_rip;
    regs.__rflags = (regs.__rflags & ~0x00000cd5ULL) | (src.uc_mcontext.mc_rflags & 0x00000cd5ULL);
#elif defined(__FreeBSD__)
    auto* raw_context = static_cast<ucontext_t*>(host_ucontext);
    auto& regs = raw_context->uc_mcontext;
    regs.mc_r8 = src.uc_mcontext.mc_r8;
    regs.mc_r9 = src.uc_mcontext.mc_r9;
    regs.mc_r10 = src.uc_mcontext.mc_r10;
    regs.mc_r11 = src.uc_mcontext.mc_r11;
    regs.mc_r12 = src.uc_mcontext.mc_r12;
    regs.mc_r13 = src.uc_mcontext.mc_r13;
    regs.mc_r14 = src.uc_mcontext.mc_r14;
    regs.mc_r15 = src.uc_mcontext.mc_r15;
    regs.mc_rdi = src.uc_mcontext.mc_rdi;
    regs.mc_rsi = src.uc_mcontext.mc_rsi;
    regs.mc_rbp = src.uc_mcontext.mc_rbp;
    regs.mc_rbx = src.uc_mcontext.mc_rbx;
    regs.mc_rdx = src.uc_mcontext.mc_rdx;
    regs.mc_rax = src.uc_mcontext.mc_rax;
    regs.mc_rcx = src.uc_mcontext.mc_rcx;
    regs.mc_rsp = src.uc_mcontext.mc_rsp;
    regs.mc_fs = src.uc_mcontext.mc_fs;
    regs.mc_gs = src.uc_mcontext.mc_gs;
    regs.mc_rip = src.uc_mcontext.mc_rip;
    regs.mc_rflags =
        (regs.mc_rflags & ~0x00000cd5ULL) | (src.uc_mcontext.mc_rflags & 0x00000cd5ULL);
#else
    auto* raw_context = static_cast<ucontext_t*>(host_ucontext);
    auto& regs = raw_context->uc_mcontext.gregs;
    regs[REG_R8] = src.uc_mcontext.mc_r8;
    regs[REG_R9] = src.uc_mcontext.mc_r9;
    regs[REG_R10] = src.uc_mcontext.mc_r10;
    regs[REG_R11] = src.uc_mcontext.mc_r11;
    regs[REG_R12] = src.uc_mcontext.mc_r12;
    regs[REG_R13] = src.uc_mcontext.mc_r13;
    regs[REG_R14] = src.uc_mcontext.mc_r14;
    regs[REG_R15] = src.uc_mcontext.mc_r15;
    regs[REG_RDI] = src.uc_mcontext.mc_rdi;
    regs[REG_RSI] = src.uc_mcontext.mc_rsi;
    regs[REG_RBP] = src.uc_mcontext.mc_rbp;
    regs[REG_RBX] = src.uc_mcontext.mc_rbx;
    regs[REG_RDX] = src.uc_mcontext.mc_rdx;
    regs[REG_RAX] = src.uc_mcontext.mc_rax;
    regs[REG_RCX] = src.uc_mcontext.mc_rcx;
    regs[REG_RSP] = src.uc_mcontext.mc_rsp;
    regs[REG_RIP] = src.uc_mcontext.mc_rip;
    regs[REG_EFL] = (regs[REG_EFL] & ~static_cast<greg_t>(0x00000cd5)) |
                    static_cast<greg_t>(src.uc_mcontext.mc_rflags & 0x00000cd5ULL);
#endif
#else
#error "ucontext_t conversion not implemented for current architecture."
#endif
}

[[noreturn]] void ExitCurrentThread() {
#ifdef _WIN32
    ExitThread(0);
#else
    pthread_detach(pthread_self());
    pthread_exit(nullptr);
#endif
}

} // namespace Core::Platform

#if defined(__x86_64__)
// calls sf_ahu at (%rsp), then invokes sigreturn on &sf_uc at 0x40(%rsp).
asm(".att_syntax prefix\n"
    ".text\n"
    ".global _SigcodeTrampoline\n"
    "_SigcodeTrampoline:\n"
    "  callq *0(%rsp)\n"
#ifdef _WIN32
    "  leaq 0x40(%rsp), %rcx\n"
    "  subq $0x20, %rsp\n"
#else
    "  leaq 0x40(%rsp), %rdi\n"
#endif
    "  callq _SigcodeReturn\n"
    "1:\n"
    "  jmp 1b\n");
#endif
