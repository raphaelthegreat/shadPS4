// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include <string_view>

#include "common/logging/log.h"
#include "core/file_sys/devices/dmem_device.h"
#include "core/libraries/kernel/memory.h"
#include "core/libraries/kernel/orbis_error.h"
#include "core/memory/dynlib.h"
#include "core/memory/kernel.h"

namespace Core::Devices {

std::shared_ptr<BaseDevice> DmemDevice::Create(u32 handle, const char* path, s32, u16) {
    s32 pool = 1;
    if (path != nullptr) {
        const std::string_view dev_path{path};
        if (dev_path == "/dev/dmem0") {
            pool = 0;
        } else if (dev_path == "/dev/dmem2") {
            pool = 2;
        }
    }
    return std::make_shared<DmemDevice>(handle, pool);
}

s32 DmemDevice::ioctl(u32 cmd, void* args) {
    LOG_DEBUG(Kernel_Vmm, "called, pool_id = {}, cmd = {:#x}", pool_id, cmd);

    // Matches kernel.c dmem_ioctl (0xffffffff82621f50):
    // Non-system processes may only ioctl their assigned direct pool or pool 2 (trace).
    if (pool_id != 2 && Core::CurProc().p_direct_pool_id != pool_id) {
        return ORBIS_KERNEL_ERROR_EPERM;
    }

    auto* memory = Core::Memory::Instance();
    auto& dmem = memory->GetDmemManager();

    switch (cmd) {
    case GetMemorySize: {
        *reinterpret_cast<u64*>(args) = (pool_id == 1) ? memory->GetTotalDirectSize() : 0;
        break;
    }
    case GetMemoryType: {
        auto* data = reinterpret_cast<GetMemoryTypeArgs*>(args);
        return ToOrbisError(
            dmem.GetDirectMemoryType(data->addr, &data->mtype, &data->out_start, &data->out_end));
    }
    case AllocateMainMemory: {
        auto* data = reinterpret_cast<AllocateMemoryArgs*>(args);
        data->search_start = 0;
        data->search_end = (pool_id == 1 || pool_id == 2) ? memory->GetTotalDirectSize() : 0;
        return ToOrbisError(dmem.Allocate(data->search_start, data->search_end, data->size,
                                          data->alignment, data->memory_type, &data->search_start));
    }
    case AllocateMemory: {
        auto* data = reinterpret_cast<AllocateMemoryArgs*>(args);
        return ToOrbisError(dmem.Allocate(data->search_start, data->search_end, data->size,
                                          data->alignment, data->memory_type, &data->search_start));
    }
    case ReleaseMemory: {
        auto* data = reinterpret_cast<ReleaseMemoryArgs*>(args);
        return ToOrbisError(dmem.Free(data->addr, data->size, false));
    }
    case CheckedReleaseMemory: {
        auto* data = reinterpret_cast<ReleaseMemoryArgs*>(args);
        return ToOrbisError(dmem.Free(data->addr, data->size, true));
    }
    case AvailableMemorySize: {
        auto* data = reinterpret_cast<AvailableMemoryArgs*>(args);
        return ToOrbisError(dmem.QueryAvailable(data->search_start, data->search_end,
                                                data->alignment, &data->search_start,
                                                &data->out_size));
    }
    case MemoryQuery: {
        auto* data = reinterpret_cast<MemoryQueryArgs*>(args);
        auto* info = reinterpret_cast<::Libraries::Kernel::OrbisQueryInfo*>(data->query_info);
        return ToOrbisError(
            dmem.Query(data->addr, data->flags & 1, &info->start, &info->end, &info->memoryType));
    }
    default:
        LOG_WARNING(Kernel_Fs, "Unhandled ioctl {:#x}", cmd);
    }

    return 0;
}

s32 DmemDevice::mmap(u64 offset, u64 size, Core::MemoryProt prot, Core::MemoryProt* max_prot,
                     Core::MemoryMapFlags flags, std::shared_ptr<VmObject>* out_object) {
    auto* memory = Core::Memory::Instance();
    auto& dmem = memory->GetDmemManager();

    if (-1 < s64(offset) && size <= (DmemManager::DMEM_MAX_ADDRESS - offset)) {
        if (dmem.IsDmemBackingValid(offset, size, Core::DmemMemoryType::Invalid, prot, flags,
                                    max_prot)) {
            if ((prot & *max_prot) != prot) {
                return ORBIS_KERNEL_ERROR_EACCES;
            }
            *out_object = dmem.GetDmemObject();
            return ORBIS_OK;
        }
    }

    return ORBIS_KERNEL_ERROR_EACCES;
}

} // namespace Core::Devices
