// SPDX-FileCopyrightText: Copyright 2024 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include "core/libraries/kernel/threads/pthread.h"
#include "core/libraries/libs.h"

namespace Libraries::Kernel {

void PS4_SYSV_ABI __pthread_cleanup_push_imp(PthreadCleanupFunc routine, void* arg,
                                             PthreadCleanup* newbuf) {
    newbuf->routine = routine;
    newbuf->routine_arg = arg;
    newbuf->onheap = 0;
    g_curthread->cleanup.push_front(newbuf);
}

void PS4_SYSV_ABI posix_pthread_cleanup_push(PthreadCleanupFunc routine, void* arg) {
    Pthread* curthread = g_curthread;
    auto* newbuf = new (std::nothrow) PthreadCleanup{};
    if (newbuf == nullptr) {
        return;
    }

    newbuf->routine = routine;
    newbuf->routine_arg = arg;
    newbuf->onheap = 1;
    curthread->cleanup.push_front(newbuf);
}

void PS4_SYSV_ABI posix_pthread_cleanup_pop(int execute) {
    Pthread* curthread = g_curthread;
    if (!curthread->cleanup.empty()) {
        PthreadCleanup* old = curthread->cleanup.front();
        curthread->cleanup.pop_front();
        if (execute) {
            old->routine(old->routine_arg);
        }
        if (old->onheap) {
            delete old;
        }
    }
}

void RegisterPthreadClean(HleModuleDefinition& module) {
    // Posix
    module.AddExports("libScePosix", 1, "libkernel",
                      Hle::Export::Func<&posix_pthread_cleanup_push, "4ZeZWcMsAV0">,
                      Hle::Export::Func<&posix_pthread_cleanup_pop, "RVxb0Ssa5t0">);

    // Posix-Kernel
    module.AddExports("libkernel", 1, "libkernel",
                      Hle::Export::Func<&__pthread_cleanup_push_imp, "1xvtUVx1-Sg">,
                      Hle::Export::Func<&posix_pthread_cleanup_pop, "iWsFlYMf3Kw">);
}

} // namespace Libraries::Kernel
