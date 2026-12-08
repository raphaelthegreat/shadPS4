// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include <array>
#include <cstdint>
#include <cstring>
#include <vector>

#include "common/enum.h"
#include "common/logging/log.h"
#include "common/singleton.h"
#include "core/file_sys/fs.h"
#include "core/kernel/dynlib.h"
#include "core/kernel/errno.h"
#include "core/kernel/sys_generic.h"
#include "core/kernel/thr.h"

namespace Core {

namespace {

enum class IocDir : u32 {
    None = 0,
    Void = 0x20000000U,
    Out = 0x40000000U,
    In = 0x80000000U,
    InOut = In | Out,
    DirMask = Void | InOut,
};
DECLARE_ENUM_FLAG_OPERATORS(IocDir)

enum class IoctlCmd : u64 {
    Fioclex = 0x20006601ULL,
    Fionclex = 0x20006602ULL,
    Fioasync = 0x8004667dULL,
    Fionbio = 0x8004667eULL,
};

} // namespace

KernelError KernIoctl(KThread& td, s32 fd, u64 com, void* data) {
    auto* h = Common::Singleton<FileSys::HandleTable>::Instance();
    auto* file = h->GetFile(fd);
    if (file == nullptr) {
        return KernelError::BadF;
    }

    constexpr s32 FdCloexec = 0x1;
    constexpr s32 FNonblock = 0x4;
    constexpr s32 FAsync = 0x40;

    s32 tmp = 0;
    switch (static_cast<IoctlCmd>(com)) {
    case IoctlCmd::Fioclex:
        h->SetFdFlags(fd, h->GetFdFlags(fd) | FdCloexec);
        return KernelError::Ok;
    case IoctlCmd::Fionclex:
        h->SetFdFlags(fd, h->GetFdFlags(fd) & ~FdCloexec);
        return KernelError::Ok;
    case IoctlCmd::Fioasync:
        std::memcpy(&tmp, data, sizeof(tmp));
        data = &tmp;
        if (tmp != 0) {
            file->m_flags.fetch_or(FAsync);
        } else {
            file->m_flags.fetch_and(~FAsync);
        }
        break;
    case IoctlCmd::Fionbio:
        std::memcpy(&tmp, data, sizeof(tmp));
        data = &tmp;
        if (tmp != 0) {
            file->m_flags.fetch_or(FNonblock);
        } else {
            file->m_flags.fetch_and(~FNonblock);
        }
        break;
    default:
        break;
    }

    if ((file->type != FileSys::FileType::Device && file->type != FileSys::FileType::Blockpool) ||
        !file->device) {
        return KernelError::NotTy;
    }

    return file->device->ioctl(static_cast<u32>(com), data);
}

KernelError SysIoctl(KThread& td, s32 fd, u64 com, void* data) {
    if ((com >> 32) != 0) {
        LOG_WARNING(Core, "Pid {} sign-extended ioctl {:#x}", td.td_proc->p_pid, com);
        com = static_cast<u32>(com);
    }

    const u32 cmd = static_cast<u32>(com);
    const auto dir = static_cast<IocDir>(cmd & static_cast<u32>(IocDir::DirMask));
    u32 size = (cmd >> 16) & 0x1fffU;
    if (dir == IocDir::None || (True(dir & IocDir::InOut) && size == 0) ||
        (True(dir & IocDir::Void) && size != 0 && size != 4)) {
        return KernelError::NotTy;
    }

    u32 small_val = 0;
    std::array<u8, 128> small_buf{};
    std::vector<u8> large_buf;
    void* kdata = nullptr;

    if (size > 0) {
        if (True(dir & IocDir::Void)) {
            small_val = static_cast<u32>(reinterpret_cast<uintptr_t>(data));
            kdata = &small_val;
            size = 0;
        } else if (size <= small_buf.size()) {
            kdata = small_buf.data();
        } else {
            large_buf.resize(size);
            kdata = large_buf.data();
        }
    } else {
        kdata = &data;
    }

    if (True(dir & IocDir::In)) {
        if (size > 0) {
            if (data == nullptr) {
                return KernelError::Fault;
            }
            std::memcpy(kdata, data, size);
        }
    } else if (True(dir & IocDir::Out)) {
        if (size > 0) {
            std::memset(kdata, 0, size);
        }
    }

    const KernelError err = KernIoctl(td, fd, com, kdata);
    if (err == KernelError::Ok && True(dir & IocDir::Out) && size > 0) {
        if (data == nullptr) {
            return KernelError::Fault;
        }
        std::memcpy(data, kdata, size);
    }

    return err;
}

} // namespace Core
