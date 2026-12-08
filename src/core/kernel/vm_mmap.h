// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include "common/types.h"
#include "core/kernel/errno.h"
#include "core/kernel/syscalls.h"

namespace Libraries::Kernel {
struct OrbisKernelBatchMapEntry;
}

namespace Core {

enum class MemoryAdvice : u32;
struct KThread;

SyscallResult SysMmap(KThread& td, VAddr addr, u64 len, s32 prot, s32 flags, s32 fd, u64 pos);
KernelError SysMunmap(KThread& td, VAddr addr, u64 len);
KernelError SysMprotect(KThread& td, VAddr addr, u64 len, u32 prot);
KernelError SysMadvise(KThread& td, VAddr addr, u64 len, MemoryAdvice behav);
KernelError SysMlock(KThread& td, VAddr addr, u64 len);
KernelError SysMname(KThread& td, VAddr addr, u64 len, const char* name);
KernelError SysQueryMemoryProtection(KThread& td, VAddr addr, void* info_out);
KernelError SysBatchMap(KThread& td, s32 fd, u32 flags,
                        const Libraries::Kernel::OrbisKernelBatchMapEntry* entries,
                        s32 number_of_entries, s32* number_of_entries_out);
KernelError SysVirtualQuery(KThread& td, VAddr addr, u32 flags, void* info, u64 info_size);

} // namespace Core
