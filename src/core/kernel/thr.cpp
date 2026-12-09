// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include <atomic>
#include <bit>
#include <cstddef>
#include <cstring>
#include <limits>
#include <type_traits>

#include "common/arch.h"
#include "common/assert.h"
#include "common/logging/log.h"
#include "common/scope_exit.h"
#include "common/thread.h"
#include "core/kernel/proc.h"
#include "core/kernel/platform.h"
#include "core/kernel/sleepqueue.h"
#include "core/kernel/syscalls.h"
#include "core/kernel/thr.h"
#include "core/kernel/umtx.h"
#include "core/tls.h"

namespace Core {

namespace {

// Matches kernel.c sendsig sigframe layout (0xffffffff8227a660).
struct alignas(16) SigFrame {
    u64 sf_ahu{};   // 0x000: catcher
    u8 pad[0x38]{}; // 0x008..0x03f
    Ucontext sf_uc{};
    Siginfo sf_si{};
};
static_assert(sizeof(SigFrame) == 0x590);
static_assert(offsetof(SigFrame, sf_ahu) == 0x00);
static_assert(offsetof(SigFrame, sf_uc) == 0x40);
static_assert(offsetof(SigFrame, sf_si) == 0x540);

constexpr u32 SigCantMask0 = 0xfffefeffu; // ~(SIGKILL | SIGSTOP)

constexpr s32 SigKill = 9;
constexpr s32 SigUrg = 16;
constexpr s32 SigStop = 17;
constexpr s32 SigCont = 19;
constexpr s32 SigChld = 20;
constexpr s32 SigIo = 23;
constexpr s32 SigWinch = 28;
constexpr s32 SigInfo = 29;
constexpr s32 SiLwp = 0x10007;

thread_local std::unique_ptr<KThread> g_curthread;
thread_local KThread* g_curthread_raw = nullptr;

bool IsDefaultIgnoredSignal(s32 sig) {
    return sig == SigUrg || sig == SigCont || sig == SigChld || sig == SigIo || sig == SigWinch ||
           sig == SigInfo;
}

void SignotifyLocked(KThread& td) {
    SigSet proc_sigs{};
    if (Proc* proc = td.td_proc) {
        std::scoped_lock plk{proc->p_sigqueue_mtx};
        proc_sigs = proc->p_sigqueue.sq_signals;
    }
    for (size_t i = 0; i < 4; ++i) {
        const u32 pending = td.td_sigqueue.sq_signals.bits[i] | proc_sigs.bits[i];
        if ((pending & ~td.td_sigmask.bits[i]) != 0) {
            td.td_flags.fetch_or(TdFlags::NeedSigChk, std::memory_order_seq_cst);
            return;
        }
    }
}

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
    mc.mc_fpformat = McFpFmt::Xmm;
    mc.mc_ownedfp = McFpOwned::Fpu;
#else
    mc.mc_fpformat = McFpFmt::NoDev;
    mc.mc_ownedfp = McFpOwned::None;
#endif
}

// Matches kernel.c sendsig (0xffffffff8227a660).
void SendSig(KThread& td, u64 catcher, SigActionFlags flags, s32 sig, Siginfo* info_ptr,
             const SigSet& mask, Ucontext* ctx_ptr, void* host_ucontext, SyscallFrame* frame) {
    Proc* proc = td.td_proc;

    StackT sigstk{};
    bool has_altstack = false;
    {
        ScopedInKernel guard{td};
        std::scoped_lock lk{td.td_lock};
        sigstk = td.td_sigstk;
        has_altstack = True(td.td_pflags.load(std::memory_order_acquire) & TdPFlags::AltStack);
    }

    SigFrame sf{};
    const bool from_restored_frame = (!ctx_ptr && frame && frame->restore_context != 0);
    if (ctx_ptr) {
        sf.sf_uc = *ctx_ptr;
    } else if (frame) {
        sf.sf_uc.uc_mcontext.mc_rip =
            frame->guest_next_rip != 0 ? frame->guest_next_rip : frame->guest_rip;
        sf.sf_uc.uc_mcontext.mc_rsp = frame->guest_rsp;
        sf.sf_uc.uc_mcontext.mc_rdi = frame->args[0];
        sf.sf_uc.uc_mcontext.mc_rsi = frame->args[1];
        sf.sf_uc.uc_mcontext.mc_rdx = from_restored_frame
                                          ? frame->args[2]
                                          : (frame->error == 0 ? frame->ret1 : frame->args[2]);
        sf.sf_uc.uc_mcontext.mc_rcx = frame->rcx;
        sf.sf_uc.uc_mcontext.mc_r8 = frame->args[4];
        sf.sf_uc.uc_mcontext.mc_r9 = frame->args[5];
        sf.sf_uc.uc_mcontext.mc_r10 = frame->args[3];
        sf.sf_uc.uc_mcontext.mc_r11 = frame->r11;
        sf.sf_uc.uc_mcontext.mc_rbx = frame->rbx;
        sf.sf_uc.uc_mcontext.mc_rbp = frame->rbp;
        sf.sf_uc.uc_mcontext.mc_r12 = frame->r12;
        sf.sf_uc.uc_mcontext.mc_r13 = frame->r13;
        sf.sf_uc.uc_mcontext.mc_r14 = frame->r14;
        sf.sf_uc.uc_mcontext.mc_r15 = frame->r15;
        sf.sf_uc.uc_mcontext.mc_rax =
            from_restored_frame
                ? frame->num
                : (frame->error == 0 ? frame->ret0 : static_cast<u64>(frame->error));
        sf.sf_uc.uc_mcontext.mc_rflags =
            from_restored_frame ? frame->rflags
                                : ((frame->rflags & ~1ULL) | (frame->error != 0 ? 1ULL : 0ULL));
    }

    const uintptr_t orig_rsp = static_cast<uintptr_t>(sf.sf_uc.uc_mcontext.mc_rsp);
    const bool oonstack = has_altstack && sigstk.ss_sp &&
                          (orig_rsp - reinterpret_cast<uintptr_t>(sigstk.ss_sp)) < sigstk.ss_size;

    std::memcpy(&sf.sf_uc.uc_sigmask, &mask, sizeof(mask));
    sf.sf_uc.uc_stack = sigstk;
    sf.sf_uc.uc_stack.ss_flags = has_altstack
                                     ? (oonstack ? SigStackFlags::OnStack : SigStackFlags::None)
                                     : SigStackFlags::Disable;
    sf.sf_uc.uc_mcontext.mc_onstack = oonstack ? 1 : 0;
    sf.sf_uc.uc_mcontext.mc_flags = 0;
    sf.sf_uc.uc_mcontext.mc_cs = UserCsSelector;
    sf.sf_uc.uc_mcontext.mc_ss = UserSsSelector;
    sf.sf_uc.uc_mcontext.mc_len = sizeof(Mcontext);
    if (from_restored_frame && td.pcb_restore_fp) {
        std::memcpy(sf.sf_uc.uc_mcontext.mc_fpstate, td.pcb_fp_save, sizeof(td.pcb_fp_save));
        sf.sf_uc.uc_mcontext.mc_fpformat = McFpFmt::Xmm;
        sf.sf_uc.uc_mcontext.mc_ownedfp = McFpOwned::Fpu;
    } else {
        CaptureFpState(sf.sf_uc.uc_mcontext);
    }
    sf.sf_uc.uc_mcontext.mc_fsbase = td.pcb_fsbase;
    sf.sf_uc.uc_mcontext.mc_gsbase = td.pcb_gsbase;

    uintptr_t sp_raw = 0;
    if (!oonstack && has_altstack && True(flags & SigActionFlags::OnStack)) {
        sp_raw = reinterpret_cast<uintptr_t>(sigstk.ss_sp) + sigstk.ss_size - sizeof(SigFrame);
    } else {
        // Reserve 128-byte SysV red zone below guest RSP plus SigFrame (0x80 + 0x590 = 0x610).
        sp_raw = orig_rsp - 0x610;
    }
    auto* sfp = reinterpret_cast<SigFrame*>(sp_raw & ~uintptr_t{0xf});

    Siginfo local_info{};
    if (!info_ptr) {
        local_info._si_signo = sig;
        local_info._si_code = SiLwp;
        local_info._si_pid = proc->p_pid;
        local_info._si_addr = reinterpret_cast<void*>(sf.sf_uc.uc_mcontext.mc_rip);
    } else {
        local_info = *info_ptr;
        local_info._si_signo = sig;
        if (local_info._si_code == 0) {
            local_info._si_code = SiLwp;
            local_info._si_pid = proc->p_pid;
        }
        if (!local_info._si_addr) {
            local_info._si_addr = reinterpret_cast<void*>(sf.sf_uc.uc_mcontext.mc_rip);
        }
    }

    const u64 rdi_val = static_cast<u64>(static_cast<s64>(sig));
    const u64 rdx_val = reinterpret_cast<u64>(sfp) + offsetof(SigFrame, sf_uc);
    u64 rsi_val = 0;
    const u64 rcx_val = reinterpret_cast<u64>(local_info._si_addr);
    if (True(flags & SigActionFlags::SigInfo)) {
        rsi_val = reinterpret_cast<u64>(sfp) + offsetof(SigFrame, sf_si);
        sf.sf_si = local_info;
        sf.sf_si._si_signo = sig;
    } else {
        rsi_val = static_cast<u64>(static_cast<s64>(local_info._si_code));
    }
    sf.sf_ahu = catcher;

    std::memcpy(sfp, &sf, sizeof(sf));

    const u64 tramp_rip = reinterpret_cast<u64>(&SigcodeTrampoline);
    const u64 tramp_rsp = reinterpret_cast<u64>(sfp);

    if (ctx_ptr) {
        ctx_ptr->uc_mcontext.mc_rdi = rdi_val;
        ctx_ptr->uc_mcontext.mc_rsi = rsi_val;
        ctx_ptr->uc_mcontext.mc_rdx = rdx_val;
        ctx_ptr->uc_mcontext.mc_rcx = rcx_val;
        ctx_ptr->uc_mcontext.mc_rsp = tramp_rsp;
        ctx_ptr->uc_mcontext.mc_rip = tramp_rip;
        ctx_ptr->uc_mcontext.mc_rflags &= ~0x500ULL; // Clear TF and DF
        if (host_ucontext) {
            Platform::SyncHostContextFromGuest(*ctx_ptr, host_ucontext);
        }
    } else if (frame) {
        const auto& mc = sf.sf_uc.uc_mcontext;
        frame->num = mc.mc_rax;
        frame->rbx = mc.mc_rbx;
        frame->rbp = mc.mc_rbp;
        frame->args[3] = mc.mc_r10;
        frame->args[4] = mc.mc_r8;
        frame->args[5] = mc.mc_r9;
        frame->r11 = mc.mc_r11;
        frame->r12 = mc.mc_r12;
        frame->r13 = mc.mc_r13;
        frame->r14 = mc.mc_r14;
        frame->r15 = mc.mc_r15;
        frame->args[0] = rdi_val;
        frame->args[1] = rsi_val;
        frame->args[2] = rdx_val;
        frame->rcx = rcx_val;
        frame->guest_rsp = tramp_rsp;
        frame->guest_next_rip = tramp_rip;
        frame->rflags = mc.mc_rflags & ~0x500ULL; // Clear TF and DF
        frame->restore_context = 1;
        td.pcb_restore_fp = false;
    }
}

bool PostSig(KThread& td, s32 sig, Siginfo* info_ptr, Ucontext* ctx_ptr, void* host_ucontext,
             SyscallFrame* frame) {
    Proc* proc = td.td_proc;
    if (!proc) {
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
        if (act.handler != SigIgn && act.handler != SigDfl &&
            True(act.flags & SigActionFlags::ResetHand)) {
            if (sig != SigCont && IsDefaultIgnoredSignal(sig)) {
                proc->ps_sigignore.bits[sig_idx >> 5] |= (1u << (sig_idx & 31));
            }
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
    {
        ScopedInKernel guard{td};
        std::scoped_lock lk{td.td_lock};
        if (True(td.td_pflags.load(std::memory_order_acquire) & TdPFlags::OldMask)) {
            old_mask = td.td_oldsigmask;
            td.td_pflags.fetch_and(~TdPFlags::OldMask, std::memory_order_release);
        } else {
            old_mask = td.td_sigmask;
        }
        for (size_t i = 0; i < 4; ++i) {
            td.td_sigmask.bits[i] |= act.mask.bits[i];
        }
        if (False(act.flags & SigActionFlags::NoDefer)) {
            td.td_sigmask.bits[sig_idx >> 5] |= (1u << (sig_idx & 31));
        }
        td.td_sigmask.bits[0] &= SigCantMask0;
    }

    SendSig(td, act.handler, act.flags, sig, info_ptr, old_mask, ctx_ptr, host_ucontext, frame);
    return true;
}

u32 DeliverPendingSignals(KThread& td, Siginfo* info_ptr, Ucontext* ctx_ptr, void* host_ucontext,
                          SyscallFrame* frame) {
    Proc* proc = td.td_proc;
    if (!proc) {
        return 0;
    }

    u32 delivered = 0;
    for (;;) {
        s32 sig = 0;
        KSigInfo ksi{};
        {
            ScopedInKernel guard{td};
            std::scoped_lock lk{td.td_lock, proc->p_sigqueue_mtx};
            for (size_t w = 0; w < 4; ++w) {
                const u32 pending =
                    td.td_sigqueue.sq_signals.bits[w] | proc->p_sigqueue.sq_signals.bits[w];
                const u32 deliverable = pending & ~td.td_sigmask.bits[w];
                if (deliverable != 0) {
                    sig = w * 32 + std::countr_zero(deliverable) + 1;
                    if (SigQueueGet(td.td_sigqueue, sig, &ksi) == 0) {
                        SigQueueGet(proc->p_sigqueue, sig, &ksi);
                    }
                    break;
                }
            }
            if (sig == 0) {
                td.td_flags.fetch_and(~TdFlags::NeedSigChk, std::memory_order_release);
                return delivered;
            }
        }

        if (PostSig(td, sig, info_ptr ? info_ptr : &ksi.ksi_info, ctx_ptr, host_ucontext, frame)) {
            ++delivered;
        }
    }
}

} // namespace

void SigQueueInit(SigQueue& sq, Proc* proc) {
    sq.sq_signals = {};
    sq.sq_kill = {};
    sq.sq_proc = proc;
    sq.sq_flags = 1;
}

void SigQueueFlush(SigQueue& sq) {
    while (KSigInfo* ksi = sq.sq_list.pop_front()) {
        ksi->ksi_sigq = nullptr;
        if (False(ksi->ksi_flags & KsiFlags::Ext)) {
            if (sq.sq_proc) {
                sq.sq_proc->p_pendingcnt.fetch_sub(1, std::memory_order_relaxed);
            }
            delete ksi;
        }
    }
    sq.sq_signals = {};
    sq.sq_kill = {};
}

KernelError SigQueueAdd(SigQueue& sq, s32 sig, KSigInfo* ksi) {
    const u32 sig_idx = static_cast<u32>(sig - 1);
    const size_t word = sig_idx >> 5;
    const u32 bit = 1u << (sig_idx & 31);

    if (ksi && sig != SigStop && sig != SigKill) {
        if (True(ksi->ksi_flags & KsiFlags::Ins)) {
            if (True(ksi->ksi_flags & KsiFlags::Head)) {
                sq.sq_list.push_front(*ksi);
            } else {
                sq.sq_list.push_back(*ksi);
            }
            ksi->ksi_sigq = &sq;
            sq.sq_signals.bits[word] |= bit;
            return KernelError::Ok;
        }

        KernelError err = KernelError::Again;
        if (!sq.sq_proc ||
            sq.sq_proc->p_pendingcnt.load(std::memory_order_relaxed) < MaxPendingPerProc) {
            auto* node = new KSigInfo{};
            if (sq.sq_proc) {
                sq.sq_proc->p_pendingcnt.fetch_add(1, std::memory_order_relaxed);
            }
            node->ksi_info = ksi->ksi_info;
            node->ksi_info._si_signo = sig;
            node->ksi_flags = ksi->ksi_flags & KsiFlags::CopyMask;
            if (True(ksi->ksi_flags & KsiFlags::Head)) {
                sq.sq_list.push_front(*node);
            } else {
                sq.sq_list.push_back(*node);
            }
            node->ksi_sigq = &sq;
            err = KernelError::Ok;
        }

        if ((ksi->ksi_flags & KsiFlags::CopyMask) == KsiFlags::SigQ) {
            if (err != KernelError::Ok) {
                return err;
            }
            sq.sq_signals.bits[word] |= bit;
            return KernelError::Ok;
        }
        if (err == KernelError::Ok) {
            sq.sq_signals.bits[word] |= bit;
            return KernelError::Ok;
        }
    }

    sq.sq_kill.bits[word] |= bit;
    sq.sq_signals.bits[word] |= bit;
    return KernelError::Ok;
}

s32 SigQueueGet(SigQueue& sq, s32 sig, KSigInfo* si) {
    const u32 sig_idx = static_cast<u32>(sig - 1);
    const size_t word = sig_idx >> 5;
    const u32 bit = 1u << (sig_idx & 31);

    if ((sq.sq_signals.bits[word] & bit) == 0) {
        return 0;
    }

    int count = 0;
    if ((sq.sq_kill.bits[word] & bit) != 0) {
        sq.sq_kill.bits[word] &= ~bit;
        count = 1;
    }

    for (KSigInfo* ksi = sq.sq_list.front(); ksi;) {
        KSigInfo* next = ksi->tqe_next;
        if (ksi->ksi_info._si_signo == sig) {
            if (count == 0) {
                sq.sq_list.remove(*ksi);
                ksi->ksi_sigq = nullptr;
                if (si) {
                    si->ksi_info = ksi->ksi_info;
                    si->ksi_flags = ksi->ksi_flags & KsiFlags::CopyMask;
                }
                if (False(ksi->ksi_flags & KsiFlags::Ext)) {
                    if (sq.sq_proc) {
                        sq.sq_proc->p_pendingcnt.fetch_sub(1, std::memory_order_relaxed);
                    }
                    delete ksi;
                }
                count = 1;
            } else {
                ++count;
                break;
            }
        }
        ksi = next;
    }

    if (count <= 1) {
        sq.sq_signals.bits[word] &= ~bit;
    }
    if (si) {
        si->ksi_info._si_signo = sig;
    }
    return sig;
}

void SigQueueDelete(SigQueue& sq, s32 sig) {
    const u32 sig_idx = static_cast<u32>(sig - 1);
    const size_t word = sig_idx >> 5;
    const u32 bit = 1u << (sig_idx & 31);

    if ((sq.sq_signals.bits[word] & bit) == 0) {
        return;
    }

    for (KSigInfo* ksi = sq.sq_list.front(); ksi;) {
        KSigInfo* next = ksi->tqe_next;
        if (ksi->ksi_info._si_signo == sig) {
            sq.sq_list.remove(*ksi);
            ksi->ksi_sigq = nullptr;
            if (False(ksi->ksi_flags & KsiFlags::Ext)) {
                if (sq.sq_proc) {
                    sq.sq_proc->p_pendingcnt.fetch_sub(1, std::memory_order_relaxed);
                }
                delete ksi;
            }
        }
        ksi = next;
    }

    sq.sq_kill.bits[word] &= ~bit;
    sq.sq_signals.bits[word] &= ~bit;
}

KThread::KThread() : td_sleepqueue(SleepqAlloc()) {
    UmtxThreadInit(*this);
}

KThread::~KThread() {
    if (td_proc && td_plist_prev) {
        std::scoped_lock lk{td_proc->p_threads_mtx};
        if (td_plist_prev) {
            td_proc->p_threads.remove(*this);
            --td_proc->p_numthreads;
        }
    }
    SigQueueFlush(td_sigqueue);
    UmtxThreadFini(*this);
    if (td_sleepqueue) {
        SleepqFree(td_sleepqueue);
        td_sleepqueue = nullptr;
    }
}

KThread& CurThread(Proc& proc) {
    if (!g_curthread) {
        auto td = std::make_unique<KThread>();
        td->td_tid = proc.next_tid.fetch_add(1, std::memory_order_relaxed);
        td->td_proc = &proc;
        SigQueueInit(td->td_sigqueue, &proc);
        td->native_thread.AttachCurrent();
        {
            std::scoped_lock lk{proc.p_threads_mtx};
            proc.p_threads.push_back(*td);
            ++proc.p_numthreads;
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
        auto td = std::make_unique<KThread>();
        td->td_tid = tid;
        td->td_proc = &proc;
        SigQueueInit(td->td_sigqueue, &proc);
        td->native_thread.AttachCurrent();
        {
            std::scoped_lock lk{proc.p_threads_mtx};
            proc.p_threads.push_back(*td);
            ++proc.p_numthreads;
        }
        g_curthread = std::move(td);
        g_curthread_raw = g_curthread.get();
    } else if (g_curthread->td_tid != tid) {
        g_curthread->td_tid = tid;
    }
    return *g_curthread;
}

KThread* TdFindLocked(Proc& proc, s32 tid) {
    for (KThread& td : proc.p_threads) {
        if (td.td_tid == tid) {
            return &td;
        }
    }
    return nullptr;
}

KernelError SysSigaltstack(KThread& td, const StackT* ss, StackT* oss) {
    StackT local_oss{};
    {
        std::scoped_lock lk{td.td_lock};

        const bool has_altstack =
            True(td.td_pflags.load(std::memory_order_acquire) & TdPFlags::AltStack);
        const uintptr_t cur_sp = td.td_frame ? static_cast<uintptr_t>(td.td_frame->guest_rsp)
                                             : reinterpret_cast<uintptr_t>(&local_oss);
        const bool on_stack =
            has_altstack && td.td_sigstk.ss_sp &&
            (cur_sp - reinterpret_cast<uintptr_t>(td.td_sigstk.ss_sp)) < td.td_sigstk.ss_size;

        if (oss) {
            local_oss = td.td_sigstk;
            local_oss.ss_flags = has_altstack
                                     ? (on_stack ? SigStackFlags::OnStack : SigStackFlags::None)
                                     : SigStackFlags::Disable;
        }
        if (ss) {
            if (on_stack) {
                return KernelError::Perm;
            }
            if (True(ss->ss_flags & ~SigStackFlags::Disable)) {
                return KernelError::Inval;
            }
            if (True(ss->ss_flags & SigStackFlags::Disable)) {
                td.td_pflags.fetch_and(~TdPFlags::AltStack, std::memory_order_release);
                td.td_sigstk.ss_flags = SigStackFlags::Disable;
            } else {
                if (ss->ss_size < MinSigStkSz) {
                    return KernelError::NoMem;
                }
                td.td_sigstk = *ss;
                td.td_pflags.fetch_or(TdPFlags::AltStack, std::memory_order_release);
            }
        }
    }

    if (oss) {
        *oss = local_oss;
    }
    return KernelError::Ok;
}

KernelError KernSigprocmask(KThread& td, SigProcMaskHow how, SigSet* set, SigSet* oset, u32 flags) {
    std::scoped_lock lk{td.td_lock};
    if (oset) {
        *oset = td.td_sigmask;
    }
    if (!set) {
        return KernelError::Ok;
    }

    switch (how) {
    case SigProcMaskHow::Block:
        set->bits[0] &= SigCantMask0;
        for (size_t i = 0; i < 4; ++i) {
            td.td_sigmask.bits[i] |= set->bits[i];
        }
        return KernelError::Ok;
    case SigProcMaskHow::Unblock:
        for (size_t i = 0; i < 4; ++i) {
            td.td_sigmask.bits[i] &= ~set->bits[i];
        }
        SignotifyLocked(td);
        return KernelError::Ok;
    case SigProcMaskHow::SetMask:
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

KernelError SysSigprocmask(KThread& td, s32 how, const SigSet* set, SigSet* oset) {
    SigSet local_set{};
    SigSet local_oset{};
    SigSet* set_ptr = nullptr;
    SigSet* oset_ptr = oset ? &local_oset : nullptr;
    if (set) {
        local_set = *set;
        set_ptr = &local_set;
    }

    const KernelError error =
        KernSigprocmask(td, static_cast<SigProcMaskHow>(how), set_ptr, oset_ptr, 0);
    if (oset && error == KernelError::Ok) {
        *oset = local_oset;
    }
    return error;
}

KernelError SysSigsuspend(KThread& td, const SigSet* sigmask) {
    if (!sigmask) {
        return KernelError::Fault;
    }
    auto& proc = *td.td_proc;
    {
        std::scoped_lock lk{td.td_lock};
        td.td_oldsigmask = td.td_sigmask;
        td.td_pflags.fetch_or(TdPFlags::OldMask, std::memory_order_release);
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
            if (True(td.td_flags.load(std::memory_order_acquire) & TdFlags::NeedSigChk)) {
                break;
            }
        }
    }

    return KernelError::Intr;
}

KernelError SysSigpending(KThread& td, SigSet* set) {
    if (!set) {
        return KernelError::Fault;
    }
    auto& proc = *td.td_proc;
    std::scoped_lock lk{td.td_lock, proc.p_sigqueue_mtx};
    for (size_t i = 0; i < 4; ++i) {
        set->bits[i] = td.td_sigqueue.sq_signals.bits[i] | proc.p_sigqueue.sq_signals.bits[i];
    }
    return KernelError::Ok;
}

SyscallResult SysSigwait(KThread& td, const SigSet* set, s32* sig) {
    if (!set || !sig) {
        return SyscallResult::Ok(static_cast<u64>(ToErrno(KernelError::Fault)));
    }
    auto& proc = *td.td_proc;
    SigSet wait_set = *set;
    wait_set.bits[0] &= SigCantMask0;

    auto try_consume_locked = [&]() -> s32 {
        for (size_t w = 0; w < 4; ++w) {
            const u32 pending =
                td.td_sigqueue.sq_signals.bits[w] | proc.p_sigqueue.sq_signals.bits[w];
            const u32 match = pending & wait_set.bits[w];
            if (match != 0) {
                const u32 bit_idx = static_cast<u32>(std::countr_zero(match));
                const s32 found = static_cast<s32>(w * 32 + bit_idx + 1);
                KSigInfo ksi{};
                if (SigQueueGet(td.td_sigqueue, found, &ksi) == 0) {
                    SigQueueGet(proc.p_sigqueue, found, &ksi);
                }
                return found;
            }
        }
        return 0;
    };

    auto try_consume = [&]() -> s32 {
        std::scoped_lock lk{td.td_lock, proc.p_sigqueue_mtx};
        return try_consume_locked();
    };

    void* const wchan = &td.td_sigwait_set;
    for (;;) {
        if (const s32 found = try_consume(); found != 0) {
            *sig = found;
            return SyscallResult::Ok(0);
        }

        SleepqLock(wchan);
        {
            std::scoped_lock lk{td.td_lock, proc.p_sigqueue_mtx};
            if (const s32 found = try_consume_locked(); found != 0) {
                SleepqRelease(wchan);
                *sig = found;
                return SyscallResult::Ok(0);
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

KernelError KernSigaction(KThread& td, s32 sig, const SigAction* act, SigAction* oact) {
    const u32 sig_idx = static_cast<u32>(sig - 1);
    if (sig_idx >= MaxSignals) {
        return KernelError::Inval;
    }

    Proc& proc = *td.td_proc;
    bool discard_pending = false;
    {
        std::scoped_lock lk{proc.p_sigacts_mtx};
        if (oact) {
            *oact = proc.p_sigacts[sig_idx];
        }
        if (!act) {
            return KernelError::Ok;
        }
        if ((sig == SigKill || sig == SigStop) && act->handler != 0) {
            return KernelError::Inval;
        }

        SigAction sanitized = *act;
        sanitized.flags &= SigActionFlags::KnownMask;
        if (sig != SigChld) {
            sanitized.flags &= ~(SigActionFlags::NoCldStop | SigActionFlags::NoCldWait);
        }
        sanitized.mask.bits[0] &= SigCantMask0;
        proc.p_sigacts[sig_idx] = sanitized;
        const size_t word = sig_idx >> 5;
        const u32 bit = 1u << (sig_idx & 31);
        if (sanitized.handler == SigIgn ||
            (sanitized.handler == SigDfl && IsDefaultIgnoredSignal(sig))) {
            discard_pending = true;
            if (sig != SigCont) {
                proc.ps_sigignore.bits[word] |= bit;
            }
        } else {
            proc.ps_sigignore.bits[word] &= ~bit;
        }
    }

    // Discard pending ignored signals across process and threads.
    if (discard_pending) {
        {
            std::scoped_lock plk{proc.p_sigqueue_mtx};
            SigQueueDelete(proc.p_sigqueue, sig);
        }
        std::scoped_lock lk{proc.p_threads_mtx};
        for (KThread& t : proc.p_threads) {
            std::scoped_lock tlk{t.td_lock};
            SigQueueDelete(t.td_sigqueue, sig);
        }
    }
    return KernelError::Ok;
}

KernelError SysSigaction(KThread& td, s32 sig, const SigAction* act, SigAction* oact) {
    SigAction local_act{};
    SigAction local_oact{};
    const SigAction* act_ptr = nullptr;
    SigAction* oact_ptr = oact ? &local_oact : nullptr;
    if (act) {
        local_act = *act;
        act_ptr = &local_act;
    }

    const KernelError error = KernSigaction(td, sig, act_ptr, oact_ptr);
    if (oact && error == KernelError::Ok) {
        *oact = local_oact;
    }
    return error;
}

KernelError SysSigreturn(KThread& td, const void* ucp) {
    if (!ucp) {
        return KernelError::Fault;
    }

    Ucontext uc{};
    std::memcpy(&uc, ucp, sizeof(uc));

    const auto& mc = uc.uc_mcontext;
    if (td.td_frame && ((td.td_frame->rflags ^ mc.mc_rflags) & 0xffffffffffdab22aULL) != 0) {
        return KernelError::Inval;
    }
    if (static_cast<u32>(mc.mc_flags) > 3) {
        return KernelError::Inval;
    }
    if ((mc.mc_cs & 3) != 3) {
        return KernelError::Inval;
    }
    if (mc.mc_fpformat != McFpFmt::NoDev && mc.mc_fpformat != McFpFmt::Xmm) {
        return KernelError::Inval;
    }
    if (mc.mc_fpformat == McFpFmt::Xmm && mc.mc_ownedfp != McFpOwned::None &&
        mc.mc_ownedfp != McFpOwned::Fpu && mc.mc_ownedfp != McFpOwned::Pcb) {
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
    KernSigprocmask(td, SigProcMaskHow::SetMask, &new_mask, nullptr, 0);

    if (mc.mc_rip == 0 || mc.mc_rsp == 0) {
        return KernelError::Inval;
    }

    const void* fxstate = nullptr;
    if (mc.mc_fpformat == McFpFmt::Xmm && mc.mc_ownedfp != McFpOwned::None) {
        std::memcpy(td.pcb_fp_save, mc.mc_fpstate, sizeof(td.pcb_fp_save));
        u32 mxcsr = 0;
        std::memcpy(&mxcsr, td.pcb_fp_save + 24, sizeof(mxcsr));
        mxcsr &= 0xffbfu;
        std::memcpy(td.pcb_fp_save + 24, &mxcsr, sizeof(mxcsr));
        fxstate = td.pcb_fp_save;
    }

    if (td.td_frame) {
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
        td.pcb_restore_fp = fxstate;
        return KernelError::Ok;
    }

    td.td_in_kernel.store(0, std::memory_order_release);
    if (True(td.td_flags.load(std::memory_order_acquire) & TdFlags::NeedSigChk)) {
        if (DeliverPendingSignals(td, nullptr, &uc, nullptr, nullptr) > 0) {
            fxstate = nullptr;
        }
    }

    const Platform::GuestContext ctx{
        .rax = uc.uc_mcontext.mc_rax,
        .rbx = uc.uc_mcontext.mc_rbx,
        .rcx = uc.uc_mcontext.mc_rcx,
        .rdx = uc.uc_mcontext.mc_rdx,
        .rsi = uc.uc_mcontext.mc_rsi,
        .rdi = uc.uc_mcontext.mc_rdi,
        .rbp = uc.uc_mcontext.mc_rbp,
        .rsp = uc.uc_mcontext.mc_rsp,
        .r8 = uc.uc_mcontext.mc_r8,
        .r9 = uc.uc_mcontext.mc_r9,
        .r10 = uc.uc_mcontext.mc_r10,
        .r11 = uc.uc_mcontext.mc_r11,
        .r12 = uc.uc_mcontext.mc_r12,
        .r13 = uc.uc_mcontext.mc_r13,
        .r14 = uc.uc_mcontext.mc_r14,
        .r15 = uc.uc_mcontext.mc_r15,
        .rip = uc.uc_mcontext.mc_rip,
        .rflags = uc.uc_mcontext.mc_rflags,
    };
    Platform::RestoreGuestContext(ctx, fxstate);
}

extern "C" [[noreturn]] void SigcodeReturn(const Ucontext* ucp) asm("_SigcodeReturn");
extern "C" [[noreturn]] void SigcodeReturn(const Ucontext* ucp) {
    KThread& td = CurThread();
    td.td_frame = nullptr;
    const KernelError err = SysSigreturn(td, ucp);
    UNREACHABLE_MSG("SysSigreturn returned error {}", static_cast<s32>(err));
}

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
        if (!parms) {
            return KernelError::Fault;
        }
        const u32 base = static_cast<u32>(td.pcb_fsbase);
        std::memcpy(parms, &base, sizeof(base));
        return KernelError::Ok;
    }
    case I386SetFsBase: {
        if (!parms) {
            return KernelError::Fault;
        }
        u32 base = 0;
        std::memcpy(&base, parms, sizeof(base));
        td.pcb_fsbase = base;
        SetTcbBase(reinterpret_cast<void*>(td.pcb_fsbase));
        return KernelError::Ok;
    }
    case I386GetGsBase: {
        if (!parms) {
            return KernelError::Fault;
        }
        const u32 base = static_cast<u32>(td.pcb_gsbase);
        std::memcpy(parms, &base, sizeof(base));
        return KernelError::Ok;
    }
    case I386SetGsBase: {
        if (!parms) {
            return KernelError::Fault;
        }
        u32 base = 0;
        std::memcpy(&base, parms, sizeof(base));
        td.pcb_gsbase = base;
        return KernelError::Ok;
    }
    case Amd64GetFsBase: {
        if (!parms) {
            return KernelError::Fault;
        }
        std::memcpy(parms, &td.pcb_fsbase, sizeof(td.pcb_fsbase));
        return KernelError::Ok;
    }
    case Amd64SetFsBase: {
        if (!parms) {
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
        if (!parms) {
            return KernelError::Fault;
        }
        std::memcpy(parms, &td.pcb_gsbase, sizeof(td.pcb_gsbase));
        return KernelError::Ok;
    }
    case Amd64SetGsBase: {
        if (!parms) {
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

KernelError SysSchedYield(KThread&) {
    std::this_thread::yield();
    return KernelError::Ok;
}

KernelError SysThrExit(KThread& td, s64* state) {
    auto& proc = *td.td_proc;
    if (state) {
        std::atomic_ref<s64>(*state).store(1, std::memory_order_seq_cst);
        KernUmtxWake(proc, state, std::numeric_limits<s32>::max(), false);
    }

    {
        std::scoped_lock lk{proc.p_threads_mtx};
        if (proc.p_numthreads <= 1) {
            return KernelError::Ok;
        }
        if (td.td_plist_prev) {
            proc.p_threads.remove(td);
            --proc.p_numthreads;
        }
    }

    {
        std::scoped_lock lk{td.td_lock};
        td.td_exiting = true;
    }

    g_curthread_raw = nullptr;
    std::unique_ptr<KThread> self = std::move(g_curthread);
    if (self) {
        self->native_thread.Exit();
        self.reset();
    }
    Platform::ExitCurrentThread();
}

KernelError SysThrSelf(KThread& td, s64* out_id) {
    if (!out_id) {
        return KernelError::Fault;
    }
    *out_id = static_cast<s64>(td.td_tid);
    return KernelError::Ok;
}

KernelError TdSignal(Proc& proc, KThread* target, s32 sig, KSigInfo* ksi) {
    const u32 sig_idx = static_cast<u32>(sig - 1);
    if (sig_idx >= MaxSignals) {
        return KernelError::Inval;
    }

    const size_t word = sig_idx >> 5;
    const u32 bit = 1u << (sig_idx & 31);

    const bool proc_wide = !target;
    std::unique_lock<std::mutex> proc_lk{proc.p_threads_mtx, std::defer_lock};
    if (proc_wide) {
        if (KThread* cur = g_curthread_raw; cur && cur->td_proc == &proc) {
            std::scoped_lock lk{cur->td_lock};
            if ((cur->td_sigmask.bits[word] & bit) == 0) {
                target = cur;
            }
        }
        if (!target) {
            proc_lk.lock();
            for (KThread& t : proc.p_threads) {
                if (!target) {
                    target = &t;
                }
                std::scoped_lock tlk{t.td_lock};
                if ((t.td_sigmask.bits[word] & bit) == 0 && !t.td_exiting) {
                    target = &t;
                    break;
                }
            }
        }
        if (!target) {
            return KernelError::Ok;
        }
    }

    SigAction act{};
    {
        std::scoped_lock lk{proc.p_sigacts_mtx};
        if ((proc.ps_sigignore.bits[word] & bit) != 0) {
            return KernelError::Ok;
        }
        act = proc.p_sigacts[sig_idx];
    }

    const KernelError intrval =
        True(act.flags & SigActionFlags::Restart) ? KernelError::Restart : KernelError::Intr;

    bool should_wakeup = false;
    uintptr_t forward_handle = 0;
    {
        std::scoped_lock lk{target->td_lock};
        KernelError err = KernelError::Ok;
        if (proc_wide) {
            std::scoped_lock plk{proc.p_sigqueue_mtx};
            err = SigQueueAdd(proc.p_sigqueue, sig, ksi);
        } else {
            err = SigQueueAdd(target->td_sigqueue, sig, ksi);
        }
        if (err != KernelError::Ok) {
            return err;
        }
        const bool masked = (target->td_sigmask.bits[word] & bit) != 0;
        const bool in_sigwait = (target->td_sigwait_set.bits[word] & bit) != 0;
        if (!masked || in_sigwait) {
            if (!masked) {
                target->td_flags.fetch_or(TdFlags::NeedSigChk, std::memory_order_seq_cst);
            }
            should_wakeup = true;
            if (!masked && !target->td_exiting && target != g_curthread_raw) {
                forward_handle = target->native_thread.GetHandle();
            }
        }
    }

    if (!should_wakeup) {
        return KernelError::Ok;
    }

    // Abort interruptible sleepq wait, or forward signal to running thread.
    if (target->td_wchan.load(std::memory_order_seq_cst)) {
        if (True(target->td_flags.load(std::memory_order_acquire) & TdFlags::Sintr)) {
            if (SleepqAbort(target, intrval) != 0) {
                return KernelError::Ok;
            }
        } else {
            return KernelError::Ok;
        }
    }
    if (forward_handle != 0) {
        Platform::ForwardSignal(forward_handle);
    }
    return KernelError::Ok;
}

void AstInterrupt(const void* host_siginfo, void* host_ucontext) {
    KThread* td = g_curthread_raw;
    if (!td) {
        return;
    }
    // Defer delivery if interrupted while inside a kernel syscall
    if (td->td_in_kernel.load(std::memory_order_acquire) != 0) {
        return;
    }
    if (False(td->td_flags.load(std::memory_order_acquire) & TdFlags::NeedSigChk)) {
        return;
    }

    Ucontext guest_ctx{};
    Platform::FillGuestUcontextFromHost(guest_ctx, host_siginfo, host_ucontext);

    DeliverPendingSignals(*td, nullptr, &guest_ctx, host_ucontext, nullptr);
}

bool TrapSignal(s32 guest_sig, s32 guest_si_code, s32 guest_si_errno, const void* host_siginfo,
                void* host_ucontext) {
    KThread* td = g_curthread_raw;
    if (!td) {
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

    return PostSig(*td, guest_sig, &guest_info, &guest_ctx, host_ucontext, nullptr);
}

void Ast(SyscallFrame* frame) {
    KThread* td = g_curthread_raw;
    if (!td) {
        return;
    }
    for (;;) {
        if (True(td->td_flags.load(std::memory_order_acquire) & TdFlags::NeedSigChk)) {
            DeliverPendingSignals(*td, nullptr, nullptr, nullptr, frame);
        }
        if (True(td->td_pflags.load(std::memory_order_acquire) & TdPFlags::OldMask)) {
            ScopedInKernel guard{*td};
            std::scoped_lock lk{td->td_lock};
            if (True(td->td_pflags.fetch_and(~TdPFlags::OldMask, std::memory_order_acq_rel) &
                     TdPFlags::OldMask)) {
                td->td_sigmask = td->td_oldsigmask;
                td->td_sigmask.bits[0] &= SigCantMask0;
                SignotifyLocked(*td);
            }
        }
        if (False(td->td_flags.load(std::memory_order_acquire) & TdFlags::NeedSigChk)) {
            break;
        }
    }
}

KernelError SysThrKill(KThread& cur_td, s64 id, s32 sig) {
    auto& proc = *cur_td.td_proc;

    KSigInfo ksi{};
    ksi.ksi_info._si_signo = sig;
    ksi.ksi_info._si_code = SiLwp;
    ksi.ksi_info._si_pid = proc.p_pid;

    if (id == -1) {
        if (sig != 0 && static_cast<u32>(sig - 1) >= MaxSignals) {
            return KernelError::Inval;
        }

        std::scoped_lock lk{proc.p_threads_mtx};
        KernelError err = KernelError::Srch;
        for (KThread& t : proc.p_threads) {
            if (&t != &cur_td) {
                err = KernelError::Ok;
                if (sig == 0) {
                    break;
                }
                TdSignal(proc, t, sig, &ksi);
            }
        }
        return err;
    }

    std::scoped_lock lk{proc.p_threads_mtx};
    KThread* td2 = TdFindLocked(proc, static_cast<s32>(id));
    if (!td2) {
        return KernelError::Srch;
    }
    if (sig == 0) {
        return KernelError::Ok;
    }
    if (static_cast<u32>(sig - 1) >= MaxSignals) {
        return KernelError::Inval;
    }

    TdSignal(proc, *td2, sig, &ksi);
    return KernelError::Ok;
}

KernelError SysThrSetName(KThread& td, s64 id, const char* name) {
    auto& proc = *td.td_proc;
    char kname[0x20]{};
    if (name) {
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

    bool is_current = false;
    {
        std::scoped_lock lk{proc.p_threads_mtx};
        KThread* td2 = TdFindLocked(proc, static_cast<s32>(id));
        if (!td2) {
            return KernelError::Srch;
        }
        {
            std::scoped_lock tlk{td2->td_lock};
            td2->td_name = kname;
        }
        is_current = (td2 == g_curthread_raw);
    }
    if (is_current) {
        Common::SetCurrentThreadName(kname);
    }
    return KernelError::Ok;
}

void PriToRtp(KThread& td, RtPrio* rtp) {
    std::scoped_lock lk{td.td_lock};
    const RtpPrio base_class = td.td_pri_class & ~RtpPrio::FifoBit;
    if (base_class == RtpPrio::Realtime || base_class == RtpPrio::Normal ||
        base_class == RtpPrio::Idle) {
        rtp->prio = td.td_base_user_pri;
    }
    rtp->type = td.td_pri_class;
}

KernelError RtpToPri(const RtPrio* rtp, KThread& td) {
    const RtpPrio base_class = rtp->type & ~RtpPrio::FifoBit;
    u16 newpri = 0;

    if (base_class == RtpPrio::Idle) {
        if (rtp->prio != 0x3c0) {
            return KernelError::Inval;
        }
        newpri = 0x3c0;
    } else if (base_class == RtpPrio::Normal) {
        newpri = rtp->prio;
        if ((newpri & 0xff80) != 0x300) {
            return KernelError::Inval;
        }
    } else if (base_class == RtpPrio::Realtime) {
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

KernelError SysRtprioThread(KThread& cur_td, s32 function, s32 lwpid, RtPrio* rtp) {
    auto& proc = *cur_td.td_proc;
    const auto func = static_cast<RtpFunc>(function);

    KThread* target_td = nullptr;
    std::unique_lock<std::mutex> proc_lk{proc.p_threads_mtx, std::defer_lock};

    if (lwpid == 0 || lwpid == cur_td.td_tid) {
        target_td = &cur_td;
    } else {
        proc_lk.lock();
        target_td = TdFindLocked(proc, lwpid);
        if (!target_td) {
            return KernelError::Srch;
        }
    }

    RtPrio local_rtp{};
    if (func == RtpFunc::Set) {
        if (!rtp) {
            return KernelError::Fault;
        }
        local_rtp = *rtp;
        if (local_rtp.type == RtpPrio::Normal) {
            return KernelError::Inval;
        }
        return RtpToPri(&local_rtp, *target_td);
    }

    if (func == RtpFunc::Lookup) {
        if (!rtp) {
            return KernelError::Fault;
        }
        PriToRtp(*target_td, &local_rtp);
        *rtp = local_rtp;
        return KernelError::Ok;
    }

    return KernelError::Inval;
}

KernelError SysCpusetGetAffinity(KThread& cur_td, s32 level, s32 which, s64 id, u64 cpusetsize,
                                 void* mask) {
    auto& proc = *cur_td.td_proc;
    if (cpusetsize < sizeof(u64) || cpusetsize > 2 * sizeof(u64)) {
        return KernelError::Range;
    }
    if (!mask) {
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
        std::unique_lock<std::mutex> proc_lk{proc.p_threads_mtx, std::defer_lock};
        if (id != -1 && id != cur_td.td_tid) {
            proc_lk.lock();
            target = TdFindLocked(proc, static_cast<s32>(id));
            if (!target) {
                return KernelError::Srch;
            }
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
            for (KThread& td : proc.p_threads) {
                std::scoped_lock tlk{td.td_lock};
                combined |= td.td_cpuset_mask;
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

KernelError SysCpusetSetAffinity(KThread& cur_td, s32 level, s32 which, s64 id, u64 cpusetsize,
                                 const void* mask) {
    auto& proc = *cur_td.td_proc;
    if (cpusetsize < sizeof(u64) || cpusetsize > 2 * sizeof(u64)) {
        return KernelError::Range;
    }
    if (!mask) {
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
        std::unique_lock<std::mutex> proc_lk{proc.p_threads_mtx, std::defer_lock};
        if (id != -1 && id != cur_td.td_tid) {
            proc_lk.lock();
            target = TdFindLocked(proc, static_cast<s32>(id));
            if (!target) {
                return KernelError::Srch;
            }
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
        for (KThread& td : proc.p_threads) {
            std::scoped_lock tlk{td.td_lock};
            td.td_cpuset_mask = new_mask;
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
    std::unique_ptr<KThread> td;
    u64 start_func{};
    u64 arg{};
};

void ThrStartEntry(void* raw_ctx) {
    auto ctx = std::unique_ptr<ThrStartContext>{static_cast<ThrStartContext*>(raw_ctx)};
    g_curthread = std::move(ctx->td);
    KThread* td = g_curthread.get();
    g_curthread_raw = td;
    const u64 start_func = ctx->start_func;
    const u64 arg = ctx->arg;
    ctx.reset();

    SCOPE_EXIT {
        if (g_curthread_raw) {
            if (Proc* proc = td->td_proc) {
                std::scoped_lock lk{proc->p_threads_mtx};
                if (td->td_plist_prev) {
                    proc->p_threads.remove(*td);
                    --proc->p_numthreads;
                }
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
}

KernelError CreateThread(Proc& proc, u64 start_func, u64 arg, u64 stack_base, u64 stack_size,
                         u64 tls_base, s64* child_tid, s64* parent_tid, RtPrio* rtp,
                         const std::string& name) {
    constexpr s32 MaxThreadsPerProc = 1024;
    {
        std::scoped_lock lk{proc.p_threads_mtx};
        if (proc.p_numthreads >= MaxThreadsPerProc) {
            return KernelError::ProcLim;
        }
    }

    if (rtp) {
        if (rtp->type == RtpPrio::Normal) {
            rtp->prio = 0;
        } else if (rtp->type == RtpPrio::Realtime ||
                   rtp->type == (RtpPrio::Realtime | RtpPrio::FifoBit)) {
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
    auto newtd = std::make_unique<KThread>();
    newtd->td_tid = proc.next_tid.fetch_add(1, std::memory_order_relaxed);
    newtd->td_proc = &proc;
    SigQueueInit(newtd->td_sigqueue, &proc);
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

    if (rtp && !(cur_td.td_pri_class == RtpPrio::Normal && rtp->type == RtpPrio::Normal)) {
        (void)RtpToPri(rtp, *newtd);
    }

    if (child_tid) {
        *child_tid = static_cast<s64>(newtd->td_tid);
    }
    if (parent_tid) {
        *parent_tid = static_cast<s64>(newtd->td_tid);
    }

    {
        std::scoped_lock lk{proc.p_threads_mtx};
        proc.p_threads.push_back(*newtd);
        ++proc.p_numthreads;
    }

    KThread* newtd_raw = newtd.get();
    auto* start_ctx = new ThrStartContext{
        .td = std::move(newtd),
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

    const int ret = newtd_raw->native_thread.Create(ThrStartEntry, start_ctx, stack_ptr);
    if (ret != 0) {
        delete start_ctx;
        LOG_ERROR(Core, "NativeThread::Create failed with {}", ret);
        return KernelError::NoMem;
    }

    return KernelError::Ok;
}

} // namespace

KernelError KernThrNew(Proc& proc, const ThrParam& param) {
    RtPrio trtp{};
    RtPrio* rtp_ptr = nullptr;
    if (param.rtp) {
        trtp = *param.rtp;
        rtp_ptr = &trtp;
    }

    std::string tname;
    if (param.name) {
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

KernelError SysThrNew(KThread& td, const void* param, s32 param_size) {
    auto& proc = *td.td_proc;
    if (param_size < 0 || static_cast<size_t>(param_size) > sizeof(ThrParam)) {
        return KernelError::Inval;
    }
    if (!param && param_size > 0) {
        return KernelError::Fault;
    }

    ThrParam local_param{};
    if (param_size > 0) {
        std::memcpy(&local_param, param, static_cast<size_t>(param_size));
    }
    return KernThrNew(proc, local_param);
}

} // namespace Core
