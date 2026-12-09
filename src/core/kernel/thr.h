// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <atomic>
#include <functional>
#include <mutex>
#include <string>
#include <type_traits>

#include "common/enum.h"
#include "common/types.h"
#include "core/kernel/errno.h"
#include "core/kernel/queue.h"
#include "core/thread.h"

namespace Core {

struct Proc;
struct SleepQueue;
struct UmtxQ;
struct SyscallFrame;
struct SyscallResult;

enum class SigProcMaskHow : s32 {
    Block = 1,
    Unblock = 2,
    SetMask = 3,
};

enum class McFpFmt : u64 {
    None = 0,
    NoDev = 0x10000,
    Xmm = 0x10002,
};

enum class McFpOwned : u64 {
    None = 0x20000,
    Fpu = 0x20001,
    Pcb = 0x20002,
};

enum class RtpFunc : s32 {
    Lookup = 0,
    Set = 1,
    LookupSystem = 2,
};

enum class RtpPrio : u16 {
    Realtime = 2,
    Normal = 3,
    Idle = 4,
    FifoBit = 8,
};
DECLARE_ENUM_FLAG_OPERATORS(RtpPrio)

enum class TdFlags : u32 {
    None = 0x00000000,
    Sintr = 0x00000008,
    Timeout = 0x00000010,
    SleepAbort = 0x00000080,
    Timofail = 0x00001000,
    Sbdry = 0x00002000,
    NeedSuspChk = 0x00008000,
    NeedSigChk = 0x00020000,
};
DECLARE_ENUM_FLAG_OPERATORS(TdFlags)

enum class TdPFlags : u32 {
    None = 0x00000000,
    OldMask = 0x00000001,
    AltStack = 0x00000020,
    Wakeup = 0x00080000,
};
DECLARE_ENUM_FLAG_OPERATORS(TdPFlags)

enum class SigStackFlags : s32 {
    None = 0,
    OnStack = 1,
    Disable = 4,
};
DECLARE_ENUM_FLAG_OPERATORS(SigStackFlags)

enum class TdInhibitors : u32 {
    None = 0x00000000,
    Sleeping = 0x00000002,
};
DECLARE_ENUM_FLAG_OPERATORS(TdInhibitors)

enum class SigActionFlags : u32 {
    None = 0x00000000,
    OnStack = 0x00000001,
    Restart = 0x00000002,
    ResetHand = 0x00000004,
    NoCldStop = 0x00000008,
    NoDefer = 0x00000010,
    NoCldWait = 0x00000020,
    SigInfo = 0x00000040,
    KnownMask = OnStack | Restart | ResetHand | NoCldStop | NoDefer | NoCldWait | SigInfo,
};
DECLARE_ENUM_FLAG_OPERATORS(SigActionFlags)

template <typename Enum>
struct AtomicFlags {
    using Raw = std::underlying_type_t<Enum>;
    std::atomic<Raw> raw{0};

    Enum load(std::memory_order order = std::memory_order_seq_cst) const noexcept {
        return static_cast<Enum>(raw.load(order));
    }
    void store(Enum val, std::memory_order order = std::memory_order_seq_cst) noexcept {
        raw.store(static_cast<Raw>(val), order);
    }
    Enum fetch_or(Enum mask, std::memory_order order = std::memory_order_seq_cst) noexcept {
        return static_cast<Enum>(raw.fetch_or(static_cast<Raw>(mask), order));
    }
    Enum fetch_and(Enum mask, std::memory_order order = std::memory_order_seq_cst) noexcept {
        return static_cast<Enum>(raw.fetch_and(static_cast<Raw>(mask), order));
    }
};

struct SigSet {
    u32 bits[4]{};
};
static_assert(sizeof(SigSet) == 0x10);

struct SigAction {
    u64 handler{};
    SigActionFlags flags{SigActionFlags::None};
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
    McFpFmt mc_fpformat;
    McFpOwned mc_ownedfp;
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
    SigStackFlags ss_flags{SigStackFlags::None};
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
static_assert(sizeof(Siginfo) == 0x50, "Siginfo size must match PS4 ABI (0x50 bytes)");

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

constexpr u64 UserCsSelector = 0x43;
constexpr u64 UserSsSelector = 0x3b;

// Default PS4 game CPU affinity mask (7 application cores: CPUs 0..6).
constexpr u64 DefaultCpuAffinityMask = 0x7fULL;

constexpr u16 DefaultUserPrio = 700; // 0x2bc (ORBIS_KERNEL_PRIO_FIFO_DEFAULT)

struct RtPrio {
    RtpPrio type{};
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

constexpr u64 MinSigStkSz = 2048;

constexpr u64 SigDfl = 0;
constexpr u64 SigIgn = 1;

enum class KsiFlags : u32 {
    None = 0,
    Trap = 0x1u,
    Ext = 0x2u,
    Ins = 0x4u,
    SigQ = 0x8u,
    Head = 0x10u,
    CopyMask = Trap | SigQ,
};
DECLARE_ENUM_FLAG_OPERATORS(KsiFlags)

struct SigQueue;

struct KSigInfo : TailqEntry<KSigInfo> {
    Siginfo ksi_info{};
    KsiFlags ksi_flags{KsiFlags::None};
    SigQueue* ksi_sigq{};
};

constexpr s32 MaxPendingPerProc = 128;

struct SigQueue {
    SigSet sq_signals{};
    SigSet sq_kill{};
    Tailq<KSigInfo> sq_list;
    Proc* sq_proc{};
    u32 sq_flags{1};
};

void SigQueueInit(SigQueue& sq, Proc* proc);
void SigQueueFlush(SigQueue& sq);
KernelError SigQueueAdd(SigQueue& sq, s32 sig, KSigInfo* ksi);
s32 SigQueueGet(SigQueue& sq, s32 sig, KSigInfo* ksi);
void SigQueueDelete(SigQueue& sq, s32 sig);

struct alignas(16) KThread : TailqEntry<KThread> {
    KThread();
    ~KThread();

