// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include <algorithm>
#include <atomic>
#include <bit>
#include <csetjmp>
#include <cstring>
#include <limits>
#include <type_traits>

#include "common/arch.h"
#include "common/assert.h"
#include "common/logging/log.h"
#include "common/scope_exit.h"
#include "common/thread.h"
#include "common/va_ctx.h"
#include "core/memory/dynlib.h"
#include "core/memory/thr.h"
#include "core/memory/umtx.h"
#include "core/memory/platform.h"
#include "core/memory/sleepqueue.h"
#include "core/memory/syscalls.h"
#include "core/tls.h"

namespace Core {

struct ActiveSigReturn {
    Ucontext* ctx{};
    bool has_host_ctx{};
    u64 orig_rip{};
    u64 orig_rsp{};
    std::jmp_buf jmp{};
    u32 saved_in_kernel{};
    SyscallFrame* saved_frame{};
    VAddr saved_caller{};
    ActiveSigReturn* prev{};
};

namespace {

constexpr u32 SigCantMask0 = 0xfffefeffu; // ~(SIGKILL | SIGSTOP)

constexpr s32 SigKill = 9;
constexpr s32 SigUrg = 16;
constexpr s32 SigStop = 17;
constexpr s32 SigChld = 20;
constexpr s32 SigWinch = 28;
constexpr s32 SigInfo = 29;
constexpr s32 SiLwp = 0x10007;

thread_local std::shared_ptr<KThread> g_curthread;
thread_local KThread* g_curthread_raw = nullptr;

bool IsDefaultIgnoredSignal(s32 sig) {
    return sig == SigUrg || sig == SigChld || sig == SigWinch || sig == SigInfo;
}

void SignotifyLocked(KThread& td) {
    for (size_t i = 0; i < 4; ++i) {
        if ((td.td_sigpending.bits[i] & ~td.td_sigmask.bits[i]) != 0) {
            td.td_flags.fetch_or(TdfNeedSigChk, std::memory_order_seq_cst);
            return;
        }
    }
}

// Guards lock acquisitions reachable from AST/signal delivery so a concurrent host SIGUSR1
// observes td_in_kernel > 0 and defers instead of self-deadlocking on td_lock / p_sigacts_mtx.
struct ScopedInKernel {
    KThread& td;
    explicit ScopedInKernel(KThread& t) : td(t) {
        td.td_in_kernel.fetch_add(1, std::memory_order_acq_rel);
    }
    ~ScopedInKernel() {
        td.td_in_kernel.fetch_sub(1, std::memory_order_acq_rel);
    }
};

void CaptureFpState(Mcontext& mc) {
#if defined(ARCH_X86_64) && !defined(_MSC_VER)
    alignas(16) u8 fx[512]{};
    asm volatile("fxsave64 %0" : "=m"(fx));
    std::memcpy(mc.mc_fpstate, fx, sizeof(fx));
    mc.mc_fpformat = McFpFmtXmm;
    mc.mc_ownedfp = McFpOwnedFpu;
#else
    mc.mc_fpformat = McFpFmtNoDev;
    mc.mc_ownedfp = McFpOwnedNone;
#endif
}

// Matches kernel.c postsig (kernel.c:751498) + sendsig (kernel.c:505126).
// Invokes the guest handler directly (instead of redirecting trapframe to sv_sigcode) so the host
// OS finishes rt_sigreturn / NtContinue and preserves full FPU/XMM/AVX state.
bool DeliverSingleSignal(KThread& td, s32 sig, Siginfo* info_ptr, Ucontext* ctx_ptr,
                         void* host_ucontext, SyscallFrame* frame) {
    Proc* proc = td.td_proc;
    if (proc == nullptr) {
        return false;
    }

    const u32 sig_idx = static_cast<u32>(sig - 1);
    if (sig_idx >= MaxSignals) {
        return false;
    }

    SigAction act{};
    {
        ScopedInKernel guard{td};
        std::scoped_lock lk{proc->p_sigacts_mtx};
        act = proc->p_sigacts[sig_idx];
        if ((act.flags & SaResetHand) != 0) {
            proc->p_sigacts[sig_idx].handler = SigDfl;
        }
    }

    if (act.handler == SigIgn) {
        return true;
    }
    if (act.handler == SigDfl) {
        if (!IsDefaultIgnoredSignal(sig)) {
            LOG_DEBUG(Core, "Signal {} delivered to tid {} with SIG_DFL", sig, td.td_tid);
        }
        return IsDefaultIgnoredSignal(sig);
    }

    SigSet old_mask{};
    StackT sigstk{};
    bool has_altstack = false;
    {
        ScopedInKernel guard{td};
        std::scoped_lock lk{td.td_lock};
        if ((td.td_pflags.load(std::memory_order_acquire) & TdpOldMask) != 0) {
            old_mask = td.td_oldsigmask;
            td.td_pflags.fetch_and(~TdpOldMask, std::memory_order_release);
        } else {
            old_mask = td.td_sigmask;
        }
        for (size_t i = 0; i < 4; ++i) {
            td.td_sigmask.bits[i] |= act.mask.bits[i];
        }
        if ((act.flags & SaNoDefer) == 0) {
            td.td_sigmask.bits[sig_idx >> 5] |= (1u << (sig_idx & 31));
        }
        td.td_sigmask.bits[0] &= SigCantMask0;
        sigstk = td.td_sigstk;
        has_altstack = (td.td_pflags.load(std::memory_order_acquire) & TdpAltStack) != 0;
    }

    // Build or populate PS4-ABI Ucontext (matches FreeBSD sendsig).
    Ucontext local_ctx{};
    Ucontext* active_ctx = ctx_ptr != nullptr ? ctx_ptr : &local_ctx;
    const bool from_restored_frame = (ctx_ptr == nullptr && frame != nullptr &&
                                      frame->restore_context != 0);
    if (ctx_ptr == nullptr && frame != nullptr) {
        active_ctx->uc_mcontext.mc_rip =
            frame->guest_next_rip != 0 ? frame->guest_next_rip : frame->guest_rip;
        active_ctx->uc_mcontext.mc_rsp = frame->guest_rsp;
        active_ctx->uc_mcontext.mc_rdi = frame->args[0];
        active_ctx->uc_mcontext.mc_rsi = frame->args[1];
        active_ctx->uc_mcontext.mc_rdx =
            from_restored_frame ? frame->args[2]
                                : (frame->error == 0 ? frame->ret1 : frame->args[2]);
        active_ctx->uc_mcontext.mc_rcx = frame->rcx;
        active_ctx->uc_mcontext.mc_r8 = frame->args[4];
        active_ctx->uc_mcontext.mc_r9 = frame->args[5];
        active_ctx->uc_mcontext.mc_r10 = frame->args[3];
        active_ctx->uc_mcontext.mc_r11 = frame->r11;
        active_ctx->uc_mcontext.mc_rbx = frame->rbx;
        active_ctx->uc_mcontext.mc_rbp = frame->rbp;
        active_ctx->uc_mcontext.mc_r12 = frame->r12;
        active_ctx->uc_mcontext.mc_r13 = frame->r13;
        active_ctx->uc_mcontext.mc_r14 = frame->r14;
        active_ctx->uc_mcontext.mc_r15 = frame->r15;
        active_ctx->uc_mcontext.mc_rax =
            from_restored_frame ? frame->num
                                : (frame->error == 0 ? frame->ret0 : static_cast<u64>(frame->error));
        active_ctx->uc_mcontext.mc_rflags =
            from_restored_frame ? frame->rflags
                                : ((frame->rflags & ~1ULL) | (frame->error != 0 ? 1ULL : 0ULL));
    }
    const uintptr_t cur_sp = active_ctx->uc_mcontext.mc_rsp != 0
                                 ? static_cast<uintptr_t>(active_ctx->uc_mcontext.mc_rsp)
                                 : reinterpret_cast<uintptr_t>(&local_ctx);
    const bool oonstack =
        has_altstack && sigstk.ss_sp != nullptr &&
        (cur_sp - reinterpret_cast<uintptr_t>(sigstk.ss_sp)) < sigstk.ss_size;

    std::memcpy(&active_ctx->uc_sigmask, &old_mask, sizeof(old_mask));
    active_ctx->uc_stack = sigstk;
    active_ctx->uc_stack.ss_flags = has_altstack ? (oonstack ? SsOnStack : 0) : SsDisable;
    active_ctx->uc_mcontext.mc_onstack = oonstack ? 1 : 0;
    active_ctx->uc_mcontext.mc_flags = 0;
    active_ctx->uc_mcontext.mc_cs = UserCsSelector;
    active_ctx->uc_mcontext.mc_ss = UserSsSelector;
    active_ctx->uc_mcontext.mc_len = sizeof(Mcontext);
    if (from_restored_frame && td.pcb_restore_fp) {
        std::memcpy(active_ctx->uc_mcontext.mc_fpstate, td.pcb_fp_save, sizeof(td.pcb_fp_save));
        active_ctx->uc_mcontext.mc_fpformat = McFpFmtXmm;
        active_ctx->uc_mcontext.mc_ownedfp = McFpOwnedFpu;
    } else {
        CaptureFpState(active_ctx->uc_mcontext);
    }
    active_ctx->uc_mcontext.mc_fsbase = td.pcb_fsbase;
    active_ctx->uc_mcontext.mc_gsbase = td.pcb_gsbase;

    ActiveSigReturn sigret{};
    sigret.ctx = active_ctx;
    sigret.has_host_ctx = (host_ucontext != nullptr);
    sigret.orig_rip = active_ctx->uc_mcontext.mc_rip;
    sigret.orig_rsp = active_ctx->uc_mcontext.mc_rsp;
    sigret.saved_in_kernel = td.td_in_kernel.load(std::memory_order_acquire);
    sigret.saved_frame = td.td_frame;
    sigret.saved_caller = g_guest_caller_address;
    sigret.prev = td.td_active_sigret;
    td.td_active_sigret = &sigret;

    if (setjmp(sigret.jmp) == 0) {
        Siginfo local_info{};
        Siginfo* active_info = info_ptr != nullptr ? info_ptr : &local_info;
        if (info_ptr == nullptr) {
            local_info._si_signo = sig;
            local_info._si_code = SiLwp;
            local_info._si_pid = proc->p_pid;
            local_info._si_addr = reinterpret_cast<void*>(active_ctx->uc_mcontext.mc_rip);
        } else {
            active_info->_si_signo = sig;
        }
        if ((act.flags & SaSigInfo) != 0) {
            auto fn = reinterpret_cast<void PS4_SYSV_ABI (*)(s32, Siginfo*, Ucontext*)>(act.handler);
            fn(sig, active_info, active_ctx);
        } else {
            // FreeBSD sendsig passes (sig, si_code, &uc, si_addr) in (rdi, rsi, rdx, rcx).
            auto fn =
                reinterpret_cast<void PS4_SYSV_ABI (*)(s32, s64, Ucontext*, void*)>(act.handler);
            fn(sig, static_cast<s64>(active_info->_si_code), active_ctx, active_info->_si_addr);
        }
    }

    td.td_frame = sigret.saved_frame;
    g_guest_caller_address = sigret.saved_caller;
    td.td_active_sigret = sigret.prev;

    if (host_ucontext != nullptr) {
        Platform::SyncHostContextFromGuest(*active_ctx, host_ucontext);
    }

    // Restore sigmask from uc_sigmask (matches FreeBSD sys_sigreturn).
    {
        ScopedInKernel guard{td};
        std::scoped_lock lk{td.td_lock};
        std::memcpy(&td.td_sigmask, &active_ctx->uc_sigmask, sizeof(td.td_sigmask));
        td.td_sigmask.bits[0] &= SigCantMask0;
        SignotifyLocked(td);
    }
    return true;
}

// Matches kernel.c cursig (kernel.c:749976) + ast signal delivery loop (kernel.c:826103).
void DeliverPendingSignals(KThread& td, Siginfo* info_ptr, Ucontext* ctx_ptr, void* host_ucontext,
                           SyscallFrame* frame) {
    if (td.td_proc == nullptr) {
        return;
    }

    for (;;) {
        s32 sig = 0;
        {
            ScopedInKernel guard{td};
            std::scoped_lock lk{td.td_lock};
            for (size_t w = 0; w < 4; ++w) {
                const u32 deliverable = td.td_sigpending.bits[w] & ~td.td_sigmask.bits[w];
                if (deliverable != 0) {
                    const u32 bit_idx = static_cast<u32>(std::countr_zero(deliverable));
                    td.td_sigpending.bits[w] &= ~(1u << bit_idx);
                    sig = static_cast<s32>(w * 32 + bit_idx + 1);
                    break;
                }
            }
            if (sig == 0) {
                td.td_flags.fetch_and(~TdfNeedSigChk, std::memory_order_release);
                return;
            }
        }

        DeliverSingleSignal(td, sig, info_ptr, ctx_ptr, host_ucontext, frame);
    }
}

} // namespace

KThread::KThread() : td_sleepqueue(SleepqAlloc()) {
    UmtxThreadInit(*this);
}

KThread::~KThread() {
    UmtxThreadFini(*this);
    if (td_sleepqueue != nullptr) {
        SleepqFree(td_sleepqueue);
        td_sleepqueue = nullptr;
    }
}

KThread& CurThread(Proc& proc) {
    if (!g_curthread) {
        auto td = std::make_shared<KThread>();
        td->td_tid = proc.next_tid.fetch_add(1, std::memory_order_relaxed);
        td->td_proc = &proc;
        td->native_thread.AttachCurrent();
        {
            std::scoped_lock lk{proc.p_threads_mtx};
            proc.p_threads.push_back(td);
        }
        g_curthread = std::move(td);
        g_curthread_raw = g_curthread.get();
    }
    return *g_curthread;
}

KThread& CurThread() {
    return CurThread(CurProc());
}

KThread& AttachCurThread(s32 tid) {
    Proc& proc = CurProc();
    if (!g_curthread) {
        auto td = std::make_shared<KThread>();
        td->td_tid = tid;
        td->td_proc = &proc;
        td->native_thread.AttachCurrent();
        {
            std::scoped_lock lk{proc.p_threads_mtx};
            proc.p_threads.push_back(td);
        }
        g_curthread = std::move(td);
        g_curthread_raw = g_curthread.get();
    } else if (g_curthread->td_tid != tid) {
        g_curthread->td_tid = tid;
    }
    return *g_curthread;
}

std::shared_ptr<KThread> TdFind(Proc& proc, s32 tid) {
    std::scoped_lock lk{proc.p_threads_mtx};
    for (const auto& td : proc.p_threads) {
        if (td && td->td_tid == tid) {
            return td;
        }
    }
    return nullptr;
}

// Matches kernel.c sys_sigaltstack (0xffffffff823eee50)
KernelError SysSigaltstack(KThread& td, const StackT* ss, StackT* oss) {
    StackT local_oss{};
    {
        std::scoped_lock lk{td.td_lock};

        const bool has_altstack =
            (td.td_pflags.load(std::memory_order_acquire) & TdpAltStack) != 0;
        const uintptr_t cur_sp = td.td_frame != nullptr
                                     ? static_cast<uintptr_t>(td.td_frame->guest_rsp)
                                     : reinterpret_cast<uintptr_t>(&local_oss);
        const bool on_stack = has_altstack && td.td_sigstk.ss_sp != nullptr &&
                              (cur_sp - reinterpret_cast<uintptr_t>(td.td_sigstk.ss_sp)) <
                                  td.td_sigstk.ss_size;

        if (oss != nullptr) {
            local_oss = td.td_sigstk;
            local_oss.ss_flags = has_altstack ? (on_stack ? SsOnStack : 0) : SsDisable;
        }
        if (ss != nullptr) {
            if (on_stack) {
                return KernelError::Perm;
            }
            if ((static_cast<u32>(ss->ss_flags) & ~static_cast<u32>(SsDisable)) != 0) {
                return KernelError::Inval;
            }
            if ((ss->ss_flags & SsDisable) != 0) {
                td.td_pflags.fetch_and(~TdpAltStack, std::memory_order_release);
                td.td_sigstk.ss_flags = SsDisable;
            } else {
                if (ss->ss_size < MinSigStkSz) {
                    return KernelError::NoMem;
                }
                td.td_sigstk = *ss;
                td.td_pflags.fetch_or(TdpAltStack, std::memory_order_release);
            }
        }
    }

    if (oss != nullptr) {
        *oss = local_oss;
    }
    return KernelError::Ok;
}

// Matches kernel.c kern_sigprocmask (0xffffffff823ed440)
KernelError KernSigprocmask(KThread& td, s32 how, SigSet* set, SigSet* oset, u32 flags) {
    std::scoped_lock lk{td.td_lock};
    if (oset != nullptr) {
        *oset = td.td_sigmask;
    }
    if (set == nullptr) {
        return KernelError::Ok;
    }

    switch (how) {
    case SigBlock:
        set->bits[0] &= SigCantMask0;
        for (size_t i = 0; i < 4; ++i) {
            td.td_sigmask.bits[i] |= set->bits[i];
        }
        return KernelError::Ok;
    case SigUnblock:
        for (size_t i = 0; i < 4; ++i) {
            td.td_sigmask.bits[i] &= ~set->bits[i];
        }
        SignotifyLocked(td);
        return KernelError::Ok;
    case SigSetMask:
        set->bits[0] &= SigCantMask0;
        if ((flags & 1) == 0) {
            td.td_sigmask = *set;
        } else {
            td.td_sigmask.bits[0] = set->bits[0];
        }
        SignotifyLocked(td);
        return KernelError::Ok;
    default:
        return KernelError::Inval;
    }
}

// Matches kernel.c sys_sigprocmask (0xffffffff823ed8f0)
KernelError SysSigprocmask(KThread& td, s32 how, const SigSet* set, SigSet* oset) {
    SigSet local_set{};
    SigSet local_oset{};
    SigSet* set_ptr = nullptr;
    SigSet* oset_ptr = oset != nullptr ? &local_oset : nullptr;
    if (set != nullptr) {
        local_set = *set;
        set_ptr = &local_set;
    }

    const KernelError error = KernSigprocmask(td, how, set_ptr, oset_ptr, 0);
    if (oset != nullptr && error == KernelError::Ok) {
        *oset = local_oset;
    }
    return error;
}

// Matches kernel.c kern_sigsuspend / sys_sigsuspend (0xffffffff823ee4c0)
KernelError SysSigsuspend(KThread& td, const SigSet* sigmask) {
    if (sigmask == nullptr) {
        return KernelError::Fault;
    }
    auto& proc = *td.td_proc;
    {
        std::scoped_lock lk{td.td_lock};
        td.td_oldsigmask = td.td_sigmask;
        td.td_pflags.fetch_or(TdpOldMask, std::memory_order_release);
        td.td_sigmask = *sigmask;
        td.td_sigmask.bits[0] &= SigCantMask0;
        SignotifyLocked(td);
    }

    void* const wchan = &proc.p_sigacts;
    for (;;) {
        SleepqLock(wchan);
        SleepqAdd(wchan, nullptr, "pause", SleepqSleep | SleepqInterruptible, 0);
        const KernelError err = SleepqWaitSig(wchan, 0);
        if (err != KernelError::Ok) {
            bool has_deliverable = false;
            {
                std::scoped_lock lk{td.td_lock};
                for (size_t i = 0; i < 4; ++i) {
                    if ((td.td_sigpending.bits[i] & ~td.td_sigmask.bits[i]) != 0) {
                        has_deliverable = true;
                        break;
                    }
                }
            }
            if (has_deliverable || (td.td_flags.load(std::memory_order_acquire) & TdfNeedSigChk) != 0) {
                break;
            }
        }
    }

    // AstDeliverSignals() on syscall exit delivers pending signals under the suspended mask
    // (consuming TdpOldMask into uc_sigmask) and restores td_oldsigmask if none ran.
    return KernelError::Intr;
}

// Matches kernel.c sys_sigpending (0xffffffff823ee2b0)
KernelError SysSigpending(KThread& td, SigSet* set) {
    if (set == nullptr) {
        return KernelError::Fault;
    }
    std::scoped_lock lk{td.td_lock};
    *set = td.td_sigpending;
    return KernelError::Ok;
}

// Matches kernel.c sys_sigwait (0xffffffff823ed980) + kern_sigtimedwait (0xffffffff823eda70)
SyscallResult SysSigwait(KThread& td, const SigSet* set, s32* sig) {
    if (set == nullptr || sig == nullptr) {
        return SyscallResult::Ok(static_cast<u64>(ToErrno(KernelError::Fault)));
    }
    SigSet wait_set = *set;
    wait_set.bits[0] &= SigCantMask0;

    auto try_consume = [&]() -> s32 {
        std::scoped_lock lk{td.td_lock};
        for (size_t w = 0; w < 4; ++w) {
            const u32 match = td.td_sigpending.bits[w] & wait_set.bits[w];
            if (match != 0) {
                const u32 bit_idx = static_cast<u32>(std::countr_zero(match));
                td.td_sigpending.bits[w] &= ~(1u << bit_idx);
                return static_cast<s32>(w * 32 + bit_idx + 1);
            }
        }
        return 0;
    };

    void* const wchan = &td.td_sigwait_set;
    for (;;) {
        if (const s32 found = try_consume(); found != 0) {
            *sig = found;
            return SyscallResult::Ok(0);
        }

        SleepqLock(wchan);
        {
            std::scoped_lock lk{td.td_lock};
            for (size_t w = 0; w < 4; ++w) {
                const u32 match = td.td_sigpending.bits[w] & wait_set.bits[w];
                if (match != 0) {
                    const u32 bit_idx = static_cast<u32>(std::countr_zero(match));
                    td.td_sigpending.bits[w] &= ~(1u << bit_idx);
                    SleepqRelease(wchan);
                    *sig = static_cast<s32>(w * 32 + bit_idx + 1);
                    return SyscallResult::Ok(0);
                }
            }
            td.td_sigwait_set = wait_set;
        }
        SleepqAdd(wchan, nullptr, "sigwait", SleepqSleep | SleepqInterruptible, 0);
        const KernelError err = SleepqWaitSig(wchan, 0);
        {
            std::scoped_lock lk{td.td_lock};
            td.td_sigwait_set = {};
        }

        if (const s32 found = try_consume(); found != 0) {
            *sig = found;
            return SyscallResult::Ok(0);
        }
        if (err == KernelError::Restart) {
            return SyscallResult::Err(KernelError::Restart);
        }
        if (err != KernelError::Ok) {
            return SyscallResult::Ok(static_cast<u64>(ToErrno(err)));
        }
    }
}

// Matches kernel.c kern_sigaction (0xffffffff823ecd50)
KernelError KernSigaction(KThread& td, s32 sig, const SigAction* act, SigAction* oact) {
    const u32 sig_idx = static_cast<u32>(sig - 1);
    if (sig_idx >= MaxSignals) {
        return KernelError::Inval;
    }

    Proc& proc = *td.td_proc;
    bool discard_pending = false;
    {
        std::scoped_lock lk{proc.p_sigacts_mtx};
        if (oact != nullptr) {
            *oact = proc.p_sigacts[sig_idx];
        }
        if (act == nullptr) {
            return KernelError::Ok;
        }
        if ((sig == SigKill || sig == SigStop) && act->handler != 0) {
            return KernelError::Inval;
        }

        SigAction sanitized = *act;
        sanitized.flags &= SaKnownMask;
        sanitized.mask.bits[0] &= SigCantMask0;
        proc.p_sigacts[sig_idx] = sanitized;
        discard_pending = (sanitized.handler == SigIgn) ||
                          (sanitized.handler == SigDfl && IsDefaultIgnoredSignal(sig));
    }

    // Matches kernel.c:750436 sigqueue_delete_proc: discard pending ignored signals across threads.
    if (discard_pending) {
        const size_t word = sig_idx >> 5;
        const u32 bit = 1u << (sig_idx & 31);
        std::vector<std::shared_ptr<KThread>> threads;
        {
            std::scoped_lock lk{proc.p_threads_mtx};
            threads = proc.p_threads;
        }
        for (const auto& t : threads) {
            if (!t) {
                continue;
            }
            std::scoped_lock lk{t->td_lock};
            t->td_sigpending.bits[word] &= ~bit;
        }
    }
    return KernelError::Ok;
}

// Matches kernel.c sys_sigaction (0xffffffff823ed090)
KernelError SysSigaction(KThread& td, s32 sig, const SigAction* act, SigAction* oact) {
    SigAction local_act{};
    SigAction local_oact{};
    const SigAction* act_ptr = nullptr;
    SigAction* oact_ptr = oact != nullptr ? &local_oact : nullptr;
    if (act != nullptr) {
        local_act = *act;
        act_ptr = &local_act;
    }

    const KernelError error = KernSigaction(td, sig, act_ptr, oact_ptr);
    if (oact != nullptr && error == KernelError::Ok) {
        *oact = local_oact;
    }
    return error;
}

// Matches kernel.c sys_sigreturn (0xffffffff8227aa20)
KernelError SysSigreturn(KThread& td, const void* ucp) {
    if (ucp == nullptr) {
        return KernelError::Fault;
    }

    Ucontext uc{};
    std::memcpy(&uc, ucp, sizeof(uc));

    const auto& mc = uc.uc_mcontext;
    if (td.td_frame != nullptr &&
        ((td.td_frame->rflags ^ mc.mc_rflags) & 0xffffffffffdab22aULL) != 0) {
        return KernelError::Inval;
    }
    if (static_cast<u32>(mc.mc_flags) > 3) {
        return KernelError::Inval;
    }
    if (mc.mc_cs != 0 && (mc.mc_cs & 3) != 3) {
        return KernelError::Inval;
    }
    if (mc.mc_fpformat != 0 && mc.mc_fpformat != McFpFmtNoDev && mc.mc_fpformat != McFpFmtXmm) {
        return KernelError::Inval;
    }
    if (mc.mc_fpformat == McFpFmtXmm && mc.mc_ownedfp != McFpOwnedNone &&
        mc.mc_ownedfp != McFpOwnedFpu && mc.mc_ownedfp != McFpOwnedPcb) {
        return KernelError::Inval;
    }

    if (mc.mc_fsbase != 0 && mc.mc_fsbase != td.pcb_fsbase) {
        td.pcb_fsbase = mc.mc_fsbase;
        SetTcbBase(reinterpret_cast<void*>(td.pcb_fsbase));
    }
    if (mc.mc_gsbase != 0) {
        td.pcb_gsbase = mc.mc_gsbase;
    }

    SigSet new_mask{};
    std::memcpy(&new_mask, &uc.uc_sigmask, sizeof(new_mask));
    KernSigprocmask(td, SigSetMask, &new_mask, nullptr, 0);

    // If returning from an active host-signal delivery (or unmodified AstDeliverSignals frame),
    // copy uc into the active context and unwind back to DeliverPendingSignals.
    if (ActiveSigReturn* sigret = td.td_active_sigret; sigret != nullptr) {
        const bool unwind_to_signal_return =
            sigret->has_host_ctx ||
            (mc.mc_rip == sigret->orig_rip && mc.mc_rsp == sigret->orig_rsp);
        if (unwind_to_signal_return) {
            if (sigret->ctx != nullptr) {
                *sigret->ctx = uc;
            }
            td.td_in_kernel.store(sigret->saved_in_kernel, std::memory_order_release);
            std::longjmp(sigret->jmp, 1);
        }
    }

    if (mc.mc_rip == 0 || mc.mc_rsp == 0) {
        return KernelError::Inval;
    }

    if (td.td_active_sigret != nullptr) {
        td.td_active_sigret = td.td_active_sigret->prev;
    }

    const void* fxstate = nullptr;
    if (mc.mc_fpformat == McFpFmtXmm && mc.mc_ownedfp != McFpOwnedNone) {
        std::memcpy(td.pcb_fp_save, mc.mc_fpstate, sizeof(td.pcb_fp_save));
        u32 mxcsr = 0;
        std::memcpy(&mxcsr, td.pcb_fp_save + 24, sizeof(mxcsr));
        mxcsr &= 0xffbfu;
        std::memcpy(td.pcb_fp_save + 24, &mxcsr, sizeof(mxcsr));
        fxstate = td.pcb_fp_save;
    }

    if (td.td_frame != nullptr) {
        SyscallFrame& frame = *td.td_frame;
        frame.num = mc.mc_rax;
        frame.rbx = mc.mc_rbx;
        frame.rcx = mc.mc_rcx;
        frame.args[2] = mc.mc_rdx;
        frame.args[1] = mc.mc_rsi;
        frame.args[0] = mc.mc_rdi;
        frame.rbp = mc.mc_rbp;
        frame.guest_rsp = mc.mc_rsp;
        frame.args[4] = mc.mc_r8;
        frame.args[5] = mc.mc_r9;
        frame.args[3] = mc.mc_r10;
        frame.r11 = mc.mc_r11;
        frame.r12 = mc.mc_r12;
        frame.r13 = mc.mc_r13;
        frame.r14 = mc.mc_r14;
        frame.r15 = mc.mc_r15;
        frame.guest_next_rip = mc.mc_rip;
        frame.rflags = mc.mc_rflags;
        frame.restore_context = 1;
        td.pcb_restore_fp = (fxstate != nullptr);
        return KernelError::Ok;
    }

    td.td_in_kernel.store(0, std::memory_order_release);

    const Platform::GuestContext ctx{
        .rax = mc.mc_rax,
        .rbx = mc.mc_rbx,
        .rcx = mc.mc_rcx,
        .rdx = mc.mc_rdx,
        .rsi = mc.mc_rsi,
        .rdi = mc.mc_rdi,
        .rbp = mc.mc_rbp,
        .rsp = mc.mc_rsp,
        .r8 = mc.mc_r8,
        .r9 = mc.mc_r9,
        .r10 = mc.mc_r10,
        .r11 = mc.mc_r11,
        .r12 = mc.mc_r12,
        .r13 = mc.mc_r13,
        .r14 = mc.mc_r14,
        .r15 = mc.mc_r15,
        .rip = mc.mc_rip,
        .rflags = mc.mc_rflags,
    };
    Platform::RestoreGuestContext(ctx, fxstate);
}

// Matches kernel.c sys_sysarch (0xffffffff8220ec70)
KernelError SysSysarch(KThread& td, u32 op, void* parms) {
    if (op < 2) {
        return KernelError::Inval;
    }

    constexpr u32 I386GetFsBase = 7;
    constexpr u32 I386SetFsBase = 8;
    constexpr u32 I386GetGsBase = 9;
    constexpr u32 I386SetGsBase = 10;
    constexpr u32 Amd64GetFsBase = 0x80;
    constexpr u32 Amd64SetFsBase = 0x81;
    constexpr u32 Amd64GetGsBase = 0x82;
    constexpr u32 Amd64SetGsBase = 0x83;

    switch (op) {
    case I386GetFsBase: {
        if (parms == nullptr) {
            return KernelError::Fault;
        }
        const u32 base = static_cast<u32>(td.pcb_fsbase);
        std::memcpy(parms, &base, sizeof(base));
        return KernelError::Ok;
    }
    case I386SetFsBase: {
        if (parms == nullptr) {
            return KernelError::Fault;
        }
        u32 base = 0;
        std::memcpy(&base, parms, sizeof(base));
        td.pcb_fsbase = base;
        SetTcbBase(reinterpret_cast<void*>(td.pcb_fsbase));
        return KernelError::Ok;
    }
    case I386GetGsBase: {
        if (parms == nullptr) {
            return KernelError::Fault;
        }
        const u32 base = static_cast<u32>(td.pcb_gsbase);
        std::memcpy(parms, &base, sizeof(base));
        return KernelError::Ok;
    }
    case I386SetGsBase: {
        if (parms == nullptr) {
            return KernelError::Fault;
        }
        u32 base = 0;
        std::memcpy(&base, parms, sizeof(base));
        td.pcb_gsbase = base;
        return KernelError::Ok;
    }
    case Amd64GetFsBase: {
        if (parms == nullptr) {
            return KernelError::Fault;
        }
        std::memcpy(parms, &td.pcb_fsbase, sizeof(td.pcb_fsbase));
        return KernelError::Ok;
    }
    case Amd64SetFsBase: {
        if (parms == nullptr) {
            return KernelError::Fault;
        }
        u64 base = 0;
        std::memcpy(&base, parms, sizeof(base));
        if ((base >> 47) != 0) {
            return KernelError::Inval;
        }
        td.pcb_fsbase = base;
        // Guest %fs accesses are patched to %gs, so update the host TCB (GS) base.
        SetTcbBase(reinterpret_cast<void*>(base));
        return KernelError::Ok;
    }
    case Amd64GetGsBase: {
        if (parms == nullptr) {
            return KernelError::Fault;
        }
        std::memcpy(parms, &td.pcb_gsbase, sizeof(td.pcb_gsbase));
        return KernelError::Ok;
    }
    case Amd64SetGsBase: {
        if (parms == nullptr) {
            return KernelError::Fault;
        }
        u64 base = 0;
        std::memcpy(&base, parms, sizeof(base));
        if ((base >> 47) != 0) {
            return KernelError::Inval;
        }
        td.pcb_gsbase = base;
        return KernelError::Ok;
    }
    default:
        return KernelError::Inval;
    }
}

// Matches kernel.c sys_sched_yield (331)
KernelError SysSchedYield(KThread&) {
    std::this_thread::yield();
    return KernelError::Ok;
}

// Matches kernel.c sys_thr_exit (0xffffffff822186e0)
KernelError SysThrExit(KThread& td, s64* state) {
    auto& proc = *td.td_proc;
    if (state != nullptr) {
        std::atomic_ref<s64>(*state).store(1, std::memory_order_seq_cst);
        KernUmtxWake(proc, state, std::numeric_limits<s32>::max(), false);
    }

    {
        std::scoped_lock lk{proc.p_threads_mtx};
        if (proc.p_threads.size() <= 1) {
            return KernelError::Ok;
        }
        std::erase_if(proc.p_threads,
                      [tid = td.td_tid](const std::shared_ptr<KThread>& t) {
                          return t && t->td_tid == tid;
                      });
    }

    {
        std::scoped_lock lk{td.td_lock};
        td.td_exiting = true;
    }

    g_curthread_raw = nullptr;
    std::shared_ptr<KThread> self = std::move(g_curthread);
    if (self) {
        self->native_thread.Exit();
    }
    Platform::ExitCurrentThread();
}

// Matches kernel.c sys_thr_self (0xffffffff8221e880)
KernelError SysThrSelf(KThread& td, s64* out_id) {
    if (out_id == nullptr) {
        return KernelError::Fault;
    }
    *out_id = static_cast<s64>(td.td_tid);
    return KernelError::Ok;
}
// Matches kernel.c tdsendsignal (0xffffffff823f02a0) + tdsigwakeup (0xffffffff823f1030)
void TdSendSignal(Proc& proc, KThread& target, s32 sig) {
    const u32 sig_idx = static_cast<u32>(sig - 1);
    if (sig_idx >= MaxSignals) {
        return;
    }

    SigAction act{};
    {
        std::scoped_lock lk{proc.p_sigacts_mtx};
        act = proc.p_sigacts[sig_idx];
    }

    // Drop ignored signals (SIGKILL/SIGSTOP can never be ignored).
    if (sig != SigKill && sig != SigStop) {
        if (act.handler == SigIgn || (act.handler == SigDfl && IsDefaultIgnoredSignal(sig))) {
            return;
        }
    }

    const size_t word = sig_idx >> 5;
    const u32 bit = 1u << (sig_idx & 31);
    const KernelError intrval =
        (act.flags & SaRestart) != 0 ? KernelError::Restart : KernelError::Intr;

    bool should_wakeup = false;
    uintptr_t forward_handle = 0;
    {
        std::scoped_lock lk{target.td_lock};
        target.td_sigpending.bits[word] |= bit;
        const bool masked = (target.td_sigmask.bits[word] & bit) != 0;
        const bool in_sigwait = (target.td_sigwait_set.bits[word] & bit) != 0;
        if (!masked || in_sigwait) {
            if (!masked) {
                target.td_flags.fetch_or(TdfNeedSigChk, std::memory_order_seq_cst);
            }
            should_wakeup = true;
            if (!masked && !target.td_exiting && &target != g_curthread_raw) {
                forward_handle = target.native_thread.GetHandle();
            }
        }
    }

    if (!should_wakeup) {
        return;
    }

    // Matches tdsigwakeup: abort interruptible sleepq wait, or forward signal to running thread.
    if (target.td_wchan.load(std::memory_order_seq_cst) != nullptr) {
        if ((target.td_flags.load(std::memory_order_acquire) & TdfSintr) != 0) {
            if (SleepqAbort(&target, intrval) != 0) {
                return;
            }
        } else {
            return;
        }
    }
    if (forward_handle != 0) {
        Platform::ForwardSignal(forward_handle);
    }
}

void OnHostSignalInterrupt(const void* host_siginfo, void* host_ucontext) {
    KThread* td = g_curthread_raw;
    if (td == nullptr) {
        return;
    }
    // Defer delivery if interrupted while inside a kernel syscall (ast() handles it on exit).
    if (td->td_in_kernel.load(std::memory_order_acquire) != 0) {
        return;
    }
    if ((td->td_flags.load(std::memory_order_acquire) & TdfNeedSigChk) == 0) {
        return;
    }

    Ucontext guest_ctx{};
    Platform::FillGuestUcontextFromHost(guest_ctx, host_siginfo, host_ucontext);

    Siginfo guest_info{};
    guest_info._si_code = SiLwp;
    guest_info._si_pid = td->td_proc != nullptr ? td->td_proc->p_pid : 0;
    guest_info._si_addr = reinterpret_cast<void*>(guest_ctx.uc_mcontext.mc_rip);

    DeliverPendingSignals(*td, &guest_info, &guest_ctx, host_ucontext, nullptr);
}

bool DeliverHostException(s32 guest_sig, s32 guest_si_code, s32 guest_si_errno,
                          const void* host_siginfo, void* host_ucontext) {
    KThread* td = g_curthread_raw;
    if (td == nullptr) {
        return false;
    }
    const u32 sig_idx = static_cast<u32>(guest_sig - 1);
    if (sig_idx >= MaxSignals) {
        return false;
    }
    {
        ScopedInKernel guard{*td};
        std::scoped_lock lk{td->td_lock};
        if ((td->td_sigmask.bits[sig_idx >> 5] & (1u << (sig_idx & 31))) != 0) {
            return false;
        }
    }

    Ucontext guest_ctx{};
    Platform::FillGuestUcontextFromHost(guest_ctx, host_siginfo, host_ucontext);

    Siginfo guest_info{};
    guest_info._si_signo = guest_sig;
    guest_info._si_errno = guest_si_errno;
    guest_info._si_code = guest_si_code;
    const u64 fault_addr = guest_ctx.uc_mcontext.mc_addr != 0 ? guest_ctx.uc_mcontext.mc_addr
                                                              : guest_ctx.uc_mcontext.mc_rip;
    guest_info._si_addr = reinterpret_cast<void*>(fault_addr);

    return DeliverSingleSignal(*td, guest_sig, &guest_info, &guest_ctx, host_ucontext, nullptr);
}

// Matches kernel.c ast (kernel.c:826103) signal delivery & TDP_OLDMASK restore on syscall exit.
void AstDeliverSignals(SyscallFrame* frame) {
    KThread* td = g_curthread_raw;
    if (td == nullptr) {
        return;
    }
    for (;;) {
        if ((td->td_flags.load(std::memory_order_acquire) & TdfNeedSigChk) != 0) {
            DeliverPendingSignals(*td, nullptr, nullptr, nullptr, frame);
        }
        if ((td->td_pflags.load(std::memory_order_acquire) & TdpOldMask) != 0) {
            ScopedInKernel guard{*td};
            std::scoped_lock lk{td->td_lock};
            if ((td->td_pflags.fetch_and(~TdpOldMask, std::memory_order_acq_rel) & TdpOldMask) !=
                0) {
                td->td_sigmask = td->td_oldsigmask;
                td->td_sigmask.bits[0] &= SigCantMask0;
                SignotifyLocked(*td);
            }
        }
        if ((td->td_flags.load(std::memory_order_acquire) & TdfNeedSigChk) == 0) {
            break;
        }
    }
}

// Matches kernel.c sys_thr_kill (0xffffffff8221e280)
KernelError SysThrKill(KThread& cur_td, s64 id, s32 sig) {
    auto& proc = *cur_td.td_proc;

    if (id == -1) {
        if (sig != 0 && static_cast<u32>(sig - 1) >= MaxSignals) {
            return KernelError::Inval;
        }

        std::vector<std::shared_ptr<KThread>> targets;
        {
            std::scoped_lock lk{proc.p_threads_mtx};
            targets.reserve(proc.p_threads.size());
            for (const auto& t : proc.p_threads) {
                if (t && t.get() != &cur_td) {
                    targets.push_back(t);
                }
            }
        }
        if (targets.empty()) {
            return KernelError::Srch;
        }
        if (sig != 0) {
            for (const auto& t : targets) {
                TdSendSignal(proc, *t, sig);
            }
        }
        return KernelError::Ok;
    }

    auto td2 = TdFind(proc, static_cast<s32>(id));
    if (!td2) {
        return KernelError::Srch;
    }
    if (sig == 0) {
        return KernelError::Ok;
    }
    if (static_cast<u32>(sig - 1) >= MaxSignals) {
        return KernelError::Inval;
    }

    TdSendSignal(proc, *td2, sig);
    return KernelError::Ok;
}

// Matches kernel.c sys_thr_set_name (0xffffffff8221ed50)
KernelError SysThrSetName(KThread& td, s64 id, const char* name) {
    auto& proc = *td.td_proc;
    char kname[0x20]{};
    if (name != nullptr) {
        const size_t len = strnlen(name, sizeof(kname));
        if (len >= sizeof(kname)) {
            return KernelError::NameTooLong;
        }
        std::memcpy(kname, name, len + 1);
    }

    if (id == -1) {
        std::scoped_lock lk{proc.p_threads_mtx};
        proc.p_comm = kname;
        return KernelError::Ok;
    }

    auto td2 = TdFind(proc, static_cast<s32>(id));
    if (!td2) {
        return KernelError::Srch;
    }

    {
        std::scoped_lock lk{td2->td_lock};
        td2->td_name = kname;
    }
    if (td2.get() == g_curthread_raw) {
        Common::SetCurrentThreadName(kname);
    }
    return KernelError::Ok;
}

// Matches kernel.c pri_to_rtp (0xffffffff8228aca0)
void PriToRtp(KThread& td, RtPrio* rtp) {
    std::scoped_lock lk{td.td_lock};
    const u16 base_class = td.td_pri_class & static_cast<u16>(~RtpPrioFifoBit);
    if (static_cast<u16>(base_class - RtpPrioRealtime) < 3u) {
        rtp->prio = td.td_base_user_pri;
    }
    rtp->type = td.td_pri_class;
}

// Matches kernel.c rtp_to_pri (0xffffffff8228ace0)
KernelError RtpToPri(const RtPrio* rtp, KThread& td) {
    const u16 base_class = rtp->type & static_cast<u16>(~RtpPrioFifoBit);
    u16 newpri = 0;

    if (base_class == RtpPrioIdle) {
        if (rtp->prio != 0x3c0) {
            return KernelError::Inval;
        }
        newpri = 0x3c0;
    } else if (base_class == RtpPrioNormal) {
        newpri = rtp->prio;
        if ((newpri & 0xff80) != 0x300) {
            return KernelError::Inval;
        }
    } else if (base_class == RtpPrioRealtime) {
        newpri = rtp->prio;
        if (static_cast<u16>(newpri - 0x100) > 0x1ff) {
            // Non-system cred cannot use 0x380..0x3bf priority band.
            return KernelError::Inval;
        }
    } else {
        return KernelError::Inval;
    }

    std::scoped_lock lk{td.td_lock};
    td.td_pri_class = rtp->type;
    td.td_base_user_pri = newpri;
    td.td_user_pri = newpri;
    td.td_priority = newpri;
    return KernelError::Ok;
}

// Matches kernel.c sys_rtprio_thread (0xffffffff8228aa50)
KernelError SysRtprioThread(KThread& cur_td, s32 function, s32 lwpid, RtPrio* rtp) {
    auto& proc = *cur_td.td_proc;
    RtPrio local_rtp{};
    if (function == RtpSet) {
        if (rtp == nullptr) {
            return KernelError::Fault;
        }
        local_rtp = *rtp;
    }

    KThread* target_td = nullptr;
    std::shared_ptr<KThread> target_ref;

    if (lwpid == 0 || lwpid == cur_td.td_tid) {
        target_td = &cur_td;
    } else {
        target_ref = TdFind(proc, lwpid);
        if (!target_ref) {
            return KernelError::Srch;
        }
        target_td = target_ref.get();
    }

    if (function == RtpSet) {
        if (local_rtp.type == RtpPrioNormal) {
            return KernelError::Inval;
        }
        return RtpToPri(&local_rtp, *target_td);
    }

    if (function == RtpLookup) {
        if (rtp == nullptr) {
            return KernelError::Fault;
        }
        PriToRtp(*target_td, &local_rtp);
        *rtp = local_rtp;
        return KernelError::Ok;
    }

    return KernelError::Inval;
}

// Matches kernel.c sys_cpuset_getaffinity (0xffffffff82459eb0)
KernelError SysCpusetGetAffinity(KThread& cur_td, s32 level, s32 which, s64 id, u64 cpusetsize,
                                 void* mask) {
    auto& proc = *cur_td.td_proc;
    if (cpusetsize < sizeof(u64) || cpusetsize > 2 * sizeof(u64)) {
        return KernelError::Range;
    }
    if (mask == nullptr) {
        return KernelError::Fault;
    }

    constexpr s32 CpuLevelRoot = 1;
    constexpr s32 CpuLevelCpuset = 2;
    constexpr s32 CpuLevelWhich = 3;

    constexpr s32 CpuWhichTid = 1;
    constexpr s32 CpuWhichPid = 2;
    constexpr s32 CpuWhichCpuset = 3;

    if (level < CpuLevelRoot || level > CpuLevelWhich) {
        return KernelError::Inval;
    }

    u64 result_mask = DefaultCpuAffinityMask;

    switch (which) {
    case CpuWhichTid: {
        KThread* target = &cur_td;
        std::shared_ptr<KThread> target_ref;
        if (id != -1 && id != cur_td.td_tid) {
            target_ref = TdFind(proc, static_cast<s32>(id));
            if (!target_ref) {
                return KernelError::Srch;
            }
            target = target_ref.get();
        }
        if (level == CpuLevelWhich) {
            std::scoped_lock lk{target->td_lock};
            result_mask = target->td_cpuset_mask;
        }
        break;
    }
    case CpuWhichPid: {
        if (id != -1 && id != proc.p_pid) {
            return KernelError::Srch;
        }
        if (level == CpuLevelWhich) {
            std::scoped_lock lk{proc.p_threads_mtx};
            u64 combined = 0;
            for (const auto& td : proc.p_threads) {
                if (td) {
                    std::scoped_lock tlk{td->td_lock};
                    combined |= td->td_cpuset_mask;
                }
            }
            result_mask = combined != 0 ? combined : DefaultCpuAffinityMask;
        }
        break;
    }
    case CpuWhichCpuset:
        break;
    default:
        return KernelError::Inval;
    }

    std::memset(mask, 0, cpusetsize);
    std::memcpy(mask, &result_mask, sizeof(result_mask));
    return KernelError::Ok;
}

// Matches kernel.c sys_cpuset_setaffinity (0xffffffff8245a1e0)
KernelError SysCpusetSetAffinity(KThread& cur_td, s32 level, s32 which, s64 id, u64 cpusetsize,
                                 const void* mask) {
    auto& proc = *cur_td.td_proc;
    if (cpusetsize < sizeof(u64) || cpusetsize > 2 * sizeof(u64)) {
        return KernelError::Range;
    }
    if (mask == nullptr) {
        return KernelError::Fault;
    }

    u64 new_mask = 0;
    std::memcpy(&new_mask, mask, sizeof(new_mask));
    if (cpusetsize > sizeof(u64)) {
        const auto* extra = static_cast<const u8*>(mask) + sizeof(u64);
        for (size_t i = 0; i < cpusetsize - sizeof(u64); ++i) {
            if (extra[i] != 0) {
                return KernelError::Inval;
            }
        }
    }

    if ((new_mask & ~DefaultCpuAffinityMask) != 0) {
        return KernelError::Perm;
    }
    if (new_mask == 0) {
        return KernelError::Inval;
    }

    constexpr s32 CpuLevelRoot = 1;
    constexpr s32 CpuLevelCpuset = 2;
    constexpr s32 CpuLevelWhich = 3;

    constexpr s32 CpuWhichTid = 1;
    constexpr s32 CpuWhichPid = 2;
    constexpr s32 CpuWhichCpuset = 3;

    if (level < CpuLevelRoot || level > CpuLevelWhich) {
        return KernelError::Inval;
    }

    switch (which) {
    case CpuWhichTid: {
        KThread* target = &cur_td;
        std::shared_ptr<KThread> target_ref;
        if (id != -1 && id != cur_td.td_tid) {
            target_ref = TdFind(proc, static_cast<s32>(id));
            if (!target_ref) {
                return KernelError::Srch;
            }
            target = target_ref.get();
        }
        std::scoped_lock lk{target->td_lock};
        target->td_cpuset_mask = new_mask;
        return KernelError::Ok;
    }
    case CpuWhichPid: {
        if (id != -1 && id != proc.p_pid) {
            return KernelError::Srch;
        }
        std::scoped_lock lk{proc.p_threads_mtx};
        for (const auto& td : proc.p_threads) {
            if (td) {
                std::scoped_lock tlk{td->td_lock};
                td->td_cpuset_mask = new_mask;
            }
        }
        return KernelError::Ok;
    }
    case CpuWhichCpuset:
        return KernelError::Ok;
    default:
        return KernelError::Inval;
    }
}

namespace {

struct ThrStartContext {
    std::shared_ptr<KThread> td;
    u64 start_func{};
    u64 arg{};
};

using ThreadFuncReturn = std::invoke_result_t<ThreadFunc, void*>;

ThreadFuncReturn ThrStartEntry(void* raw_ctx) {
    auto ctx = std::unique_ptr<ThrStartContext>{static_cast<ThrStartContext*>(raw_ctx)};
    auto td = std::move(ctx->td);
    const u64 start_func = ctx->start_func;
    const u64 arg = ctx->arg;
    ctx.reset();

    g_curthread = td;
    g_curthread_raw = td.get();
    SCOPE_EXIT {
        if (g_curthread_raw != nullptr) {
            if (Proc* proc = td->td_proc; proc != nullptr) {
                std::scoped_lock lk{proc->p_threads_mtx};
                std::erase_if(proc->p_threads,
                              [&](const auto& t) { return t.get() == td.get(); });
            }
            {
                std::scoped_lock lk{td->td_lock};
                td->td_exiting = true;
            }
            g_curthread_raw = nullptr;
            g_curthread.reset();
        }
    };

    if (td->pcb_fsbase != 0) {
        SetTcbBase(reinterpret_cast<void*>(td->pcb_fsbase));
    }
    if (!td->td_name.empty()) {
        Common::SetCurrentThreadName(td->td_name.c_str());
    }

    using GuestEntry = void PS4_SYSV_ABI (*)(u64);
    reinterpret_cast<GuestEntry>(start_func)(arg);
    return {};
}

// Matches kernel.c create_thread (0xffffffff822182d0)
KernelError CreateThread(Proc& proc, u64 start_func, u64 arg, u64 stack_base, u64 stack_size,
                         u64 tls_base, s64* child_tid, s64* parent_tid, RtPrio* rtp,
                         const std::string& name) {
    constexpr size_t MaxThreadsPerProc = 1024;
    {
        std::scoped_lock lk{proc.p_threads_mtx};
        if (proc.p_threads.size() >= MaxThreadsPerProc) {
            return KernelError::ProcLim;
        }
    }

    if (rtp != nullptr) {
        if (rtp->type == RtpPrioNormal) {
            rtp->prio = 0;
        } else if (rtp->type == RtpPrioRealtime ||
                   rtp->type == (RtpPrioRealtime | RtpPrioFifoBit)) {
            if (rtp->prio > 0x2ff) {
                return KernelError::Inval;
            }
        } else {
            return KernelError::Inval;
        }
    }

    if (tls_base >= 0x0000800000000000ULL) {
        return KernelError::Inval;
    }

    KThread& cur_td = CurThread(proc);
    auto newtd = std::make_shared<KThread>();
    newtd->td_tid = proc.next_tid.fetch_add(1, std::memory_order_relaxed);
    newtd->td_proc = &proc;
    newtd->pcb_fsbase = tls_base;
    newtd->td_name = name;

    {
        std::scoped_lock lk{cur_td.td_lock};
        newtd->td_sigmask = cur_td.td_sigmask;
        newtd->td_pri_class = cur_td.td_pri_class;
        newtd->td_base_user_pri = cur_td.td_base_user_pri;
        newtd->td_user_pri = cur_td.td_user_pri;
        newtd->td_priority = cur_td.td_priority;
        newtd->td_cpuset_mask = cur_td.td_cpuset_mask;
    }

    // Matches kernel.c:438328: create_thread ignores rtp_to_pri's return value (RTP_PRIO_NORMAL
    // sets rtp->prio = 0 above, which rtp_to_pri rejects when not in the 0x300 normal band).
    if (rtp != nullptr && !(cur_td.td_pri_class == RtpPrioNormal && rtp->type == RtpPrioNormal)) {
        (void)RtpToPri(rtp, *newtd);
    }

    if (child_tid != nullptr) {
        *child_tid = static_cast<s64>(newtd->td_tid);
    }
    if (parent_tid != nullptr) {
        *parent_tid = static_cast<s64>(newtd->td_tid);
    }

    {
        std::scoped_lock lk{proc.p_threads_mtx};
        proc.p_threads.push_back(newtd);
    }

    auto* start_ctx = new ThrStartContext{
        .td = newtd,
        .start_func = start_func,
        .arg = arg,
    };

    NativeStack guest_stack{};
    const NativeStack* stack_ptr = nullptr;
    if (stack_base != 0 && stack_size != 0) {
        const u64 stack_top = (stack_base + stack_size) & ~u64{0xf};
        guest_stack = NativeStack{
            .stack_pointer = reinterpret_cast<void*>(stack_top),
            .stack_limit = reinterpret_cast<void*>(stack_base),
            .stack_base = reinterpret_cast<void*>(stack_base + stack_size),
        };
        stack_ptr = &guest_stack;
    }

    const int ret = newtd->native_thread.Create(ThrStartEntry, start_ctx, stack_ptr);
    if (ret != 0) {
        delete start_ctx;
        std::scoped_lock lk{proc.p_threads_mtx};
        std::erase(proc.p_threads, newtd);
        LOG_ERROR(Core, "create_thread: NativeThread::Create failed with {}", ret);
        return KernelError::NoMem;
    }

    return KernelError::Ok;
}

} // namespace

// Matches kernel.c kern_thr_new (0xffffffff82218730)
KernelError KernThrNew(Proc& proc, const ThrParam& param) {
    RtPrio trtp{};
    RtPrio* rtp_ptr = nullptr;
    if (param.rtp != nullptr) {
        trtp = *param.rtp;
        rtp_ptr = &trtp;
    }

    std::string tname;
    if (param.name != nullptr) {
        constexpr size_t MaxThrNameLen = 0x20;
        const size_t len = strnlen(param.name, MaxThrNameLen);
        if (len >= MaxThrNameLen) {
            return KernelError::NameTooLong;
        }
        tname.assign(param.name, len);
    }

    return CreateThread(proc, param.start_func, param.arg, param.stack_base, param.stack_size,
                        param.tls_base, param.child_tid, param.parent_tid, rtp_ptr, tname);
}

// Matches kernel.c sys_thr_new (0xffffffff822186a0)
KernelError SysThrNew(KThread& td, const void* param, s32 param_size) {
    auto& proc = *td.td_proc;
    if (param_size < 0 || static_cast<size_t>(param_size) > sizeof(ThrParam)) {
        return KernelError::Inval;
    }
    if (param == nullptr && param_size > 0) {
        return KernelError::Fault;
    }

    ThrParam local_param{};
    if (param_size > 0) {
        std::memcpy(&local_param, param, static_cast<size_t>(param_size));
    }
    return KernThrNew(proc, local_param);
}

} // namespace Core
