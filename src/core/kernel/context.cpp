// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include <cstring>
#include "common/logging/log.h"
#include "core/kernel/context.h"
#include "core/kernel/syscalls.h"
#include "core/tls.h"

namespace Core {

namespace {

constexpr u32 GetMcClearRet = 1;

constexpr u32 McHasSegs = 1;
constexpr u32 McHasBases = 2;

struct FxSaveArea {
    u16 fcw;
    u16 fsw;
    u8 ftw;
    u8 reserved0;
    u16 fop;
    u64 fip;
    u64 fdp;
    u32 mxcsr;
    u32 mxcsr_mask;
    u8 st[8][16];
    u8 xmm[16][16];
    u8 reserved1[96];
};
static_assert(sizeof(FxSaveArea) == 0x200);
static_assert(offsetof(FxSaveArea, mxcsr) == 0x18);
static_assert(offsetof(FxSaveArea, mxcsr_mask) == 0x1c);
static_assert(offsetof(FxSaveArea, xmm) == 0xa0);

struct XSaveHeader {
    u64 xstate_bv;
    u64 xcomp_bv;
    u64 reserved[6];
};
static_assert(sizeof(XSaveHeader) == 0x40);

struct XSaveState {
    FxSaveArea fxsave;
    XSaveHeader header;
    u8 ymm_hi[16][16];
};
static_assert(sizeof(XSaveState) == 0x340);
static_assert(offsetof(XSaveState, header) == 0x200);

u32 GetMxCsrMask() {
    static const u32 mask = []() -> u32 {
#if defined(__x86_64__)
        alignas(16) FxSaveArea fx{};
        asm volatile("fxsave64 (%0)" : : "r"(&fx) : "memory");
        return fx.mxcsr_mask != 0 ? fx.mxcsr_mask : 0x0000ffbfu;
#else
        return 0x0000ffbfu;
#endif
    }();
    return mask;
}

bool SigOnStack(const KThread& td, u64 sp) {
    if (False(td.td_pflags.load(std::memory_order_relaxed) & TdPFlags::AltStack)) {
        return false;
    }
    const auto base = reinterpret_cast<uintptr_t>(td.td_sigstk.ss_sp);
    return (sp - base) < td.td_sigstk.ss_size;
}

void CaptureFpContext(KThread& td, const SyscallFrame* frame) {
    alignas(16) XSaveState state{};
#if defined(__x86_64__)
    asm volatile("fxsave64 (%0)" : : "r"(&state.fxsave) : "memory");
#endif
    if (frame != nullptr && frame->xmm_save != nullptr) {
        std::memcpy(state.fxsave.xmm, frame->xmm_save, sizeof(state.fxsave.xmm));
    }
    state.header.xstate_bv = 3; // x87 | SSE
    std::memcpy(td.pcb_fp_save, &state, sizeof(state));
}

} // namespace

KernelError GetMcontext(KThread& td, Mcontext* mcp, u32 flags) {
    const SyscallFrame* td_frame = td.td_frame;
    if (!td_frame) {
        LOG_ERROR(Core, "called without an active SyscallFrame");
        return KernelError::Inval;
    }

    {
        std::scoped_lock lk{td.td_lock};
        mcp->mc_onstack = SigOnStack(td, td_frame->guest_rsp) ? 1 : 0;
    }

    mcp->mc_r15 = td_frame->r15;
    mcp->mc_r14 = td_frame->r14;
    mcp->mc_r13 = td_frame->r13;
    mcp->mc_r12 = td_frame->r12;
    mcp->mc_r11 = td_frame->r11;
    mcp->mc_r10 = td_frame->args[3];
    mcp->mc_r9 = td_frame->args[5];
    mcp->mc_r8 = td_frame->args[4];
    mcp->mc_rdi = td_frame->args[0];
    mcp->mc_rsi = td_frame->args[1];
    mcp->mc_rbp = td_frame->rbp;
    mcp->mc_rbx = td_frame->rbx;
    mcp->mc_rcx = td_frame->rcx;

    const u64 tf_rflags = td_frame->rflags;
    mcp->mc_rflags = tf_rflags;
    if ((flags & GetMcClearRet) == 0) {
        mcp->mc_rax = td_frame->num;
        mcp->mc_rdx = td_frame->args[2];
    } else {
        mcp->mc_rax = 0;
        mcp->mc_rflags = tf_rflags & ~1ULL;
        mcp->mc_rdx = 0;
    }

    mcp->mc_rip = td_frame->guest_next_rip;
    mcp->mc_cs = UserCsSelector;
    mcp->mc_rsp = td_frame->guest_rsp;
    mcp->mc_ss = UserSsSelector;
    mcp->mc_ds = 0;
    mcp->mc_es = 0;
    mcp->mc_fs = 0;
    mcp->mc_gs = 0;
    mcp->mc_flags = 0;
    mcp->mc_len = sizeof(Mcontext);

    CaptureFpContext(td, td_frame);
    mcp->mc_ownedfp = McFpOwned::Fpu;
    std::memcpy(mcp->mc_fpstate, td.pcb_fp_save, sizeof(XSaveState));
    mcp->mc_fpformat = McFpFmt::Xmm;

    mcp->mc_fsbase = td.pcb_fsbase;
    mcp->mc_gsbase = td.pcb_gsbase;
    std::memset(mcp->mc_spare, 0, sizeof(mcp->mc_spare));
    return KernelError::Ok;
}

KernelError SetMcontext(KThread& td, Mcontext* ctx) {
    if (ctx->mc_len != sizeof(Mcontext) || static_cast<u32>(ctx->mc_flags) >= 4) {
        return KernelError::Inval;
    }

    SyscallFrame* tp = td.td_frame;
    if (!tp) {
        LOG_ERROR(Core, "called without an active SyscallFrame");
        return KernelError::Inval;
    }

    bool restore_fp = false;
    if (ctx->mc_fpformat != McFpFmt::NoDev) {
        if (ctx->mc_fpformat != McFpFmt::Xmm) {
            return KernelError::Inval;
        }
        if (ctx->mc_ownedfp == McFpOwned::Fpu || ctx->mc_ownedfp == McFpOwned::Pcb) {
            XSaveState state{};
            std::memcpy(&state, ctx->mc_fpstate, sizeof(state));
            state.fxsave.mxcsr &= GetMxCsrMask();
            state.header.xstate_bv &= 7ULL;
            state.header.xcomp_bv = 0;
            state.header.reserved[0] = 0;
            std::memcpy(td.pcb_fp_save, &state, sizeof(state));
            restore_fp = true;
        } else if (ctx->mc_ownedfp != McFpOwned::None) {
            return KernelError::Inval;
        }
    }

    if (ctx->mc_rip == 0 || ctx->mc_rsp == 0) {
        return KernelError::Inval;
    }

    td.pcb_restore_fp = restore_fp;

    tp->r15 = ctx->mc_r15;
    tp->r14 = ctx->mc_r14;
    tp->r13 = ctx->mc_r13;
    tp->r12 = ctx->mc_r12;
    tp->r11 = ctx->mc_r11;
    tp->args[3] = ctx->mc_r10;
    tp->args[5] = ctx->mc_r9;
    tp->args[4] = ctx->mc_r8;
    tp->args[0] = ctx->mc_rdi;
    tp->args[1] = ctx->mc_rsi;
    tp->rbp = ctx->mc_rbp;
    tp->rbx = ctx->mc_rbx;
    tp->args[2] = ctx->mc_rdx;
    tp->rcx = ctx->mc_rcx;
    tp->num = ctx->mc_rax;
    tp->ret0 = ctx->mc_rax;
    tp->ret1 = ctx->mc_rdx;
    tp->guest_next_rip = ctx->mc_rip;
    tp->rflags = (tp->rflags & 0xffffffffffdbb22aULL) | (ctx->mc_rflags & 0x244dd5ULL);
    tp->guest_rsp = ctx->mc_rsp;
    tp->restore_context = 1;

    if ((static_cast<u32>(ctx->mc_flags) & McHasBases) != 0) {
        if (ctx->mc_fsbase != 0 && ctx->mc_fsbase != td.pcb_fsbase) {
            td.pcb_fsbase = ctx->mc_fsbase;
            SetTcbBase(reinterpret_cast<void*>(td.pcb_fsbase));
        }
        td.pcb_gsbase = ctx->mc_gsbase;
    }

    return KernelError::Ok;
}

KernelError SysGetcontext(KThread& td, Ucontext* ucp) {
    if (!ucp) {
        return KernelError::Inval;
    }

    Ucontext uc{};
    const KernelError err = GetMcontext(td, &uc.uc_mcontext, GetMcClearRet);
    if (err != KernelError::Ok) {
        return err;
    }

    {
        std::scoped_lock lk{td.td_lock};
        uc.uc_sigmask = td.td_sigmask;
    }
    std::memset(uc.__spare, 0, sizeof(uc.__spare));
    std::memcpy(ucp, &uc, UcCopySize);
    return KernelError::Ok;
}

KernelError SysSetcontext(KThread& td, const Ucontext* ucp) {
    if (!ucp) {
        return KernelError::Inval;
    }

    Ucontext uc{};
    std::memcpy(&uc, ucp, UcCopySize);

    const KernelError err = SetMcontext(td, &uc.uc_mcontext);
    if (err != KernelError::Ok) {
        return err;
    }

    KernSigprocmask(td, SigProcMaskHow::SetMask, &uc.uc_sigmask, nullptr, 0);
    return KernelError::JustReturn;
}

KernelError SysSwapcontext(KThread& td, Ucontext* oucp, const Ucontext* ucp) {
    if (!oucp || !ucp) {
        return KernelError::Inval;
    }

    Ucontext uc{};
    KernelError err = GetMcontext(td, &uc.uc_mcontext, GetMcClearRet);
    if (err != KernelError::Ok) {
        return err;
    }

    std::memset(uc.__spare, 0, sizeof(uc.__spare));
    {
        std::scoped_lock lk{td.td_lock};
        uc.uc_sigmask = td.td_sigmask;
    }
    std::memcpy(oucp, &uc, UcCopySize);

    std::memcpy(&uc, ucp, UcCopySize);
    err = SetMcontext(td, &uc.uc_mcontext);
    if (err != KernelError::Ok) {
        return err;
    }

    KernSigprocmask(td, SigProcMaskHow::SetMask, &uc.uc_sigmask, nullptr, 0);
    return KernelError::JustReturn;
}

} // namespace Core
