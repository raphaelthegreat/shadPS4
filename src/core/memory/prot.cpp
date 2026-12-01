// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include <cstring>

#include "core/memory/dynlib.h"
#include "core/memory/prot.h"
#include "core/memory/thr.h"

namespace Core {

// Matches kernel.c sys_getpid (0xffffffff8254d110)
SyscallResult SysGetPid(KThread& td) {
    return SyscallResult::Ok(static_cast<u64>(td.td_proc->p_pid));
}

// Matches kernel.c sys_is_in_sandbox (0xffffffff82413ec0)
SyscallResult SysIsInSandbox(KThread& td) {
    return SyscallResult::Ok(td.td_proc->p_in_sandbox ? 1ULL : 0ULL);
}

// Matches kernel.c sys_get_authinfo (0xffffffff825bb9c0)
KernelError SysGetAuthInfo(KThread& td, s32 pid, void* info) {
    const auto& proc = *td.td_proc;
    if (pid != 0 && pid != proc.p_pid) {
        return KernelError::Srch;
    }

    // Non-privileged (game) process path: priv_check(PRIV_AUTHINFO_SYSTEM) returns EPERM.
    KernelAuthInfo data{};
    const u64 app_type = proc.cr_authinfo.app_type;
    const u64 y = app_type + 0xc7ffffffeffffffcULL;
    if (y < 0xfULL && ((0x6001ULL >> (y & 0x3fu)) & 1ULL) != 0) {
        data.app_type = app_type;
    }
    data.app_caps[0] = proc.cr_authinfo.app_caps[0] & 0x7000000000000000ULL;

    if (info == nullptr) {
        return KernelError::Perm;
    }

    std::memcpy(info, &data, sizeof(data));
    return KernelError::Ok;
}

} // namespace Core
