// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include "core/kernel/proc.h"

namespace Core {

Proc::Proc() {
    for (auto& act : p_sigacts) {
        act.flags = SigActionFlags::Restart;
    }
    SigQueueInit(p_sigqueue, this);
}

Proc::~Proc() {
    {
        std::scoped_lock lk{p_threads_mtx};
        while (KThread* td = p_threads.pop_front()) {
            td->td_proc = nullptr;
        }
        p_numthreads = 0;
    }
    SigQueueFlush(p_sigqueue);
}

Proc& CurProc() {
    static Proc process;
    return process;
}

} // namespace Core
