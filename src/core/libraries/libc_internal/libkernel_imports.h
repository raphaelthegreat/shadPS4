// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include "core/libraries/kernel/file_system.h"
#include "core/libraries/kernel/kernel.h"
#include "core/libraries/kernel/memory.h"
#include "core/libraries/kernel/threads.h"
#include "core/libraries/libs.h"

namespace Libraries::LibcInternal {

struct LibkernelImports {
    Hle::Import::Func<&Kernel::__Error, "9BcDykPmo1I"> __Error;
    Hle::Import::Func<&Kernel::posix_close, "bY-PO6JhzhQ"> posix_close;
    Hle::Import::Func<&Kernel::posix_lseek, "Oy6IpwgtYOk"> posix_lseek;
    Hle::Import::Func<&Kernel::posix_open, "wuCroIGjt2g"> posix_open;
    Hle::Import::Func<&Kernel::posix_pthread_mutex_destroy, "ltCfaGr2JGE">
        posix_pthread_mutex_destroy;
    Hle::Import::Func<&Kernel::posix_pthread_mutex_lock, "7H0iTOciTLo"> posix_pthread_mutex_lock;
    Hle::Import::Func<&Kernel::posix_pthread_mutex_unlock, "2Z+PpY6CaJg">
        posix_pthread_mutex_unlock;
    Hle::Import::Func<&Kernel::posix_pthread_mutexattr_destroy, "HF7lK46xzjY">
        posix_pthread_mutexattr_destroy;
    Hle::Import::Func<&Kernel::posix_pthread_mutexattr_init, "dQHWEsJtoE4">
        posix_pthread_mutexattr_init;
    Hle::Import::Func<&Kernel::posix_pthread_mutexattr_settype, "mDmgMOGVUqg">
        posix_pthread_mutexattr_settype;
    Hle::Import::Func<&Kernel::sceKernelMapNamedFlexibleMemory, "mL8NDH86iQI">
        sceKernelMapNamedFlexibleMemory;
    Hle::Import::Func<&Kernel::sceKernelMunmap, "cQke9UuBQOk"> sceKernelMunmap;
    Hle::Import::Func<&Kernel::sceKernelRead, "Cg4srZ6TKbU"> sceKernelRead;
    Hle::Import::Func<&Kernel::sceKernelWrite, "4wSze92BhLI"> sceKernelWrite;
    Hle::Import::Func<&Kernel::scePthreadMutexInit, "cmo1RIYva9o"> scePthreadMutexInit;
};

extern const LibkernelImports* g_libkernel;

} // namespace Libraries::LibcInternal