    KThread* td_plist_next{};
    KThread** td_plist_prev{};
    s32 td_tid{};
    Proc* td_proc{};
    SigSet td_sigmask{};
    SigSet td_oldsigmask{};
    SigQueue td_sigqueue;
    SigSet td_sigwait_set{};
    StackT td_sigstk{nullptr, 0, SigStackFlags::Disable, 0};
    RtpPrio td_pri_class{RtpPrio::Realtime};
    u16 td_base_user_pri{DefaultUserPrio};
    u16 td_user_pri{DefaultUserPrio};
    u16 td_priority{DefaultUserPrio};
    AtomicFlags<TdFlags> td_flags{};
    AtomicFlags<TdPFlags> td_pflags{};
    std::atomic<u32> td_in_kernel{0};
    TdInhibitors td_inhibitors{TdInhibitors::None};
    s32 td_intrval{};
    s16 td_locks{};
    s16 td_slp_locks{};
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
    std::string td_name;
    NativeThread native_thread;
    std::mutex td_lock;
};

KThread& CurThread(Proc& proc);
KThread& CurThread();

KThread& AttachCurThread(s32 tid);
KThread* TdFindLocked(Proc& proc, s32 tid);

KernelError SysSigaltstack(KThread& td, const StackT* ss, StackT* oss);

KernelError KernSigprocmask(KThread& td, SigProcMaskHow how, SigSet* set, SigSet* oset, u32 flags);
KernelError SysSigprocmask(KThread& td, s32 how, const SigSet* set, SigSet* oset);

KernelError SysSigsuspend(KThread& td, const SigSet* sigmask);

KernelError SysSigpending(KThread& td, SigSet* set);

KernelError KernSigaction(KThread& td, s32 sig, const SigAction* act, SigAction* oact);
KernelError SysSigaction(KThread& td, s32 sig, const SigAction* act, SigAction* oact);

KernelError SysSigreturn(KThread& td, const void* ucp);

SyscallResult SysSigwait(KThread& td, const SigSet* set, s32* sig);

KernelError SysSysarch(KThread& td, u32 op, void* parms);

KernelError SysSchedYield(KThread& td);

KernelError SysThrExit(KThread& td, s64* state);

KernelError SysThrSelf(KThread& td, s64* out_id);

KernelError TdSignal(Proc& proc, KThread* target, s32 sig, KSigInfo* ksi = nullptr);
inline KernelError TdSignal(Proc& proc, KThread& target, s32 sig, KSigInfo* ksi = nullptr) {
    return TdSignal(proc, &target, sig, ksi);
}
KernelError SysThrKill(KThread& td, s64 id, s32 sig);

// Called from host SIGUSR1 handler (POSIX) or special user APC (Windows).
void AstInterrupt(const void* host_siginfo, void* host_ucontext);

// Called from host fault handler (SIGSEGV/SIGBUS/SIGILL/SIGFPE/SIGTRAP/SIGABRT/SIGSYS or Windows
// VEH).
bool TrapSignal(s32 guest_sig, s32 guest_si_code, s32 guest_si_errno, const void* host_siginfo,
                void* host_ucontext);

void Ast(SyscallFrame* frame);

template <typename Fn, typename... Args>
auto Syscall(Fn&& fn, Args&&... args) {
    KThread& td = CurThread();
    for (;;) {
        td.td_in_kernel.fetch_add(1, std::memory_order_acquire);
        auto result = [&]() {
            if constexpr (std::is_invocable_v<Fn&, KThread&, Args&...>) {
                return std::invoke(fn, td, args...);
            } else if constexpr (std::is_invocable_v<Fn&, Proc&, Args&...>) {
                return std::invoke(fn, *td.td_proc, args...);
            } else {
                return std::invoke(fn, args...);
            }
        }();
        bool restart = false;
        if constexpr (std::is_same_v<decltype(result), KernelError>) {
            restart = (result == KernelError::Restart);
        } else {
            restart = (result.error == KernelError::Restart);
        }
        if (td.td_in_kernel.fetch_sub(1, std::memory_order_release) == 1) {
            Ast(nullptr);
        }
        if (!restart) {
            return result;
        }
    }
}

KernelError KernThrNew(Proc& proc, const ThrParam& param);
KernelError SysThrNew(KThread& td, const void* param, s32 param_size);

KernelError SysThrSetName(KThread& td, s64 id, const char* name);

void PriToRtp(KThread& td, RtPrio* rtp);
KernelError RtpToPri(const RtPrio* rtp, KThread& td);
KernelError SysRtprioThread(KThread& td, s32 function, s32 lwpid, RtPrio* rtp);

KernelError SysCpusetGetAffinity(KThread& td, s32 level, s32 which, s64 id, u64 cpusetsize,
                                 void* mask);
KernelError SysCpusetSetAffinity(KThread& td, s32 level, s32 which, s64 id, u64 cpusetsize,
                                 const void* mask);

} // namespace Core
