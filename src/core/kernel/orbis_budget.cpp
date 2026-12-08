// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include <utility>
#include "core/kernel/dynlib.h"
#include "core/kernel/orbis_budget.h"
#include "core/kernel/thr.h"

namespace Core {

SyscallResult SysBudgetGetPtype(KThread& td, s32 pid) {
    const auto& proc = *td.td_proc;
    if (pid != -1 && pid != proc.p_pid) {
        return SyscallResult::Err(KernelError::NoSys);
    }
    return SyscallResult::Ok(std::to_underlying(proc.p_ptype));
}

} // namespace Core
