// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include "core/kernel/platform.h"

#include <cerrno>
#include <climits>
#include <cstring>

#include "common/arch.h"
#include "core/kernel/syscalls.h"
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

extern "C" void* PS4_SYSV_ABI _runOnAnotherStack(void* arg, void* func, void* stack_pointer,
                                                 void* stack_limit,
                                                 void* stack_base) asm("_runOnAnotherStack");

namespace {

thread_local uintptr_t tls_kstack_saved_rsp = 0;
#ifdef _WIN32
thread_local u64 tls_kstack_saved_teb_base = 0;
thread_local u64 tls_kstack_saved_teb_limit = 0;

void RestoreWinTebStackBounds() {
    if (tls_kstack_saved_teb_base != 0) {
        const u64 base = tls_kstack_saved_teb_base;
        const u64 limit = tls_kstack_saved_teb_limit;
        tls_kstack_saved_teb_base = 0;
        tls_kstack_saved_teb_limit = 0;
        asm volatile("movq %[base], %%gs:0x08\n\t"
                     "movq %[limit], %%gs:0x10\n\t"
                     :
                     : [base] "r"(base), [limit] "r"(limit)
                     : "memory");
    }
}
#endif

[[noreturn]] void PS4_SYSV_ABI FinishExitThread(void* kstack_to_free) {
    if (kstack_to_free != nullptr) {
        ::operator delete(kstack_to_free, std::align_val_t{16});
    }
#ifdef _WIN32
    ExitThread(0);
#else
    pthread_detach(pthread_self());
    pthread_exit(nullptr);
#endif
}

} // namespace

void CallOnKernelStack(void* kstack_base, void* kstack_top, KernelStackFn fn, void* arg) {
    volatile u8 anchor = 0;
    const uintptr_t cur_sp = reinterpret_cast<uintptr_t>(&anchor);
    const uintptr_t base = reinterpret_cast<uintptr_t>(kstack_base);
    const uintptr_t top = reinterpret_cast<uintptr_t>(kstack_top);
    if (cur_sp >= base && cur_sp < top) {
        fn(arg);
        return;
    }

    const uintptr_t prev_saved_rsp = tls_kstack_saved_rsp;
    tls_kstack_saved_rsp = cur_sp;
#ifdef _WIN32
    // Save original TEB bounds so non-local exits (Iret / ExitCurrentThread)
    // can restore them; normal returns are restored by _runOnAnotherStack itself.
    u64 prev_base = 0;
    u64 prev_limit = 0;
    asm volatile("movq %%gs:0x08, %[base]\n\t"
                 "movq %%gs:0x10, %[limit]\n\t"
                 : [base] "=&r"(prev_base), [limit] "=&r"(prev_limit)
                 :
                 : "memory");
    tls_kstack_saved_teb_base = prev_base;
    tls_kstack_saved_teb_limit = prev_limit;
#endif

    _runOnAnotherStack(arg, reinterpret_cast<void*>(fn), kstack_top, kstack_base, kstack_top);

    tls_kstack_saved_rsp = prev_saved_rsp;
#ifdef _WIN32
    tls_kstack_saved_teb_base = 0;
    tls_kstack_saved_teb_limit = 0;
#endif
}

#if defined(_WIN32)
[[noreturn]] void Iret(const TrapFrame& tf, const void* fxstate) {
    tls_kstack_saved_rsp = 0;
    RestoreWinTebStackBounds();
    CONTEXT win_ctx{};
    win_ctx.ContextFlags = CONTEXT_CONTROL | CONTEXT_INTEGER;
    if (fxstate != nullptr) {
        win_ctx.ContextFlags |= CONTEXT_FLOATING_POINT;
    }
    RtlCaptureContext(&win_ctx);
    if (fxstate != nullptr) {
        std::memcpy(&win_ctx.FltSave, fxstate, sizeof(win_ctx.FltSave));
    }
    win_ctx.Rax = tf.num;
    win_ctx.Rbx = tf.rbx;
    win_ctx.Rcx = tf.rcx;
    win_ctx.Rdx = tf.args[2];
    win_ctx.Rsi = tf.args[1];
    win_ctx.Rdi = tf.args[0];
    win_ctx.Rbp = tf.rbp;
    win_ctx.Rsp = tf.guest_rsp;
    win_ctx.R8 = tf.args[4];
    win_ctx.R9 = tf.args[5];
    win_ctx.R10 = tf.args[3];
    win_ctx.R11 = tf.r11;
    win_ctx.R12 = tf.r12;
    win_ctx.R13 = tf.r13;
    win_ctx.R14 = tf.r14;
    win_ctx.R15 = tf.r15;
    win_ctx.Rip = tf.guest_next_rip;
    win_ctx.EFlags = static_cast<DWORD>((tf.rflags & 0x00000cd5ULL) | 0x202ULL);
    RtlRestoreContext(&win_ctx, nullptr);
    __builtin_unreachable();
}
#elif defined(__x86_64__)
#if defined(__linux__)
__attribute__((tls_model("local-exec"))) thread_local u64 g_tls_restore_rip
    asm("g_tls_restore_rip") = 0;
