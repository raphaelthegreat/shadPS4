// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <atomic>
#include <memory>
#include <mutex>
#include <string>

#include "common/types.h"
#include "core/memory/errno.h"
#include "core/memory/queue.h"
#include "core/thread.h"

namespace Core {

struct ActiveSigReturn;
struct Proc;
struct SleepQueue;
struct UmtxQ;
struct SyscallFrame;
struct SyscallResult;

struct SigSet {
    u32 bits[4]{};
};
static_assert(sizeof(SigSet) == 0x10);

struct SigAction {
    u64 handler{};
    u32 flags{};
    SigSet mask{};
    u32 pad{};
};
static_assert(sizeof(SigAction) == 0x20);
static_assert(offsetof(SigAction, flags) == 0x08);
static_assert(offsetof(SigAction, mask) == 0x0c);

struct Mcontext {
    u64 mc_onstack;
    u64 mc_rdi;
    u64 mc_rsi;
    u64 mc_rdx;
    u64 mc_rcx;
    u64 mc_r8;
    u64 mc_r9;
    u64 mc_rax;
    u64 mc_rbx;
    u64 mc_rbp;
    u64 mc_r10;
    u64 mc_r11;
    u64 mc_r12;
    u64 mc_r13;
    u64 mc_r14;
    u64 mc_r15;
    int mc_trapno;
    u16 mc_fs;
    u16 mc_gs;
    u64 mc_addr;
    int mc_flags;
    u16 mc_es;
    u16 mc_ds;
    u64 mc_err;
    u64 mc_rip;
    u64 mc_cs;
    u64 mc_rflags;
    u64 mc_rsp;
    u64 mc_ss;
    u64 mc_len;
    u64 mc_fpformat;
    u64 mc_ownedfp;
    u64 mc_lbrfrom;
    u64 mc_lbrto;
    u64 mc_aux1;
    u64 mc_aux2;
    u64 mc_fpstate[104];
    u64 mc_fsbase;
    u64 mc_gsbase;
    u64 mc_spare[6];
};
static_assert(sizeof(Mcontext) == 0x480, "Mcontext size must match PS4 ABI (0x480 bytes)");

struct StackT {
    void* ss_sp{};
    std::size_t ss_size{};
    s32 ss_flags{};
    s32 _align{};
};
static_assert(sizeof(StackT) == 0x18);

union Sigval {
    int sival_int;
    void* sival_ptr;
    int sigval_int;
    void* sigval_ptr;
};

struct Siginfo {
    s32 _si_signo;
    s32 _si_errno;
    s32 _si_code;
    s32 _si_pid;
    u32 _si_uid;
    s32 _si_status;
    void* _si_addr;
    union Sigval _si_value;
    union {
        struct {
            s32 _trapno;
        } _fault;
        struct {
            s32 _timerid;
            s32 _overrun;
        } _timer;
        struct {
            s32 _mqd;
        } _mesgq;
        struct {
            s64 _band;
        } _poll;
        struct {
            s64 __spare1__;
            s32 __spare2__[7];
        } __spare__;
    } _reason;
};

struct Ucontext {
    SigSet uc_sigmask;
    int field1_0x10[12];
    Mcontext uc_mcontext;
    Ucontext* uc_link;
    StackT uc_stack;
    int uc_flags;
    int __spare[4];
    int field7_0x4f4[3];
};
static_assert(sizeof(Ucontext) == 0x500, "Ucontext size must match PS4 ABI (0x500 bytes)");
static_assert(offsetof(Ucontext, uc_link) == 0x4c0, "Ucontext UC_COPY_SIZE must be 0x4c0 (1216)");

constexpr size_t MaxSignals = 128;

// Matches FreeBSD / kernel.c sigprocmask how values
constexpr s32 SigBlock = 1;
constexpr s32 SigUnblock = 2;
constexpr s32 SigSetMask = 3;

// Matches FreeBSD / kernel.c amd64 user selectors and mcontext FP constants
constexpr u64 UserCsSelector = 0x43;
constexpr u64 UserSsSelector = 0x3b;
constexpr u64 McFpFmtNoDev = 0x10000;
constexpr u64 McFpFmtXmm = 0x10002;
constexpr u64 McFpOwnedNone = 0x20000;
constexpr u64 McFpOwnedFpu = 0x20001;
constexpr u64 McFpOwnedPcb = 0x20002;

// Default PS4 game CPU affinity mask (7 application cores: CPUs 0..6).
constexpr u64 DefaultCpuAffinityMask = 0x7fULL;

// FreeBSD / Orbis rtprio(2) constants (kernel.c kern_resource.c)
constexpr s32 RtpLookup = 0;
constexpr s32 RtpSet = 1;
constexpr s32 RtpLookupSystem = 2;

constexpr u16 RtpPrioRealtime = 2;
constexpr u16 RtpPrioNormal = 3;
constexpr u16 RtpPrioIdle = 4;
constexpr u16 RtpPrioFifoBit = 8;

constexpr u16 DefaultUserPrio = 700; // 0x2bc (ORBIS_KERNEL_PRIO_FIFO_DEFAULT)

struct RtPrio {
    u16 type{};
    u16 prio{};
};
static_assert(sizeof(RtPrio) == 4);

struct ThrParam {
    u64 start_func{};
    u64 arg{};
    u64 stack_base{};
    u64 stack_size{};
    u64 tls_base{};
    u64 tls_size{};
    s64* child_tid{};
    s64* parent_tid{};
    s32 flags{};
    s32 pad{};
    RtPrio* rtp{};
    const char* name{};
    u64 spare[2]{};
};
static_assert(sizeof(ThrParam) == 0x68);

// Matches FreeBSD / kernel.c td_flags bits (subr_sleepqueue.c / ast)
constexpr u32 TdfSintr = 0x00000008;
constexpr u32 TdfTimeout = 0x00000010;
constexpr u32 TdfSleepAbort = 0x00000080;
constexpr u32 TdfTimofail = 0x00001000;
constexpr u32 TdfSbdry = 0x00002000;
constexpr u32 TdfNeedSuspChk = 0x00008000;
constexpr u32 TdfNeedSigChk = 0x00020000;

// Matches FreeBSD / kernel.c td_pflags bits
constexpr u32 TdpOldMask = 0x00000001;
constexpr u32 TdpAltStack = 0x00000020;
constexpr u32 TdpWakeup = 0x00080000;

// Matches FreeBSD SS_* flags in StackT::ss_flags
constexpr s32 SsOnStack = 1;
constexpr s32 SsDisable = 4;
constexpr u64 MinSigStkSz = 2048;

// Matches FreeBSD / kernel.c td_inhibitors bits
constexpr u32 TdiSleeping = 0x00000002;

// Matches FreeBSD SA_* flags in SigAction::flags
constexpr u32 SaOnStack = 0x00000001;
constexpr u32 SaRestart = 0x00000002;
constexpr u32 SaResetHand = 0x00000004;
constexpr u32 SaNoCldStop = 0x00000008;
constexpr u32 SaNoDefer = 0x00000010;
constexpr u32 SaNoCldWait = 0x00000020;
constexpr u32 SaSigInfo = 0x00000040;
constexpr u32 SaKnownMask =
    SaOnStack | SaRestart | SaResetHand | SaNoCldStop | SaNoDefer | SaNoCldWait | SaSigInfo;

constexpr u64 SigDfl = 0;
constexpr u64 SigIgn = 1;

// Mirrors FreeBSD / Orbis struct thread (kthread in kernel.c).
struct KThread : TailqEntry<KThread> {
    KThread();
    ~KThread();

