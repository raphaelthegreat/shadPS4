// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include <array>
#include <mutex>

#include "common/logging/log.h"
#include "common/scope_exit.h"
#include "core/kernel/blockpool.h"
#include "core/kernel/context.h"
#include "core/kernel/dmem_map.h"
#include "core/kernel/dynlib.h"
#include "core/kernel/proc.h"
#include "core/kernel/errno.h"
#include "core/kernel/event.h"
#include "core/kernel/namedobj.h"
#include "core/kernel/orbis_budget.h"
#include "core/kernel/orbis_evf.h"
#include "core/kernel/orbis_sem.h"
#include "core/kernel/platform.h"
#include "core/kernel/process.h"
#include "core/kernel/prot.h"
#include "core/kernel/sys_generic.h"
#include "core/kernel/syscalls.h"
#include "core/kernel/regmgr.h"
#include "core/kernel/sysctl.h"
#include "core/kernel/thr.h"
#include "core/kernel/time.h"
#include "core/kernel/uipc_syscalls.h"
#include "core/kernel/umtx.h"
#include "core/kernel/uuid.h"
#include "core/kernel/vfs_syscalls.h"
#include "core/kernel/vm_mmap.h"

namespace Core {

namespace {

constexpr u64 SysSyscall = 0;
constexpr u64 SysQuadSyscall = 198;

std::array<SyscallEntry, MaxSyscalls> g_sysent{};
std::once_flag g_syscalls_init_flag;

void RegisterDefaultSyscalls() {
    RegisterSyscall<&SysRead>(3, "sys_read");
    RegisterSyscall<&SysWrite>(4, "sys_write");
    RegisterSyscall<&SysOpen>(5, "sys_open");
    RegisterSyscall<&SysClose>(6, "sys_close");
    RegisterSyscall<&SysUnlink>(10, "sys_unlink");
    RegisterSyscall<&SysChdir>(12, "sys_chdir");
    RegisterSyscall<&SysChmod>(15, "sys_chmod");
    RegisterSyscall<&SysGetPid>(20, "sys_getpid");
    RegisterSyscall<&SysRecvmsg>(27, "sys_recvmsg");
    RegisterSyscall<&SysSendmsg>(28, "sys_sendmsg");
    RegisterSyscall<&SysRecvfrom>(29, "sys_recvfrom");
    RegisterSyscall<&SysAccept>(30, "sys_accept");
    RegisterSyscall<&SysGetpeername>(31, "sys_getpeername");
    RegisterSyscall<&SysGetsockname>(32, "sys_getsockname");
    RegisterSyscall<&SysAccess>(33, "sys_access");
    RegisterSyscall<&SysSync>(36, "sys_sync");
    RegisterSyscall<&SysDup>(41, "sys_dup");
    RegisterSyscall<&SysPipe>(42, "sys_pipe");
    RegisterSyscall<&SysSigaltstack>(53, "sys_sigaltstack");
    RegisterSyscall<&SysIoctl>(54, "sys_ioctl");
    RegisterSyscall<&SysMunmap>(73, "sys_munmap");
    RegisterSyscall<&SysMprotect>(74, "sys_mprotect");
    RegisterSyscall<&SysMadvise>(75, "sys_madvise");
    RegisterSyscall<&SysDup2>(90, "sys_dup2");
    RegisterSyscall<&SysFcntl>(92, "sys_fcntl");
    RegisterSyscall<&SysSelect>(93, "sys_select");
    RegisterSyscall<&SysFsync>(95, "sys_fsync");
    RegisterSyscall<&SysSocket>(97, "sys_socket");
    RegisterSyscall<&SysConnect>(98, "sys_connect");
    RegisterSyscall<&SysNetabort>(101, "sys_netabort");
    RegisterSyscall<&SysBind>(104, "sys_bind");
    RegisterSyscall<&SysSetsockopt>(105, "sys_setsockopt");
    RegisterSyscall<&SysListen>(106, "sys_listen");
    RegisterSyscall<&SysSocketex>(113, "sys_socketex");
    RegisterSyscall<&SysSocketclose>(114, "sys_socketclose");
    RegisterSyscall<&SysGettimeofday>(116, "sys_gettimeofday");
    RegisterSyscall<&SysGetsockopt>(118, "sys_getsockopt");
    RegisterSyscall<&SysReadv>(120, "sys_readv");
    RegisterSyscall<&SysWritev>(121, "sys_writev");
    RegisterSyscall<&SysSettimeofday>(122, "sys_settimeofday");
    RegisterSyscall<&SysFchmod>(124, "sys_fchmod");
    RegisterSyscall<&SysRename>(128, "sys_rename");
    RegisterSyscall<&SysFlock>(131, "sys_flock");
    RegisterSyscall<&SysSendto>(133, "sys_sendto");
    RegisterSyscall<&SysShutdown>(134, "sys_shutdown");
    RegisterSyscall<&SysSocketpair>(135, "sys_socketpair");
    RegisterSyscall<&SysMkdir>(136, "sys_mkdir");
    RegisterSyscall<&SysRmdir>(137, "sys_rmdir");
    RegisterSyscall<&SysUtimes>(138, "sys_utimes");
    RegisterSyscall<&SysSysarch>(165, "sys_sysarch");
    RegisterSyscall<&SysStat>(188, "sys_stat");
    RegisterSyscall<&SysFstat>(189, "sys_fstat");
    RegisterSyscall<&SysLstat>(190, "sys_lstat");
    RegisterSyscall<&SysPathconf>(191, "sys_pathconf");
    RegisterSyscall<&SysFpathconf>(192, "sys_fpathconf");
    RegisterSyscall<&SysGetdirentries>(196, "sys_getdirentries");
    RegisterSyscall<&SysSysctl>(202, "sys___sysctl");
    RegisterSyscall<&SysMlock>(203, "sys_mlock");
    RegisterSyscall<&SysFutimes>(206, "sys_futimes");
    RegisterSyscall<&SysClockGettime>(232, "sys_clock_gettime");
    RegisterSyscall<&SysClockSettime>(233, "sys_clock_settime");
    RegisterSyscall<&SysClockGetres>(234, "sys_clock_getres");
    RegisterSyscall<&SysNanosleep>(240, "sys_nanosleep");
    RegisterSyscall<&SysGetdents>(272, "sys_getdents");
    RegisterSyscall<&SysPreadv>(289, "sys_preadv");
    RegisterSyscall<&SysPwritev>(290, "sys_pwritev");
    RegisterSyscall<&SysSchedYield>(331, "sys_sched_yield");
    RegisterSyscall<&SysSigprocmask>(340, "sys_sigprocmask");
    RegisterSyscall<&SysSigsuspend>(341, "sys_sigsuspend");
    RegisterSyscall<&SysSigpending>(343, "sys_sigpending");
    RegisterSyscall<&SysKqueue>(362, "sys_kqueue");
    RegisterSyscall<&SysKevent>(363, "sys_kevent");
    RegisterSyscall<&SysUuidgen>(392, "sys_uuidgen");
    RegisterSyscall<&SysStatfs>(396, "sys_statfs");
    RegisterSyscall<&SysFstatfs>(397, "sys_fstatfs");
    RegisterSyscall<&SysSigaction>(416, "sys_sigaction");
    RegisterSyscall<&SysSigreturn>(417, "sys_sigreturn");
    RegisterSyscall<&SysGetcontext>(421, "sys_getcontext");
    RegisterSyscall<&SysSetcontext>(422, "sys_setcontext");
    RegisterSyscall<&SysSwapcontext>(423, "sys_swapcontext");
    RegisterSyscall<&SysSigwait>(429, "sys_sigwait");
    RegisterSyscall<&SysThrExit>(431, "sys_thr_exit");
    RegisterSyscall<&SysThrSelf>(432, "sys_thr_self");
    RegisterSyscall<&SysThrKill>(433, "sys_thr_kill");
    RegisterSyscall<&SysUmtxOp>(454, "sys__umtx_op");
    RegisterSyscall<&SysThrNew>(455, "sys_thr_new");
    RegisterSyscall<&SysThrSetName>(464, "sys_thr_set_name");
    RegisterSyscall<&SysRtprioThread>(466, "sys_rtprio_thread");
    RegisterSyscall<&SysPread>(475, "sys_pread");
    RegisterSyscall<&SysPwrite>(476, "sys_pwrite");
    RegisterSyscall<&SysMmap>(477, "sys_mmap");
    RegisterSyscall<&SysLseek>(478, "sys_lseek");
    RegisterSyscall<&SysTruncate>(479, "sys_truncate");
    RegisterSyscall<&SysFtruncate>(480, "sys_ftruncate");
    RegisterSyscall<&SysCpusetGetAffinity>(487, "sys_cpuset_getaffinity");
    RegisterSyscall<&SysCpusetSetAffinity>(488, "sys_cpuset_setaffinity");
    RegisterSyscall<&SysOpenat>(499, "sys_openat");
    RegisterSyscall<&SysRegMgrCall>(532, "sys_regmgr_call");
    RegisterSyscall<&SysEvfCreate>(538, "sys_evf_create");
    RegisterSyscall<&SysEvfDelete>(539, "sys_evf_delete");
    RegisterSyscall<&SysEvfOpen>(540, "sys_evf_open");
    RegisterSyscall<&SysEvfClose>(541, "sys_evf_close");
    RegisterSyscall<&SysEvfWait>(542, "sys_evf_wait");
    RegisterSyscall<&SysEvfTrywait>(543, "sys_evf_trywait");
    RegisterSyscall<&SysEvfSet>(544, "sys_evf_set");
    RegisterSyscall<&SysEvfClear>(545, "sys_evf_clear");
    RegisterSyscall<&SysEvfCancel>(546, "sys_evf_cancel");
    RegisterSyscall<&SysQueryMemoryProtection>(547, "sys_query_memory_protection");
    RegisterSyscall<&SysBatchMap>(548, "sys_batch_map");
    RegisterSyscall<&SysOsemCreate>(549, "sys_osem_create");
    RegisterSyscall<&SysOsemDelete>(550, "sys_osem_delete");
    RegisterSyscall<&SysOsemOpen>(551, "sys_osem_open");
    RegisterSyscall<&SysOsemClose>(552, "sys_osem_close");
    RegisterSyscall<&SysOsemWait>(553, "sys_osem_wait");
    RegisterSyscall<&SysOsemTrywait>(554, "sys_osem_trywait");
    RegisterSyscall<&SysOsemPost>(555, "sys_osem_post");
    RegisterSyscall<&SysOsemCancel>(556, "sys_osem_cancel");
    RegisterSyscall<&SysNamedObjCreate>(557, "sys_namedobj_create");
    RegisterSyscall<&SysNamedObjDelete>(558, "sys_namedobj_delete");
    RegisterSyscall<&SysVirtualQuery>(572, "sys_virtual_query");
    RegisterSyscall<&SysIsInSandbox>(585, "sys_is_in_sandbox");
    RegisterSyscall<&SysDmemContainer>(586, "sys_dmem_container");
    RegisterSyscall<&SysGetAuthInfo>(587, "sys_get_authinfo");
    RegisterSyscall<&SysMname>(588, "sys_mname");
    RegisterSyscall<&SysDynlibDlsym>(591, "sys_dynlib_dlsym");
    RegisterSyscall<&SysDynlibGetList>(592, "sys_dynlib_get_list");
    RegisterSyscall<&SysDynlibGetInfo>(593, "sys_dynlib_get_info");
    RegisterSyscall<&SysDynlibLoadPrx>(594, "sys_dynlib_load_prx");
    RegisterSyscall<&SysDynlibUnloadPrx>(595, "sys_dynlib_unload_prx");
    RegisterSyscall<&SysDynlibDoCopyRelocations>(596, "sys_dynlib_do_copy_relocations");
    RegisterSyscall<&SysDynlibGetProcParam>(598, "sys_dynlib_get_proc_param");
    RegisterSyscall<&SysDynlibProcessNeededAndRelocate>(599,
                                                        "sys_dynlib_process_needed_and_relocate");
    RegisterSyscall<&SysRandomizedPath>(602, "sys_randomized_path");
    RegisterSyscall<&SysWorkaround8849>(605, "sys_workaround8849");
    RegisterSyscall<&SysDynlibGetInfoEx>(608, "sys_dynlib_get_info_ex");
    RegisterSyscall<&SysBudgetGetPtype>(610, "sys_budget_get_ptype");
    RegisterSyscall<&SysGetProcTypeInfo>(612, "sys_get_proc_type_info");
    RegisterSyscall<&SysMmapDmem>(628, "sys_mmap_dmem");
    RegisterSyscall<&SysUtcToLocaltime>(638, "sys_utc_to_localtime");
    RegisterSyscall<&SysLocaltimeToUtc>(639, "sys_localtime_to_utc");
    RegisterSyscall<&SysDynlibGetObjMember>(649, "sys_dynlib_get_obj_member");
    RegisterSyscall<&SysBlockpoolOpen>(653, "sys_blockpool_open");
    RegisterSyscall<&SysBlockpoolMap>(654, "sys_blockpool_map");
    RegisterSyscall<&SysBlockpoolUnmap>(655, "sys_blockpool_unmap");
    RegisterSyscall<&SysBlockpoolBatch>(657, "sys_blockpool_batch");
    RegisterSyscall<&SysFdatasync>(658, "sys_fdatasync");
    RegisterSyscall<&SysDynlibGetList2>(659, "sys_dynlib_get_list2");
    RegisterSyscall<&SysDynlibGetInfo2>(660, "sys_dynlib_get_info2");
}

} // namespace

void RegisterSyscall(u32 num, std::string_view name, SyscallHandler handler) {
    if (num >= MaxSyscalls) {
        LOG_ERROR(Core, "Syscall number {} ('{}') exceeds MaxSyscalls ({})", num, name,
                  MaxSyscalls);
        return;
    }
    g_sysent[num] = SyscallEntry{.name = name, .handler = handler};
}

void InitializeSyscalls() {
    std::call_once(g_syscalls_init_flag, RegisterDefaultSyscalls);
}

namespace {

// Matches kernel.c cpu_set_syscall_retval (0xffffffff82200a50).
void CpuSetSyscallRetval(TrapFrame& frame, u64 orig_num, s32 error) {
    if (error == ToErrno(KernelError::JustReturn)) {
        return;
    }
    if (error == ToErrno(KernelError::Restart)) {
        // Rewind RIP to re-execute the patched syscall trampoline after ast()/doreti().
        frame.guest_next_rip -= SyscallRestartRewindBytes;
        frame.num = orig_num;
        frame.error = 0;
        frame.ret0 = orig_num;
        frame.ret1 = frame.args[2];
        frame.restore_context = 1; // PCB_FULL_IRET
        return;
    }
    frame.error = error;
    if (error == 0) {
        frame.num = frame.ret0;
        frame.args[2] = frame.ret1;
        frame.rflags &= ~1ULL;
    } else {
        frame.num = static_cast<u64>(error);
        frame.rflags |= 1ULL;
    }
}

// Matches kernel.c doreti() full context restore when PCB_FULL_IRET (restore_context) is set.
[[noreturn]] void Doreti(KThread& td, const TrapFrame& frame, TrapFrame* prev_frame,
                         VAddr prev_caller) {
    const void* fxstate = td.pcb_restore_fp ? td.pcb_fp_save : nullptr;
    td.pcb_restore_fp = false;
    td.td_frame = prev_frame;
    g_guest_caller_address = prev_caller;
    td.td_in_kernel.fetch_sub(1, std::memory_order_release);
    Platform::Iret(frame, fxstate);
}

void Amd64Syscall(KThread& td, TrapFrame* frame) {
    const u64 orig_num = frame->num;
    if (frame->num == SysSyscall || frame->num == SysQuadSyscall) {
        frame->num = frame->args[0];
        for (size_t i = 0; i < 5; ++i) {
            frame->args[i] = frame->args[i + 1];
        }
        const auto* stack_args = reinterpret_cast<const u64*>(frame->guest_rsp);
        frame->args[5] = stack_args ? stack_args[1] : 0;
    }

    const VAddr prev_caller = g_guest_caller_address;
    g_guest_caller_address = frame->guest_rip;
    TrapFrame* prev_frame = td.td_frame;
    td.td_frame = frame;

    td.td_in_kernel.fetch_add(1, std::memory_order_acquire);
    SCOPE_EXIT {
        td.td_frame = prev_frame;
        g_guest_caller_address = prev_caller;
        td.td_in_kernel.fetch_sub(1, std::memory_order_release);
    };

    // Sonys amd64_syscall validates here that the syscall originated from libkernel or sigcode.

    frame->error = 0;
    frame->ret0 = 0;
    frame->ret1 = 0;
    frame->restore_context = 0;

    if (frame->num >= MaxSyscalls || g_sysent[frame->num].handler == nullptr) {
        LOG_WARNING(Core,
                    "Unimplemented guest syscall {} ({:#x}) at rip={:#x} "
                    "args=({:#x}, {:#x}, {:#x}, {:#x}, {:#x}, {:#x})",
                    frame->num, frame->num, frame->guest_rip, frame->args[0], frame->args[1],
                    frame->args[2], frame->args[3], frame->args[4], frame->args[5]);
        CpuSetSyscallRetval(*frame, orig_num, ToErrno(KernelError::NoSys));
    } else {
        g_sysent[frame->num].handler(*frame);
        CpuSetSyscallRetval(*frame, orig_num, frame->error);
    }

    if (td.td_in_kernel.load(std::memory_order_acquire) == 1) {
        Ast();
    }
    if (frame->restore_context != 0) {
        Doreti(td, *frame, prev_frame, prev_caller);
    }
}

struct KstackSyscallArgs {
    KThread* td;
    TrapFrame* guest_frame;
};

void PS4_SYSV_ABI FastSyscallOnKstack(void* raw_args) {
    auto* args = static_cast<KstackSyscallArgs*>(raw_args);
    KThread* td = args->td;
    TrapFrame* guest_frame = args->guest_frame;
    TrapFrame kframe = *guest_frame;
    Amd64Syscall(*td, &kframe);
    guest_frame->ret0 = kframe.ret0;
    guest_frame->ret1 = kframe.ret1;
    guest_frame->error = kframe.error;
}

} // namespace

extern "C" void FastSyscall(TrapFrame* frame) {
    InitializeSyscalls();

    KThread& td = CurThread();
    KstackSyscallArgs args{&td, frame};
    Platform::CallOnKernelStack(td.td_kstack, td.td_kstack_top, &FastSyscallOnKstack, &args);
}

} // namespace Core