#endif

[[noreturn]] void Iret(const TrapFrame& tf, const void* fxstate) {
    tls_kstack_saved_rsp = 0;
    // Store in TLS so switching rsp to target stack can never overlap the source struct.
    static thread_local TrapFrame tls_tf;
    alignas(16) static thread_local u8 tls_fxstate[512];
    tls_tf = tf;
    tls_tf.rflags = (tls_tf.rflags & 0x00000cd5ULL) | 0x202ULL;
    const void* fx_ptr = nullptr;
    if (fxstate != nullptr) {
        std::memcpy(tls_fxstate, fxstate, sizeof(tls_fxstate));
        fx_ptr = tls_fxstate;
    }
#if defined(__linux__)
    g_tls_restore_rip = tls_tf.guest_next_rip;
#endif
    if (fx_ptr != nullptr) {
        asm volatile("fxrstor64 (%[fx])\n\t" : : [fx] "r"(fx_ptr) : "memory");
    }
    // Restore rflags from TLS and jump without touching the target stack's SysV red zone.
    asm volatile("leaq 0xa8(%[c]), %%rsp\n\t"
                 "popfq\n\t"
                 "movq 0x48(%[c]), %%rsp\n\t"
#if !defined(__linux__)
                 "subq $8, %%rsp\n\t"
                 "movq 0x60(%[c]), %%rax\n\t"
                 "movq %%rax, 0(%%rsp)\n\t"
#endif
                 "movq 0x00(%[c]), %%rax\n\t"
                 "movq 0x68(%[c]), %%rbx\n\t"
                 "movq 0x78(%[c]), %%rcx\n\t"
                 "movq 0x18(%[c]), %%rdx\n\t"
                 "movq 0x10(%[c]), %%rsi\n\t"
                 "movq 0x70(%[c]), %%rbp\n\t"
                 "movq 0x28(%[c]), %%r8\n\t"
                 "movq 0x30(%[c]), %%r9\n\t"
                 "movq 0x20(%[c]), %%r10\n\t"
                 "movq 0x80(%[c]), %%r11\n\t"
                 "movq 0x88(%[c]), %%r12\n\t"
                 "movq 0x90(%[c]), %%r13\n\t"
                 "movq 0x98(%[c]), %%r14\n\t"
                 "movq 0xa0(%[c]), %%r15\n\t"
                 "movq 0x08(%[c]), %%rdi\n\t"
#if defined(__linux__)
                 "jmpq *%%fs:g_tls_restore_rip@tpoff\n\t"
#else
                 "ret\n\t"
#endif
                 :
                 : [c] "D"(&tls_tf)
                 : "memory");
    __builtin_unreachable();
}
#endif

