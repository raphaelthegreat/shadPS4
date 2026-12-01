// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include <cstdlib>

#include "common/logging/log.h"
#include "core/memory/dynlib.h"
#include "core/memory/exit.h"
#include "core/memory/thr.h"

namespace Core {

// Matches kernel.c sys_exit (0xffffffff822f4d80) -> exit1
KernelError SysExit(KThread& td, s32 rval) {
    LOG_INFO(Core, "sys_exit: process {} exiting with status {}", td.td_proc->p_pid, rval);
    std::exit(rval);
}

} // namespace Core
