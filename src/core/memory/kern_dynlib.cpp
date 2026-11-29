// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include <algorithm>
#include <array>
#include <cstring>
#include <string>
#include <string_view>
#include <vector>
#include <fmt/format.h>
#include "common/elf_info.h"
#include "common/logging/log.h"
#include "core/libraries/kernel/memory.h"
#include "core/libraries/kernel/orbis_error.h"
#include "core/memory/dynlib.h"
#include "core/memory/kern_dynlib.h"
#include "core/memory/kernel.h"

namespace Core {

static s32 CopyoutModuleHandleList(Proc& process, s32* handles, u64 capacity, u64* count,
                                   bool include_system) {
    auto& dl = process.p_dynlib;
    std::vector<s32> loaded;
    {
        std::scoped_lock lock{dl.sx_bind};
        if (!dl.libprogram || dl.libprogram->dynamic.empty()) {
            return ORBIS_KERNEL_ERROR_EPERM;
        }
        if (include_system && dl.obj_count > capacity) {
            return ORBIS_KERNEL_ERROR_ENOMEM;
        }
        loaded.reserve(dl.obj_count);
        for (const auto& object : dl.objects) {
            if (include_system || !object.IsSystemLib()) {
                if (loaded.size() >= capacity) {
                    return ORBIS_KERNEL_ERROR_ENOMEM;
                }
                loaded.push_back(object.id);
            }
        }
    }
    if (!loaded.empty()) {
        if (!handles) {
            return ORBIS_KERNEL_ERROR_EFAULT;
        }
        std::ranges::copy(loaded, handles);
    }
    if (!count) {
        return ORBIS_KERNEL_ERROR_EFAULT;
    }
    *count = loaded.size();
    return ORBIS_OK;
}

s32 SysDynlibGetList(Proc& process, s32* handles, u64 capacity, u64* count) {
    return CopyoutModuleHandleList(process, handles, capacity, count, true);
}

s32 SysDynlibGetList2(Proc& process, s32* handles, u64 capacity, u64* count) {
    return CopyoutModuleHandleList(process, handles, capacity, count, false);
}

s32 SysDynlibGetProcParam(Proc& process, VAddr* address, u64* size) {
    auto& dl = process.p_dynlib;
    std::scoped_lock lock{dl.sx_bind};
    if (!dl.libprogram || dl.libprogram->dynamic.empty()) {
        return ORBIS_KERNEL_ERROR_EPERM;
    }
    if (!address) {
        return ORBIS_KERNEL_ERROR_EFAULT;
    }
    *address = dl.libprogram->proc_param_virtual_addr;
    if (!size) {
        return ORBIS_KERNEL_ERROR_EFAULT;
    }
    *size = dl.libprogram->proc_param_size;
    return ORBIS_OK;
}

s32 SysDynlibDlsym(Proc& process, s32 handle, const char* symbol, void** address) {
    auto& dl = process.p_dynlib;
    if (!dl.libprogram || dl.libprogram->dynamic.empty()) {
        return ORBIS_KERNEL_ERROR_EPERM;
    }
    if (!symbol) {
        return ORBIS_KERNEL_ERROR_EFAULT;
    }

    std::array<char, 0xa00> name;
    size_t length = 0;
    for (; length < name.size(); ++length) {
        name[length] = symbol[length];
        if (name[length] == '\0') {
            break;
        }
    }
    if (length == name.size()) {
        return ORBIS_KERNEL_ERROR_ENAMETOOLONG;
    }

    const std::string_view query{name.data(), length};
    const auto* caller = dl.GetLibByAddr(g_guest_caller_address, 1);
    const auto* target = dl.FindObjByHandle(handle);
    if (!target) {
        return ORBIS_KERNEL_ERROR_ESRCH;
    }
    const bool from_libkernel = caller && caller == dl.libkernel;
    constexpr auto protected_objects = RtldFlagsSystem | RtldFlagsAppModule;
    if (caller && !from_libkernel && dl.sdk_version >= Common::ElfInfo::FW_400 &&
        (caller->rtld_flags & protected_objects) == 0 &&
        (target->rtld_flags & protected_objects) != 0) {
        return ORBIS_KERNEL_ERROR_ESRCH;
    }
    const bool encoded = from_libkernel && (query == "BaOKcng8g88" || query == "KpDMrPHvt3Q");
    auto* result = dl.Dlsym(handle, query, encoded);
    LOG_DEBUG(Lib_Kernel, "handle = {}, symbol = '{}', resolved = {}", handle, query,
              fmt::ptr(result));
    if (!result) {
        return ORBIS_KERNEL_ERROR_ESRCH;
    }
    if (!address) {
        return ORBIS_KERNEL_ERROR_EFAULT;
    }
    *address = result;
    return ORBIS_OK;
}

s32 SysDynlibLoadPrx(Proc& process, const char* path, u32 flags, s32* handle) {
    auto& dl = process.p_dynlib;
    if (!dl.libprogram || dl.libprogram->dynamic.empty()) {
        return ORBIS_KERNEL_ERROR_EPERM;
    }
    if ((flags & 0xfff8ffff) != 0) {
        return ORBIS_KERNEL_ERROR_EINVAL;
    }
    if (!path) {
        return ORBIS_KERNEL_ERROR_EFAULT;
    }

    constexpr size_t MaxPath = 0x400;
    const size_t length = strnlen(path, MaxPath);
    if (length == MaxPath) {
        return ORBIS_KERNEL_ERROR_ENAMETOOLONG;
    }
    if (!handle) {
        return ORBIS_KERNEL_ERROR_EFAULT;
    }

    LOG_INFO(Kernel_Sce, "path = {}, flags = {:#x}", path, flags);

    const std::filesystem::path module_path{std::string_view(path, length)};
    LibraryInfo* object{};
    bool needs_init{};
    const u32 load_flags =
        flags | (dl.p_vmspace->GetVmMap().GetProcessBudget() == BudgetPtype::BigApp ? 1U : 0U);
    const s32 error = dl.LoadPrx(module_path, object, needs_init, load_flags);
    if (error != ORBIS_OK) {
        if (error == ORBIS_KERNEL_ERROR_ENOENT &&
            (module_path.is_absolute() || (length != 0 && path[0] == '/') ||
             dl.sdk_version < Common::ElfInfo::FW_400)) {
            if (const auto definition =
                    process.hle_modules.FindModule(module_path.filename().string())) {
                return SysDynlibLoadHle(process, *definition, handle, flags);
            }
        }
        return error;
    }
    (void)needs_init;
    *handle = object->id;
    return ORBIS_OK;
}

s32 SysDynlibLoadHle(Proc& process, const Libraries::HleModuleDefinition& definition, s32* handle,
                     u32 flags) {
    if (!handle) {
        return ORBIS_KERNEL_ERROR_EFAULT;
    }
    if (definition.name.empty() || definition.libraries.empty()) {
        return ORBIS_KERNEL_ERROR_EINVAL;
    }

    LibraryInfo* object{};
    bool needs_init{};
    const s32 error = process.p_dynlib.LoadHleModule(definition, object, needs_init, flags);
    if (error != ORBIS_OK) {
        return error;
    }
    (void)needs_init;
    *handle = object->id;
    return ORBIS_OK;
}

s32 SysDynlibGetObjMember(Proc& process, s32 handle, u32 member, VAddr* value) {
    auto& dl = process.p_dynlib;
    if (!dl.libprogram || dl.libprogram->dynamic.empty()) {
        return ORBIS_KERNEL_ERROR_EINVAL;
    }
    std::scoped_lock lock{dl.sx_bind};
    const auto object_it = std::ranges::find(dl.objects, handle, &LibraryInfo::id);
    if (object_it == dl.objects.end()) {
        return ORBIS_KERNEL_ERROR_ESRCH;
    }
    auto* object = &*object_it;

    VAddr result{};
    switch (member) {
    case 1:
        result = (object->rtld_flags & RtldFlagsOnFiniList) == 0 ? object->init_proc_addr : 0;
        break;
    case 2:
        result = (object->rtld_flags & RtldFlagsOnFiniList) == 0 ? object->fini_proc_addr : 0;
        break;
    case 3:
        result = object->eh_frame_hdr_addr;
        break;
    case 4:
        result = object->eh_frame_addr;
        break;
    case 7:
        result = object->tls.image_virtual_addr;
        break;
    case 8:
        result = object->module_param_virtual_addr;
        break;
    default:
        return ORBIS_KERNEL_ERROR_EINVAL;
    }
    if (!value) {
        return ORBIS_KERNEL_ERROR_EFAULT;
    }
    *value = result;
    return ORBIS_OK;
}

static void CopyModuleName(const LibraryInfo& object,
                           std::array<char, SCE_DBG_MAX_NAME_LENGTH>& name) {
    const std::string path = object.lib_path.string();
    const char separator = path.starts_with("/host/") ? '\\' : '/';
    const auto separator_pos = path.rfind(separator);
    const std::string_view basename =
        std::string_view{path}.substr(separator_pos == std::string::npos ? 0 : separator_pos + 1);
    std::memcpy(name.data(), basename.data(), std::min(basename.size(), name.size() - 1));
}

static s32 KernDynlibGetInfo(Proc& process, s32 handle, u32 flags, OrbisKernelModuleInfo* info) {
    auto& dl = process.p_dynlib;
    std::scoped_lock lock{dl.sx_bind};
    const auto object = std::ranges::find(dl.objects, handle, &LibraryInfo::id);
    if (object == dl.objects.end()) {
        return ORBIS_KERNEL_ERROR_ESRCH;
    }
    if ((flags & 1) == 0 && object->IsSystemLib()) {
        return ORBIS_KERNEL_ERROR_EPERM;
    }

    OrbisKernelModuleInfo result{};
    result.st_size = 0;
    CopyModuleName(*object, result.name);
    result.fingerprint = object->info.fingerprint;
    if ((dl.bits & DynlibsInfoHideSegments) == 0) {
        result.segments[0] = {object->mapbase, static_cast<s32>(object->text_size), 5};
        result.segments[1] = {object->data_addr, static_cast<s32>(object->data_size), 3};
        result.num_segments = 2;
        if (object->relro_addr && object->relro_size) {
            result.segments[2] = {object->relro_addr, static_cast<s32>(object->relro_size), 1};
            result.num_segments = 3;
        }
    }
    *info = result;
    return ORBIS_OK;
}

s32 SysDynlibGetInfo(Proc& process, s32 handle, OrbisKernelModuleInfo* info) {
    auto& dl = process.p_dynlib;
    if (!dl.libprogram || dl.libprogram->dynamic.empty()) {
        return ORBIS_KERNEL_ERROR_EPERM;
    }
    if (!info) {
        return ORBIS_KERNEL_ERROR_EFAULT;
    }
    if (info->st_size != sizeof(OrbisKernelModuleInfo)) {
        return ORBIS_KERNEL_ERROR_EINVAL;
    }

    const s32 error = KernDynlibGetInfo(process, handle, 1, info);
    if (error != ORBIS_OK) {
        return ORBIS_KERNEL_ERROR_ESRCH;
    }
    info->st_size = 0;
    return ORBIS_OK;
}

s32 SysDynlibGetInfo2(Proc& process, s32 handle, OrbisKernelModuleInfo* info) {
    auto& dl = process.p_dynlib;
    if (!dl.libprogram || dl.libprogram->dynamic.empty()) {
        return ORBIS_KERNEL_ERROR_EPERM;
    }
    if (!info) {
        return ORBIS_KERNEL_ERROR_EFAULT;
    }
    if (info->st_size != sizeof(OrbisKernelModuleInfo)) {
        return ORBIS_KERNEL_ERROR_EINVAL;
    }

    const u64 size = info->st_size;
    if (const s32 error = KernDynlibGetInfo(process, handle, 0, info); error != ORBIS_OK) {
        return error;
    }
    info->st_size = size;
    return ORBIS_OK;
}

s32 SysDynlibGetInfoEx(Proc& process, s32 handle, u32 flags, OrbisKernelModuleInfoEx* info) {
    auto& dl = process.p_dynlib;
    if (!dl.libprogram || dl.libprogram->dynamic.empty()) {
        return ORBIS_KERNEL_ERROR_EPERM;
    }
    if (!info) {
        return ORBIS_KERNEL_ERROR_EFAULT;
    }
    if (info->st_size != sizeof(OrbisKernelModuleInfoEx)) {
        return ORBIS_KERNEL_ERROR_EINVAL;
    }

    std::scoped_lock lock{dl.sx_bind};
    const auto object_it = std::ranges::find(dl.objects, handle, &LibraryInfo::id);
    if (object_it == dl.objects.end()) {
        return ORBIS_KERNEL_ERROR_ESRCH;
    }
    auto* object = &*object_it;

    OrbisKernelModuleInfoEx result{};
    result.st_size = 0;

    if ((flags & 2) == 0 || (!object->IsSystemLib() && (dl.bits & DynlibsInfoHideInfoEx) == 0)) {
        CopyModuleName(*object, result.name);
    }

    result.id = object->id;
    result.tls_index = object->tls.modid & 0xffff;
    if ((flags & 1) != 0) {
        result.tls_index |= (object->IsSystemLib() ? 1u : 0u) << 16;
        result.tls_index |= ((object->rtld_flags & RtldFlagsMainProgram) ? 1u : 0u) << 17;
    }

    result.tls_init_addr = object->tls.image_virtual_addr;
    result.tls_init_size = object->tls.init_image_size;
    result.tls_size = object->tls.image_size;
    result.tls_offset = object->tls.offset;
    result.tls_align = object->tls.align;
    result.eh_frame_hdr_addr = object->eh_frame_hdr_addr;
    result.eh_frame_addr = object->eh_frame_addr;
    result.eh_frame_hdr_size = object->eh_frame_hdr_size;
    result.eh_frame_size = object->eh_frame_size;
    result.ref_count = object->ref_count;

    if ((dl.bits & DynlibsInfoHideInfoEx) == 0) {
        if ((object->rtld_flags & RtldFlagsOnFiniList) == 0) {
            result.init_proc_addr = object->init_proc_addr;
            result.fini_proc_addr = object->fini_proc_addr;
        }
        result.segments[0] = {object->mapbase, static_cast<s32>(object->text_size), 5};
        result.segments[1] = {object->data_addr, static_cast<s32>(object->data_size), 3};
        result.segment_count = 2;
    }

    *info = result;
    return ORBIS_OK;
}

s32 SysDynlibDoCopyRelocations(Proc& process) {
    auto& dl = process.p_dynlib;
    if (!dl.libprogram || dl.libprogram->dynamic.empty()) {
        LOG_ERROR(Lib_Kernel, "This is not a dynamically linked program");
        return ORBIS_KERNEL_ERROR_EPERM;
    }

    std::scoped_lock lock{dl.sx_bind};
    const auto& rel = dl.libprogram->rel_data;
    if (rel.relocation_table_size != 0 && rel.relocation_table) {
        const size_t count = rel.relocation_table_size / sizeof(elf_relocation);
        for (size_t i = 0; i < count; ++i) {
            if (rel.relocation_table[i].GetType() != R_X86_64_COPY) {
                continue;
            }
            LOG_ERROR(Lib_Kernel, "R_X86_64_COPY found in {}", dl.libprogram->name);
            return ORBIS_KERNEL_ERROR_EINVAL;
        }
    }
    return ORBIS_OK;
}

s32 SysGetProcTypeInfo(Proc& process, void* info) {
    struct ProcTypeInfo {
        u64 size;
        s32 ptype;
        u32 pflags;
    };
    static_assert(sizeof(ProcTypeInfo) == 0x10);

    auto& memory = *process.p_dynlib.p_vmspace;
    u64 size{};
    std::memcpy(&size, info, sizeof(size));
    if (size != sizeof(ProcTypeInfo)) {
        return ORBIS_KERNEL_ERROR_EINVAL;
    }

    ProcTypeInfo result{.size = size, .ptype = -1, .pflags = 0};
    switch (memory.GetVmMap().GetProcessBudget()) {
    case BudgetPtype::BigApp:
        result.ptype = 0;
        break;
    case BudgetPtype::System:
        result.ptype = 2;
        break;
    case BudgetPtype::Invalid:
        break;
    }
    std::memcpy(info, &result, sizeof(result));
    return ORBIS_OK;
}

static s32 DmemProcessRelocated(Proc& process) {
    auto& dl = process.p_dynlib;
    auto& memory = *dl.p_vmspace;
    const auto& executable = *dl.libprogram;
    u64 flexible_size = ORBIS_KERNEL_FLEXIBLE_MEMORY_SIZE;
    bool use_extended_memory_1 = true;
    bool use_extended_memory_2 = true;
    OrbisProcParam proc_param{};
    if (executable.proc_param_virtual_addr) {
        std::memcpy(&proc_param, reinterpret_cast<const void*>(executable.proc_param_virtual_addr),
                    std::min<u64>(executable.proc_param_size, sizeof(proc_param)));
        if (proc_param.size < sizeof(proc_param)) {
            std::memset(reinterpret_cast<u8*>(&proc_param) + proc_param.size, 0,
                        sizeof(proc_param) - proc_param.size);
        }
        if (proc_param.magic != 0x4942524f) {
            return ORBIS_KERNEL_ERROR_ENOEXEC;
        }
    }
    if (proc_param.mem_param) {
        const auto address = reinterpret_cast<VAddr>(proc_param.mem_param);
        u64 size{};
        OrbisKernelMemParam mem_param{};
        std::memcpy(&size, reinterpret_cast<const void*>(address), sizeof(size));
        if (size == ~u64{0}) {
            return ORBIS_KERNEL_ERROR_EACCES;
        }
        std::memcpy(&mem_param, reinterpret_cast<const void*>(address),
                    std::min<u64>(size, sizeof(mem_param)));
        if (mem_param.flexible_memory_size) {
            u64 requested_size{};
            std::memcpy(&requested_size, mem_param.flexible_memory_size, sizeof(requested_size));
            if (requested_size != ~u64{0}) {
                if (requested_size >
                        ORBIS_KERNEL_FLEXIBLE_MEMORY_SIZE - ORBIS_KERNEL_FLEXIBLE_MEMORY_BASE ||
                    (requested_size & (GUEST_PAGE_SIZE - 1)) != 0) {
                    return ORBIS_KERNEL_ERROR_EINVAL;
                }
                flexible_size = ORBIS_KERNEL_FLEXIBLE_MEMORY_BASE + requested_size;
            }
        }
        if (dl.sdk_version < Common::ElfInfo::FW_500) {
            const auto enabled = [&](const u8* ptr) {
                if (!ptr) {
                    return false;
                }
                u8 value{};
                std::memcpy(&value, ptr, sizeof(value));
                return value == 1;
            };
            use_extended_memory_1 = enabled(mem_param.extended_memory_1);
            use_extended_memory_2 = enabled(mem_param.extended_memory_2);
        }
    }
    memory.SetupMemoryRegions(flexible_size, use_extended_memory_1, use_extended_memory_2);
    return ORBIS_OK;
}

s32 SysDynlibProcessNeededAndRelocate(Proc& process) {
    auto& dl = process.p_dynlib;
    if (!dl.libprogram || dl.libprogram->dynamic.empty()) {
        LOG_ERROR(Lib_Kernel, "This is not a dynamically linked program");
        return ORBIS_KERNEL_ERROR_EINVAL;
    }

    if (const s32 error = dl.LoadRelocate(true); error != ORBIS_OK) {
        return error;
    }
    return DmemProcessRelocated(process);
}

} // namespace Core