void FillTrapFrameFromHost(TrapFrame& dst, const void* host_siginfo, void* host_ucontext) {
    if (host_ucontext == nullptr) {
        return;
    }
    dst = TrapFrame{};
#ifdef ARCH_X86_64
#ifdef _WIN32
    (void)host_siginfo;
    const auto* context = static_cast<PCONTEXT>(host_ucontext);
    dst.num = context->Rax;
    dst.ret0 = context->Rax;
    dst.args[0] = context->Rdi;
    dst.args[1] = context->Rsi;
    dst.args[2] = context->Rdx;
    dst.ret1 = context->Rdx;
    dst.args[3] = context->R10;
    dst.args[4] = context->R8;
    dst.args[5] = context->R9;
    dst.rcx = context->Rcx;
    dst.rbx = context->Rbx;
    dst.rbp = context->Rbp;
    dst.r11 = context->R11;
    dst.r12 = context->R12;
    dst.r13 = context->R13;
    dst.r14 = context->R14;
    dst.r15 = context->R15;
    dst.guest_rsp = context->Rsp;
    dst.guest_next_rip = context->Rip;
    dst.rflags = context->EFlags;
#elif defined(__APPLE__)
    const auto* inf = static_cast<const siginfo_t*>(host_siginfo);
    const auto* raw_context = static_cast<const ucontext_t*>(host_ucontext);
    const auto& regs = raw_context->uc_mcontext->__ss;
    dst.num = regs.__rax;
    dst.ret0 = regs.__rax;
    dst.args[0] = regs.__rdi;
    dst.args[1] = regs.__rsi;
    dst.args[2] = regs.__rdx;
    dst.ret1 = regs.__rdx;
    dst.args[3] = regs.__r10;
    dst.args[4] = regs.__r8;
    dst.args[5] = regs.__r9;
    dst.rcx = regs.__rcx;
    dst.rbx = regs.__rbx;
    dst.rbp = regs.__rbp;
    dst.r11 = regs.__r11;
    dst.r12 = regs.__r12;
    dst.r13 = regs.__r13;
    dst.r14 = regs.__r14;
    dst.r15 = regs.__r15;
    dst.guest_rsp = regs.__rsp;
    dst.guest_next_rip = regs.__rip;
    dst.rflags = regs.__rflags;
    dst.tf_addr = inf != nullptr ? reinterpret_cast<u64>(inf->si_addr) : 0;
#elif defined(__FreeBSD__)
    (void)host_siginfo;
    const auto* raw_context = static_cast<const ucontext_t*>(host_ucontext);
    const auto& regs = raw_context->uc_mcontext;
    dst.num = regs.mc_rax;
    dst.ret0 = regs.mc_rax;
    dst.args[0] = regs.mc_rdi;
    dst.args[1] = regs.mc_rsi;
    dst.args[2] = regs.mc_rdx;
    dst.ret1 = regs.mc_rdx;
    dst.args[3] = regs.mc_r10;
    dst.args[4] = regs.mc_r8;
    dst.args[5] = regs.mc_r9;
    dst.rcx = regs.mc_rcx;
    dst.rbx = regs.mc_rbx;
    dst.rbp = regs.mc_rbp;
    dst.r11 = regs.mc_r11;
    dst.r12 = regs.mc_r12;
    dst.r13 = regs.mc_r13;
    dst.r14 = regs.mc_r14;
    dst.r15 = regs.mc_r15;
    dst.guest_rsp = regs.mc_rsp;
    dst.guest_next_rip = regs.mc_rip;
    dst.rflags = regs.mc_rflags;
    dst.tf_addr = static_cast<u64>(regs.mc_addr);
#else
    const auto* inf = static_cast<const siginfo_t*>(host_siginfo);
    const auto* raw_context = static_cast<const ucontext_t*>(host_ucontext);
    const auto& regs = raw_context->uc_mcontext.gregs;
    dst.num = regs[REG_RAX];
    dst.ret0 = regs[REG_RAX];
    dst.args[0] = regs[REG_RDI];
    dst.args[1] = regs[REG_RSI];
    dst.args[2] = regs[REG_RDX];
    dst.ret1 = regs[REG_RDX];
    dst.args[3] = regs[REG_R10];
    dst.args[4] = regs[REG_R8];
    dst.args[5] = regs[REG_R9];
    dst.rcx = regs[REG_RCX];
    dst.rbx = regs[REG_RBX];
    dst.rbp = regs[REG_RBP];
    dst.r11 = regs[REG_R11];
    dst.r12 = regs[REG_R12];
    dst.r13 = regs[REG_R13];
    dst.r14 = regs[REG_R14];
    dst.r15 = regs[REG_R15];
    dst.guest_rsp = regs[REG_RSP];
    dst.guest_next_rip = regs[REG_RIP];
    dst.rflags = regs[REG_EFL];
    dst.tf_addr = inf != nullptr ? reinterpret_cast<u64>(inf->si_addr) : 0;
#endif
#else
#error "ucontext_t conversion not implemented for current architecture."
#endif
}

