// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include <cstring>

#include "common/logging/log.h"
#include "common/singleton.h"
#include "core/file_sys/fs.h"
#include "core/memory/errno.h"
#include "core/memory/sys_generic.h"
#include "core/memory/thr.h"

namespace Core {

// Matches kernel.c sys_ioctl (0xffffffff82460a60)
SyscallResult SysIoctl(KThread& td, s32 fd, u64 com, void* data) {
    if ((com >> 32) != 0) {
        LOG_WARNING(Core, "sys_ioctl: pid {} sign-extended ioctl {:#x}", td.td_proc->p_pid, com);
        com = static_cast<u32>(com);
    }

    constexpr u32 IocVoid = 0x20000000U;
    constexpr u32 IocOut = 0x40000000U;
    constexpr u32 IocIn = 0x80000000U;
    constexpr u32 IocInOut = IocIn | IocOut;
    constexpr u32 IocDirMask = IocVoid | IocInOut;

    const u32 cmd = static_cast<u32>(com);
    const u32 size = (cmd >> 16) & 0x1fffU;
    if ((cmd & IocDirMask) == 0 || ((cmd & IocInOut) != 0 && size == 0) ||
        ((cmd & IocVoid) != 0 && size != 0 && size != 4)) {
        return SyscallResult::Err(KernelError::NotTy);
    }

    if ((cmd & IocInOut) != 0 && data == nullptr) {
        return SyscallResult::Err(KernelError::Fault);
    }

    auto* h = Common::Singleton<FileSys::HandleTable>::Instance();
    auto* file = h->GetFile(fd);
    if (file == nullptr) {
        return SyscallResult::Err(KernelError::BadF);
    }
    if ((file->type != FileSys::FileType::Device && file->type != FileSys::FileType::Blockpool) ||
        !file->device) {
        return SyscallResult::Err(KernelError::NotTy);
    }

    if ((cmd & IocInOut) == IocOut && size > 0) {
        std::memset(data, 0, size);
    }

    const s32 result = file->device->ioctl(cmd, data);
    if (result < 0) {
        return SyscallResult::Err(SceErrorToKernelError(result));
    }
    return SyscallResult::Ok(static_cast<u64>(result));
}

} // namespace Core