    s32 td_tid{};
    Proc* td_proc{};
    SigSet td_sigmask{};
    SigSet td_oldsigmask{};
    SigSet td_sigpending{};
    SigSet td_sigwait_set{};
    StackT td_sigstk{nullptr, 0, SsDisable, 0};
    u16 td_pri_class{RtpPrioRealtime};
    u16 td_base_user_pri{DefaultUserPrio};
    u16 td_user_pri{DefaultUserPrio};
    u16 td_priority{DefaultUserPrio};
    std::atomic<u32> td_flags{0};
    std::atomic<u32> td_pflags{0};
    std::atomic<u32> td_in_kernel{0};
    u32 td_inhibitors{};
    s32 td_intrval{};
    s16 td_locks{};
    s32 td_sqqueue{};
    SleepQueue* td_sleepqueue{};
    UmtxQ* td_umtxq{};
    std::atomic<const void*> td_wchan{nullptr};
    const char* td_wmesg{};
    std::atomic<u32> td_park_state{0};
    u64 td_timeout_ns{};
    u64 pcb_fsbase{};
    u64 pcb_gsbase{};
    alignas(16) u8 pcb_fp_save[0x340]{};
    bool pcb_restore_fp{false};
    SyscallFrame* td_frame{nullptr};
    u64 td_cpuset_mask{DefaultCpuAffinityMask};
    bool td_exiting{false};
    ActiveSigReturn* td_active_sigret{nullptr};
    std::string td_name;
    NativeThread native_thread;
    std::mutex td_lock;
};

// Returns the current thread's KThread, lazily creating and attaching one to CurProc() if needed.
KThread& CurThread(Proc& proc);
KThread& CurThread();

// Attaches the current thread to CurProc() with a specific TID (used by HLE pthread startup).
KThread& AttachCurThread(s32 tid);

// Matches kernel.c tdfind(tid, pid) within proc.
std::shared_ptr<KThread> TdFind(Proc& proc, s32 tid);

// Matches kernel.c sys_sigaltstack (53)
KernelError SysSigaltstack(KThread& td, const StackT* ss, StackT* oss);

// Matches kernel.c kern_sigprocmask / sys_sigprocmask (340)
KernelError KernSigprocmask(KThread& td, s32 how, SigSet* set, SigSet* oset, u32 flags);
KernelError SysSigprocmask(KThread& td, s32 how, const SigSet* set, SigSet* oset);

// Matches kernel.c kern_sigsuspend / sys_sigsuspend (341)
KernelError SysSigsuspend(KThread& td, const SigSet* sigmask);

// Matches kernel.c sys_sigpending (343)
KernelError SysSigpending(KThread& td, SigSet* set);

// Matches kernel.c kern_sigaction / sys_sigaction (416)
KernelError KernSigaction(KThread& td, s32 sig, const SigAction* act, SigAction* oact);
KernelError SysSigaction(KThread& td, s32 sig, const SigAction* act, SigAction* oact);

// Matches kernel.c sys_sigreturn (417)
KernelError SysSigreturn(KThread& td, const void* ucp);

// Matches kernel.c sys_sigwait (429)
SyscallResult SysSigwait(KThread& td, const SigSet* set, s32* sig);

// Matches kernel.c sys_sysarch (165)
KernelError SysSysarch(KThread& td, u32 op, void* parms);

// Matches kernel.c sys_sched_yield (331)
KernelError SysSchedYield(KThread& td);

// Matches kernel.c sys_thr_exit (431)
KernelError SysThrExit(KThread& td, s64* state);

// Matches kernel.c sys_thr_self (432)
KernelError SysThrSelf(KThread& td, s64* out_id);

// Matches kernel.c tdsendsignal / tdsigwakeup / sys_thr_kill (433)
void TdSendSignal(Proc& proc, KThread& target, s32 sig);
KernelError SysThrKill(KThread& td, s64 id, s32 sig);

// Called from host SIGUSR1 handler (POSIX) or special user APC (Windows).
void OnHostSignalInterrupt(const void* host_siginfo, void* host_ucontext);

// Called from host fault handler (SIGSEGV/SIGBUS/SIGILL/SIGFPE/SIGTRAP/SIGABRT/SIGSYS or Windows
// VEH).
bool DeliverHostException(s32 guest_sig, s32 guest_si_code, s32 guest_si_errno,
                          const void* host_siginfo, void* host_ucontext);

// Matches FreeBSD ast() / userret() pending signal delivery on syscall exit.
void AstDeliverSignals(SyscallFrame* frame);

// Executes a Core::Sys* kernel function from HLE libkernel with the same boundary semantics as
// DispatchSyscall: tracks td_in_kernel, delivers pending signals / restores TDP_OLDMASK via
// AstDeliverSignals(nullptr) on exit, and restarts on KernelError::Restart.
template <typename Fn>
auto InvokeHleSyscall(Fn&& fn) {
    KThread& td = CurThread();
    for (;;) {
        td.td_in_kernel.fetch_add(1, std::memory_order_acquire);
        auto result = fn();
        bool restart = false;
        if constexpr (std::is_same_v<decltype(result), KernelError>) {
            restart = (result == KernelError::Restart);
        } else {
            restart = (result.error == KernelError::Restart);
        }
        if (td.td_in_kernel.fetch_sub(1, std::memory_order_release) == 1) {
            AstDeliverSignals(nullptr);
        }
        if (!restart) {
            return result;
        }
    }
}

// Matches kernel.c kern_thr_new / sys_thr_new (455)
KernelError KernThrNew(Proc& proc, const ThrParam& param);
KernelError SysThrNew(KThread& td, const void* param, s32 param_size);

// Matches kernel.c sys_thr_set_name (464)
KernelError SysThrSetName(KThread& td, s64 id, const char* name);

// Matches kernel.c pri_to_rtp / rtp_to_pri / sys_rtprio_thread (466)
void PriToRtp(KThread& td, RtPrio* rtp);
KernelError RtpToPri(const RtPrio* rtp, KThread& td);
KernelError SysRtprioThread(KThread& td, s32 function, s32 lwpid, RtPrio* rtp);

// Matches kernel.c sys_cpuset_getaffinity (487) / sys_cpuset_setaffinity (488)
KernelError SysCpusetGetAffinity(KThread& td, s32 level, s32 which, s64 id, u64 cpusetsize,
                                 void* mask);
KernelError SysCpusetSetAffinity(KThread& td, s32 level, s32 which, s64 id, u64 cpusetsize,
                                 const void* mask);

} // namespace Core