void CommitTrapFrame(const TrapFrame& src, void* host_ucontext) {
#ifdef ARCH_X86_64
#ifdef _WIN32
    // Windows APC/VEH runs on the guest stack, which SendSig has now overwritten with SigFrame.
    // Restore directly from td_kstack rather than returning to KiUserApcDispatcher/VEH.
    (void)host_ucontext;
    Iret(src, nullptr);
#elif defined(__APPLE__)
    if (host_ucontext == nullptr) {
        return;
    }
    auto* raw_context = static_cast<ucontext_t*>(host_ucontext);
    auto& regs = raw_context->uc_mcontext->__ss;
    regs.__r8 = src.args[4];
    regs.__r9 = src.args[5];
    regs.__r10 = src.args[3];
    regs.__r11 = src.r11;
    regs.__r12 = src.r12;
    regs.__r13 = src.r13;
    regs.__r14 = src.r14;
    regs.__r15 = src.r15;
    regs.__rdi = src.args[0];
    regs.__rsi = src.args[1];
    regs.__rbp = src.rbp;
    regs.__rbx = src.rbx;
    regs.__rdx = src.args[2];
    regs.__rax = src.num;
    regs.__rcx = src.rcx;
    regs.__rsp = src.guest_rsp;
    regs.__rip = src.guest_next_rip;
    regs.__rflags = (regs.__rflags & ~0x00000cd5ULL) | (src.rflags & 0x00000cd5ULL);
#elif defined(__FreeBSD__)
    if (host_ucontext == nullptr) {
        return;
    }
    auto* raw_context = static_cast<ucontext_t*>(host_ucontext);
    auto& regs = raw_context->uc_mcontext;
    regs.mc_r8 = src.args[4];
    regs.mc_r9 = src.args[5];
    regs.mc_r10 = src.args[3];
    regs.mc_r11 = src.r11;
    regs.mc_r12 = src.r12;
    regs.mc_r13 = src.r13;
    regs.mc_r14 = src.r14;
    regs.mc_r15 = src.r15;
    regs.mc_rdi = src.args[0];
    regs.mc_rsi = src.args[1];
    regs.mc_rbp = src.rbp;
    regs.mc_rbx = src.rbx;
    regs.mc_rdx = src.args[2];
    regs.mc_rax = src.num;
    regs.mc_rcx = src.rcx;
    regs.mc_rsp = src.guest_rsp;
    regs.mc_rip = src.guest_next_rip;
    regs.mc_rflags = (regs.mc_rflags & ~0x00000cd5ULL) | (src.rflags & 0x00000cd5ULL);
#else
    if (host_ucontext == nullptr) {
        return;
    }
    auto* raw_context = static_cast<ucontext_t*>(host_ucontext);
    auto& regs = raw_context->uc_mcontext.gregs;
    regs[REG_R8] = src.args[4];
    regs[REG_R9] = src.args[5];
    regs[REG_R10] = src.args[3];
    regs[REG_R11] = src.r11;
    regs[REG_R12] = src.r12;
    regs[REG_R13] = src.r13;
    regs[REG_R14] = src.r14;
    regs[REG_R15] = src.r15;
    regs[REG_RDI] = src.args[0];
    regs[REG_RSI] = src.args[1];
    regs[REG_RBP] = src.rbp;
    regs[REG_RBX] = src.rbx;
    regs[REG_RDX] = src.args[2];
    regs[REG_RAX] = src.num;
    regs[REG_RCX] = src.rcx;
    regs[REG_RSP] = src.guest_rsp;
    regs[REG_RIP] = src.guest_next_rip;
    regs[REG_EFL] = (regs[REG_EFL] & ~static_cast<greg_t>(0x00000cd5)) |
                    static_cast<greg_t>(src.rflags & 0x00000cd5ULL);
#endif
#else
#error "ucontext_t conversion not implemented for current architecture."
#endif
}

[[noreturn]] void ExitCurrentThread(void* kstack_to_free) {
    const uintptr_t saved_rsp = tls_kstack_saved_rsp;
    tls_kstack_saved_rsp = 0;
    void* stack_limit = nullptr;
    void* stack_base = nullptr;
#ifdef _WIN32
    stack_base = reinterpret_cast<void*>(tls_kstack_saved_teb_base);
    stack_limit = reinterpret_cast<void*>(tls_kstack_saved_teb_limit);
    RestoreWinTebStackBounds();
#endif
    if (kstack_to_free != nullptr && saved_rsp != 0) {
        const uintptr_t target_sp = (saved_rsp & ~uintptr_t{0xf}) - 0x20;
        _runOnAnotherStack(kstack_to_free, reinterpret_cast<void*>(&FinishExitThread),
                           reinterpret_cast<void*>(target_sp), stack_limit, stack_base);
        __builtin_unreachable();
    }
    FinishExitThread(kstack_to_free);
}

} // namespace Core::Platform

#if defined(__x86_64__)
// Sigcode trampoline: calls sf_ahu at (%rsp), then invokes sigreturn on &sf_uc at 0x40(%rsp).
asm(".att_syntax prefix\n"
    ".text\n"
    ".global _Sigcode\n"
    "_Sigcode:\n"
    "  callq *0(%rsp)\n"
#ifdef _WIN32
    "  leaq 0x40(%rsp), %rcx\n"
    "  subq $0x20, %rsp\n"
#else
    "  leaq 0x40(%rsp), %rdi\n"
#endif
    "  callq _SigcodeReturn\n"
    "2:\n"
    "  jmp 2b\n");
#endif
