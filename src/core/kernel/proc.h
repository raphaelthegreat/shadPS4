// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <array>
#include <atomic>
#include <mutex>
#include <string>
#include "common/types.h"
#include "core/kernel/dynlib.h"
#include "core/kernel/orbis_idt.h"
#include "core/kernel/queue.h"
#include "core/kernel/thr.h"
#include "core/kernel/time.h"
#include "core/libraries/libs.h"

namespace Core {

struct KernelAppInfo {
    s32 app_id{};
    s32 mmap_flags{};
    s32 attribute_exe{};
    s32 attribute2{};
    char cusa_name[10]{};
    u8 debug_level{};
    u8 slv_flags{};
    u8 mini_app_dmem_flags{};
    u8 render_mode{};
    u8 mdbg_out{};
    u8 required_hdcp_type{};
    u64 preload_prx_flags{};
    s32 attribute1{};
    s32 has_param_sfo{};
    u32 title_workaround_type{};
    s32 title_workaround_align{};
    u64 title_workaround_ids[2]{};
};
static_assert(sizeof(KernelAppInfo) == 0x48);

enum class ProcType : s32 {
    Invalid = -1,
    BigApp = 0,
    MiniApp = 1,
    System = 2,
    NonGameMiniApp = 3,
};

struct KernelAuthInfo {
    u64 app_type{};
    u64 app_caps[4]{0x2000000000000000ULL, 0, 0, 0};
    u64 app_attrs[4]{};
    u64 unknown[8]{};
};
static_assert(sizeof(KernelAuthInfo) == 0x88);

struct Proc {
    Proc();
    ~Proc();

    s32 p_pid{0xBAD1};
    ProcType p_ptype{ProcType::BigApp};
    s32 p_direct_pool_id{1};
    bool p_in_sandbox{true};
    std::string p_randomized_path{"0000000000"};
    DynlibsInfo p_dynlib;
    Libraries::HleModuleRegistry hle_modules;
    Core::NativeThread main_thread;
    VAddr initial_stack_start{};
    u64 initial_stack_size{};
    KernelAppInfo app_info{};
    bool app_info_initialized{};
    KernelAuthInfo cr_authinfo{};
    IdTable p_id_set;
    std::mutex p_mtx;
    std::mutex p_threads_mtx;
    Tailq<KThread, &KThread::td_plist_next, &KThread::td_plist_prev> p_threads;
    s32 p_numthreads{0};
    std::atomic<s32> next_tid{100001};
    std::string p_comm;
    std::mutex p_sigacts_mtx;
    std::array<SigAction, MaxSignals> p_sigacts{};
    SigSet ps_sigignore{{0x18488000u, 0, 0, 0}}; // SIGURG | SIGCHLD | SIGIO | SIGWINCH | SIGINFO
    std::mutex p_sigqueue_mtx;
    SigQueue p_sigqueue;
    std::atomic<s32> p_pendingcnt{0};
    s32 suspend_phase0{0};
    KernelTimespec resume_time{};
};

Proc& CurProc();

} // namespace Core
