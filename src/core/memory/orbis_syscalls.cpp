// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include <algorithm>
#include <cstring>
#include <string>
#include <string_view>

#include "common/logging/log.h"
#include "core/memory/dynlib.h"
#include "core/memory/orbis_syscalls.h"
#include "core/memory/thr.h"

namespace Core {

namespace {

// Matches kernel.c t_sys_reg_ioctl_data
struct RegMgrIoctlData {
    u64 enc1;
    u32 enc2;
    s32 int_val;
    u64 size;
    u8 data[0x800];
};
static_assert(sizeof(RegMgrIoctlData) == 0x818);

constexpr s32 RegMgrOk = 0;
constexpr s32 RegMgrErrInvalidParam = static_cast<s32>(0x800d0202u);
constexpr s32 RegMgrErrInvalidSize = static_cast<s32>(0x800d0208u);
constexpr s32 RegMgrErrNotSupported = static_cast<s32>(0x800d0219u);

} // namespace

// Matches kernel.c sys_randomized_path (0xffffffff82646830)
KernelError SysRandomizedPath(KThread& td, const char* p_src, char* p_dst, u64* p_len) {
    if (p_src != nullptr) {
        // Setting randomized path requires PRIV_SET_RANDOMIZED_PATH (system cred).
        return KernelError::Perm;
    }

    s64 dst_len = 0;
    if (p_dst != nullptr && p_len != nullptr) {
        dst_len = static_cast<s64>(*p_len);
    }

    // plen includes the NUL terminator, matching kernel.c copyinstr length.
    const std::string& rpath = td.td_proc->p_randomized_path;
    const size_t plen = rpath.empty() ? 0 : (rpath.size() + 1);

    if (dst_len > 0 && plen > 0) {
        if (static_cast<size_t>(dst_len) < plen) {
            std::memcpy(p_dst, rpath.data(), static_cast<size_t>(dst_len - 1));
            p_dst[dst_len - 1] = '\0';
        } else {
            std::memcpy(p_dst, rpath.c_str(), plen);
        }
    }

    if (p_len != nullptr) {
        *p_len = static_cast<u64>(plen);
    }
    return KernelError::Ok;
}

// Matches kernel.c sys_regmgr_call (0xffffffff826f8f50)
KernelError SysRegMgrCall(KThread&, u32 op, u32 key, s32* uresult, void* pvalue, u64 vlen) {
    // Non-privileged (game) processes may only invoke ops 0x18..0x1e and 0x2e..0x2f.
    if ((op - 0x18u > 6u) && (op - 0x2eu > 1u)) {
        return KernelError::Perm;
    }
    if (uresult == nullptr) {
        return KernelError::Fault;
    }

    constexpr u64 AllowNullValueMask = 0x78aee7100c76001ULL;
    if (pvalue == nullptr && (op > 0x3au || ((AllowNullValueMask >> (op & 0x3fu)) & 1u) == 0)) {
        *uresult = RegMgrErrInvalidParam;
        return KernelError::Ok;
    }

    if (vlen > 0x800u) {
        if (op - 0x1au < 4u) {
            if (vlen > 0x818u) {
                *uresult = RegMgrErrInvalidSize;
                return KernelError::Ok;
            }
        } else {
            constexpr u64 LargeLenMask = 0x40d10080000000ULL;
            if (op > 0x36u || ((LargeLenMask >> (op & 0x3fu)) & 1u) == 0) {
                *uresult = RegMgrErrInvalidSize;
                return KernelError::Ok;
            }
        }
    }

    s32 reg_result = RegMgrOk;
    switch (op) {
    case 0x18: // sceRegMgrNonSysSetInt
    case 0x19: // sceRegMgrNonSysGetInt
    {
        RegMgrIoctlData data{};
        std::memcpy(&data, pvalue, 0x10);
        LOG_WARNING(Core, "sys_regmgr_call: stubbed op={:#x} key={:#x} enc1={:#x} enc2={:#x}", op,
                    key, data.enc1, data.enc2);
        if (op == 0x19) {
            data.int_val = 0;
            std::memcpy(pvalue, &data, 0x10);
        }
        break;
    }
    case 0x1a: // sceRegMgrNonSysSetStr
    case 0x1b: // sceRegMgrNonSysGetStr
    case 0x1c: // sceRegMgrNonSysSetBin
    case 0x1d: // sceRegMgrNonSysGetBin
    {
        RegMgrIoctlData data{};
        const size_t copy_len = std::min<size_t>(vlen, sizeof(data));
        std::memcpy(&data, pvalue, copy_len);
        LOG_WARNING(Core,
                    "sys_regmgr_call: stubbed op={:#x} key={:#x} enc1={:#x} enc2={:#x} size={:#x}",
                    op, key, data.enc1, data.enc2, data.size);
        if (op == 0x1b || op == 0x1d) {
            std::memset(data.data, 0, sizeof(data.data));
            std::memcpy(pvalue, &data, copy_len);
        }
        break;
    }
    case 0x1e:
    case 0x2e:
        reg_result = RegMgrOk;
        break;
    default:
        reg_result = RegMgrErrNotSupported;
        break;
    }

    *uresult = reg_result;
    return KernelError::Ok;
}

// Matches kernel.c sys_mdbg_service (0xffffffff822f86b0)
KernelError SysMdbgService(KThread&, u32 op, void* arg1, u64 size) {
    if (op > 0x20u) {
        return KernelError::NoSys;
    }

    switch (op) {
    case 0: {
        if (arg1 == nullptr) {
            return KernelError::Fault;
        }
        const u64 debug_flags = 0;
        std::memcpy(arg1, &debug_flags, sizeof(debug_flags));
        return KernelError::Ok;
    }
    case 1:
        // Process property registration (Sce.PSM:* / Sce.Debug:*)
        return KernelError::Ok;
    case 3:
    case 4:
        // mdbg_service_raise: returns EPERM (1) when no debugger callback is registered.
        return KernelError::Perm;
    case 7: {
        if (arg1 != nullptr) {
            const auto* str = static_cast<const char*>(arg1);
            const size_t len = strnlen(str, 0x1000);
            LOG_INFO(Core, "sys_mdbg_service(7): {}", std::string_view(str, len));
        }
        return KernelError::Ok;
    }
    default:
        LOG_WARNING(Core, "sys_mdbg_service: unhandled op={:#x} arg1={} size={:#x}", op, arg1,
                    size);
        return KernelError::NoSys;
    }
}

// Matches kernel.c sys_workaround8849 (0xffffffff82646a10)
SyscallResult SysWorkaround8849(KThread&, u32 key) {
    constexpr u32 KeyNpDebug = 0x19810000u;
    constexpr u32 KeyBrowserDebugNotification = 0x3cc80700u;
    constexpr u32 KeyDevenvToolTrcNotify = 0x78026400u;
    constexpr u32 KeyDevenvToolUseDefaultLib = 0x78028300u;
    constexpr u32 KeyDevenvToolSysPrxPreload = 0x78028a00u;

    switch (key) {
    case KeyNpDebug:
    case KeyBrowserDebugNotification:
    case KeyDevenvToolTrcNotify:
    case KeyDevenvToolUseDefaultLib:
    case KeyDevenvToolSysPrxPreload:
        return SyscallResult::Ok(0);
    default:
        return SyscallResult::Err(KernelError::Inval);
    }
}

// Matches kernel.c sys_budget_get_ptype (0xffffffff82515000)
SyscallResult SysBudgetGetPtype(KThread& td, s32 pid) {
    const auto& proc = *td.td_proc;
    if (pid != -1 && pid != proc.p_pid) {
        return SyscallResult::Err(KernelError::NoSys);
    }
    return SyscallResult::Ok(static_cast<u64>(static_cast<s64>(proc.p_ptype)));
}

} // namespace Core
