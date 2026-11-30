// SPDX-FileCopyrightText: Copyright 2024-2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later
#pragma clang optimize off
#include <algorithm>
#include <cstring>
#include <type_traits>

#include "common/alignment.h"
#include "common/arch.h"
#include "common/logging/log.h"
#include "core/libraries/kernel/kernel.h"
#include "core/libraries/kernel/orbis_error.h"
#include "core/loader/dwarf.h"
#include "core/memory/dynlib.h"
#include "core/memory/kernel.h"
#include "core/memory/self.h"
#include "core/memory/self_patches.h"

#include "core/file_sys/backends/host_fs.h"

namespace Core {

static u64 GetAlignedSize(const elf_program_header& phdr) {
    return Common::AlignUp(phdr.p_memsz, GUEST_PAGE_SIZE);
}

struct ImageParams {
    u64 min_addr{~0ull};
    u64 max_addr{};
    const elf_program_header* text{};
    const elf_program_header* data{};
    const elf_program_header* relro{};
    const elf_program_header* dynamic{};
    const elf_program_header* dynlib_data{};
};

static s32 ScanPhdr(ImageParams& imgp, std::span<const elf_program_header> headers) {
    for (const auto& phdr : headers) {
        switch (phdr.p_type) {
        case PT_LOAD:
        case PT_SCE_RELRO:
        case PT_DYNAMIC:
        case PT_TLS:
        case PT_GNU_EH_FRAME:
            if (phdr.p_filesz > phdr.p_memsz || phdr.p_memsz > 0x7fffffff ||
                phdr.p_offset > 0xffffffff) {
                return ORBIS_KERNEL_ERROR_ENOEXEC;
            }
            break;
        case PT_SCE_DYNLIBDATA:
        case PT_SCE_COMMENT:
            if (phdr.p_memsz != 0 || phdr.p_filesz > 0x7fffffff || phdr.p_offset > 0xffffffff) {
                return ORBIS_KERNEL_ERROR_ENOEXEC;
            }
            break;
        default:
            break;
        }

        switch (phdr.p_type) {
        case PT_LOAD:
        case PT_SCE_RELRO: {
            if ((phdr.p_align | phdr.p_offset | phdr.p_vaddr) % GUEST_PAGE_SIZE != 0 ||
                phdr.p_vaddr > ~0ull - phdr.p_memsz - GUEST_PAGE_SIZE ||
                (phdr.p_flags & (PF_WRITE | PF_EXEC)) == (PF_WRITE | PF_EXEC)) {
                return ORBIS_KERNEL_ERROR_ENOEXEC;
            }
            imgp.min_addr = std::min(imgp.min_addr, phdr.p_vaddr);
            imgp.max_addr = std::max(imgp.max_addr,
                                     Common::AlignUp(phdr.p_vaddr + phdr.p_memsz, GUEST_PAGE_SIZE));
            if (phdr.p_type == PT_SCE_RELRO) {
                imgp.relro = &phdr;
            } else if (phdr.p_flags & PF_EXEC) {
                imgp.text = &phdr;
            } else if (!imgp.data) {
                imgp.data = &phdr;
            }
            break;
        }
        case PT_TLS:
            if (phdr.p_align > 0x20) {
                return ORBIS_KERNEL_ERROR_ENOEXEC;
            }
            break;
        case PT_DYNAMIC:
            imgp.dynamic = &phdr;
            break;
        case PT_SCE_DYNLIBDATA:
            imgp.dynlib_data = &phdr;
            break;
        default:
            break;
        }
    }

    if (imgp.max_addr <= imgp.min_addr ||
        (imgp.dynamic &&
         (!imgp.dynamic->p_filesz || !imgp.dynlib_data || !imgp.dynlib_data->p_filesz))) {
        return ORBIS_KERNEL_ERROR_EINVAL;
    }
    if (imgp.relro) {
        if (!imgp.text || !imgp.data || !imgp.relro->p_vaddr || !imgp.relro->p_memsz) {
            return ORBIS_KERNEL_ERROR_EINVAL;
        }
        const auto follows = [](const elf_program_header& first, const elf_program_header& next) {
            const auto end = first.p_vaddr + first.p_memsz;
            return Common::AlignUp(end, GUEST_PAGE_SIZE) == next.p_vaddr ||
                   Common::AlignUp(end, 2_MB) == next.p_vaddr;
        };
        if (!follows(*imgp.text, *imgp.relro) || !follows(*imgp.relro, *imgp.data)) {
            return ORBIS_KERNEL_ERROR_EINVAL;
        }
    }
    return 0;
}

static BudgetPtype ClassifyModule(const std::filesystem::path& path, u64 type,
                                  BudgetPtype process_budget) {
    if (type >= 4 && type <= 7) {
        return process_budget;
    }
    const auto guest_path = path.generic_string();
    const auto sandbox = std::string{"/"} + Libraries::Kernel::sceKernelGetFsSandboxRandomWord();
    const auto host_system =
        EmulatorSettings.GetSysModulesDir().lexically_normal().generic_string();
    const bool system_path =
        guest_path.starts_with("/system/") || guest_path.starts_with(sandbox + "/common/lib/") ||
        guest_path.starts_with(sandbox + "/priv/lib/") ||
        (!host_system.empty() &&
         path.lexically_normal().generic_string().starts_with(host_system + '/'));
    if (system_path && (path.filename() == "libc.sprx" || path.filename() == "libSceFios2.sprx")) {
        return process_budget;
    }
    return (system_path || (type != 0 && type != PT_FAKE)) ? BudgetPtype::System : process_budget;
}

static void Elf64GetEhFrameInfo(VAddr header, u64 header_size, VAddr relocbase, VAddr text_start,
                                VAddr text_end, VAddr& frame_addr, u32& frame_size) {
    if (header_size < 8) {
        return;
    }
    const auto* bytes = reinterpret_cast<const u8*>(header);
    u32 value{};
    std::memcpy(&value, bytes + 4, sizeof(value));
    VAddr frame{};
    switch (bytes[1]) {
    case 0x03:
        frame = relocbase + value;
        break;
    case 0x1b:
        frame = header + 4 + static_cast<s32>(value);
        break;
    default:
        return;
    }
    if (frame < text_start || frame >= text_end) {
        return;
    }
    VAddr cursor = frame;
    while (text_end - cursor >= sizeof(u32)) {
        u32 length{};
        std::memcpy(&length, reinterpret_cast<const void*>(cursor), sizeof(length));
        if (length == 0) {
            cursor += sizeof(length);
            break;
        }
        u64 payload = length;
        u64 prefix = sizeof(length);
        if (length == ~u32{0}) {
            prefix += sizeof(payload);
            if (text_end - cursor < prefix) {
                return;
            }
            std::memcpy(&payload, reinterpret_cast<const void*>(cursor + sizeof(length)),
                        sizeof(payload));
        }
        if (payload >= text_end - cursor - prefix) {
            break;
        }
        cursor += prefix + payload;
    }
    frame_addr = frame;
    frame_size = static_cast<u32>(cursor - frame);
}

enum class SelfImageKind {
    SharedObject,
    Executable,
};

struct SelfPatchInfo {
#ifdef ARCH_X86_64
    std::vector<std::pair<VAddr, u64>> executable_segments;
    std::vector<uintptr_t> function_starts;
    bool use_static_patching{};
#endif
};

void SelfUnloadImage(MemoryManager& memory, VAddr image_base, u64 mapsize) {
    if (!image_base || !mapsize) {
        return;
    }
#ifdef ARCH_X86_64
    SelfPatches::UnregisterPatchModule(image_base);
    memory.UnmapMemory(image_base + mapsize, SelfPatches::TrampolineSize);
#endif
    memory.UnmapMemory(image_base, mapsize);
}

static s32 ProtectImageSegments(LibraryInfo& obj) {
    for (const auto& phdr : obj.elf.GetProgramHeader()) {
        if ((phdr.p_type != PT_LOAD && phdr.p_type != PT_SCE_RELRO) || phdr.p_memsz == 0) {
            continue;
        }
        auto protection = MemoryProt::NoAccess;
        if (phdr.p_type == PT_SCE_RELRO) {
            protection = MemoryProt::CpuRead;
        } else {
            if (phdr.p_flags & PF_READ) {
                protection |= MemoryProt::CpuRead;
            }
            if (phdr.p_flags & PF_WRITE) {
                protection |= MemoryProt::CpuWrite;
            }
            if (phdr.p_flags & PF_EXEC) {
                protection |= MemoryProt::CpuExec;
            }
        }
        if (const s32 error =
                obj.memory->Protect(obj.relocbase + phdr.p_vaddr, GetAlignedSize(phdr), protection);
            error != ORBIS_OK) {
            return error;
        }
    }
    return ORBIS_OK;
}

static s32 SelfLoadSection(Loader::Elf& elf, VmMap& map, const std::shared_ptr<VmObject>& object,
                           u16 id, VAddr addr, const elf_program_header& phdr,
                           std::string_view name) {
    const u64 size = GetAlignedSize(phdr);
    const u64 file_size =
        phdr.p_filesz == phdr.p_memsz ? size : Common::AlignDown(phdr.p_filesz, GUEST_PAGE_SIZE);
    auto prot = MemoryProt::CpuReadWrite;
    if (phdr.p_type != PT_SCE_RELRO && (phdr.p_flags & PF_EXEC)) {
        prot |= MemoryProt::CpuExec;
    }

    if (file_size) {
        VAddr start = addr;
        if (const s32 error = map.MapMemory(&start, file_size, prot, MemoryProt::All,
                                            MemoryMapFlags::Fixed, object, u64{id} << 32, name);
            error != ORBIS_OK) {
            return error;
        }
        if (object->vm_container == VmContainer::Game &&
            map.Wire(start, start + file_size, VmMapWireFlags::User) != ORBIS_OK) {
            return ORBIS_KERNEL_ERROR_ENOMEM;
        }
        if (!elf.TryLoadSegment(start, phdr.p_offset, std::min(file_size, phdr.p_filesz))) {
            return ORBIS_KERNEL_ERROR_ENOEXEC;
        }
    }

    if (file_size == size) {
        return ORBIS_OK;
    }

    auto tail = std::make_shared<VmObject>();
    tail->type = VmObjectType::Default;
    tail->size = size - file_size;
    tail->budget_ptype = object->budget_ptype;
    tail->vm_container = object->vm_container;
    tail->anon.host_backed = true;
    VAddr start = addr + file_size;
    if (const s32 error =
            map.MapMemory(&start, tail->size, prot, MemoryProt::All,
                          MemoryMapFlags::Fixed | MemoryMapFlags::Anon, tail, 0, name);
        error != ORBIS_OK) {
        return error;
    }
    if (tail->vm_container == VmContainer::Game &&
        map.Wire(start, addr + size, VmMapWireFlags::User) != ORBIS_OK) {
        return ORBIS_KERNEL_ERROR_ENOMEM;
    }
    if (phdr.p_filesz > file_size &&
        !elf.TryLoadSegment(start, phdr.p_offset + file_size, phdr.p_filesz - file_size)) {
        return ORBIS_KERNEL_ERROR_ENOEXEC;
    }
    return ORBIS_OK;
}

static s32 SelfLoadSectionRelro(Loader::Elf& elf, VmMap& map, const VmObject& object, VAddr addr,
                                const elf_program_header& phdr, std::string_view name) {
    auto relro = std::make_shared<VmObject>();
    relro->type = VmObjectType::Default;
    relro->size = GetAlignedSize(phdr);
    relro->budget_ptype = object.budget_ptype;
    relro->vm_container = object.vm_container;
    relro->anon.host_backed = true;
    constexpr auto max_prot = MemoryProt::CpuReadWrite | MemoryProt::GpuReadWrite;
    if (const s32 error =
            map.MapMemory(&addr, relro->size, MemoryProt::CpuReadWrite, max_prot,
                          MemoryMapFlags::Fixed | MemoryMapFlags::Anon, relro, 0, name);
        error != ORBIS_OK) {
        return error;
    }
    if (const s32 error = map.Wire(addr, addr + relro->size, VmMapWireFlags::User);
        error != ORBIS_OK) {
        return error;
    }
    if (!elf.TryLoadSegment(addr, phdr.p_offset, phdr.p_filesz)) {
        return ORBIS_KERNEL_ERROR_ENOEXEC;
    }
    return ORBIS_OK;
}

template <typename Image>
static s32 LoadSelfImage(Image& obj, SelfImageKind kind, bool wire = false,
                         SelfPatchInfo* patch_info = nullptr) {
    const auto& path = obj.lib_path;
    auto* mounts = Common::Singleton<FileSys::MntPoints>::Instance();
    const auto guest_path = path.generic_string();
    std::unique_ptr<FileSys::IFile> handle;
    if (!guest_path.empty() && guest_path.front() == '/') {
        handle = mounts->Open(guest_path, false);
    }
    if (!handle) {
        auto host =
            std::make_unique<FileSys::HostFile>(path, Common::FS::FileAccessMode::Read, true);
        if (!host->IsOpen()) {
            return ORBIS_KERNEL_ERROR_ENOENT;
        }
        handle = std::move(host);
    }
    if (kind == SelfImageKind::SharedObject) {
        FileSys::FileStat stat{};
        handle->Stat(stat);
        if (stat.is_directory) {
            return ORBIS_KERNEL_ERROR_EACCES;
        }
    }
    if (handle->Size() < 0x20) {
        return ORBIS_KERNEL_ERROR_ENOEXEC;
    }
    obj.elf.Open(std::move(handle));
    if (!obj.elf.IsElfFile()) {
        return ORBIS_KERNEL_ERROR_ENOEXEC;
    }
    // Retrieve elf header and program header
    const auto elf_header = obj.elf.GetElfHeader();
    const auto type = elf_header.e_type;
    if ((kind == SelfImageKind::SharedObject && type != ET_SCE_DYNAMIC) ||
        (kind == SelfImageKind::Executable && type != ET_SCE_DYNEXEC && type != ET_SCE_EXEC &&
         type != ET_SCE_REPLAY_EXEC && type != ET_EXEC)) {
        return ORBIS_KERNEL_ERROR_ENOEXEC;
    }
    const bool shared = kind == SelfImageKind::SharedObject;
    const auto elf_pheader = obj.elf.GetProgramHeader();
    ImageParams imgp;
    if (const auto error = ScanPhdr(imgp, elf_pheader); error != 0) {
        return error;
    }
    u64 dynamic_offset{};
    if (shared) {
        if (!imgp.dynamic) {
            return ORBIS_KERNEL_ERROR_EINVAL;
        }
        const auto containing = std::ranges::find_if(elf_pheader, [&](const auto& phdr) {
            return &phdr != imgp.dynamic && phdr.p_offset <= imgp.dynamic->p_offset &&
                   imgp.dynamic->p_filesz <= phdr.p_filesz &&
                   imgp.dynamic->p_offset - phdr.p_offset <= phdr.p_filesz - imgp.dynamic->p_filesz;
        });
        if (containing == elf_pheader.end()) {
            return ORBIS_KERNEL_ERROR_EINVAL;
        }
        dynamic_offset = imgp.dynamic->p_offset - containing->p_offset;
        if (dynamic_offset % alignof(elf_dynamic) ||
            imgp.dynamic->p_filesz > imgp.dynlib_data->p_filesz ||
            dynamic_offset > imgp.dynlib_data->p_filesz - imgp.dynamic->p_filesz) {
            return ORBIS_KERNEL_ERROR_ENOEXEC;
        }
        for (const auto& phdr : elf_pheader) {
            if (phdr.p_type == PT_LOAD && (phdr.p_flags & PF_EXEC) &&
                (!imgp.text || GetAlignedSize(phdr) > GetAlignedSize(*imgp.text))) {
                imgp.text = &phdr;
            }
        }
    }
    if (type == ET_SCE_DYNEXEC && !imgp.dynamic) {
        return ORBIS_KERNEL_ERROR_ENOEXEC;
    }
    obj.mapsize = imgp.max_addr - imgp.min_addr;

    auto& vm_map = obj.memory->GetVmMap();
#ifdef ARCH_X86_64
    auto& address_space = obj.memory->GetAddressSpace();
#endif

    const auto process_budget = vm_map.GetProcessBudget();
    const auto budget =
        shared ? ClassifyModule(obj.lib_path, obj.elf.GetSelfProgramType() & 0xf, process_budget)
               : process_budget;
    if constexpr (std::is_same_v<Image, LibraryInfo>) {
        if (budget == BudgetPtype::System) {
            obj.rtld_flags |= RtldFlagsSystem;
        }
        if (guest_path.starts_with("/app0/sce_module/") || guest_path.contains("/lib/libc.sprx") ||
            guest_path.contains("/lib/libSceFios2.sprx")) {
            obj.rtld_flags |= RtldFlagsAppModule;
        }
    }
    const bool fixed = /*!shared && type != ET_SCE_DYNEXEC*/ false;
    VAddr image_base = fixed ? imgp.min_addr : 0x400000ULL;
    if (shared) {
        image_base = budget == BudgetPtype::System ? 0x800000000ULL : 0x80000000ULL;
    }
    image_base = std::max(image_base, imgp.min_addr);
    auto flags = MemoryMapFlags::Void;
    if (fixed) {
        flags |= MemoryMapFlags::Fixed | MemoryMapFlags::NoOverwrite;
    }
    const s32 result = vm_map.MapMemory(&image_base, obj.mapsize, MemoryProt::NoAccess,
                                        MemoryProt::NoAccess, flags, nullptr, 0, obj.name);
    if (result != ORBIS_OK) {
        return result;
    }
#ifdef ARCH_X86_64
    if (const s32 error = SelfPatches::ReserveTrampoline(image_base, obj.mapsize, vm_map);
        error != ORBIS_OK) {
        obj.memory->UnmapMemory(image_base, obj.mapsize);
        return error;
    }
#endif
    obj.image_base = image_base;
    obj.relocbase = image_base - imgp.min_addr;
    const auto unmap_image = [&] {
        SelfUnloadImage(*obj.memory, std::exchange(obj.image_base, 0), obj.mapsize);
    };
    if (imgp.text) {
        obj.mapbase = obj.relocbase + imgp.text->p_vaddr;
        obj.text_size = GetAlignedSize(*imgp.text);
    }
    if (imgp.data) {
        obj.data_addr = obj.relocbase + imgp.data->p_vaddr;
        obj.data_size = GetAlignedSize(*imgp.data);
    } else if (shared) {
        obj.data_addr = obj.mapbase;
        obj.data_size = obj.text_size;
    }
    LOG_INFO(Core_Linker, "Loading module {} to {:#x}", obj.name, obj.image_base);

    auto object = std::make_shared<VmObject>();
    object->type = VmObjectType::Self;
    object->budget_ptype = budget;
    object->vm_container = budget == BudgetPtype::BigApp ? VmContainer::Game : VmContainer::System;
    obj.name.copy(object->vnode.name, sizeof(object->vnode.name) - 1);

    for (u16 i = 0; i < elf_header.e_phnum; ++i) {
        const auto& phdr = elf_pheader[i];
        if ((phdr.p_type != PT_LOAD && phdr.p_type != PT_SCE_RELRO) || phdr.p_memsz == 0) {
            continue;
        }
        const VAddr addr = obj.relocbase + phdr.p_vaddr;
        const s32 error = phdr.p_type == PT_SCE_RELRO && process_budget == BudgetPtype::BigApp
                              ? SelfLoadSectionRelro(obj.elf, vm_map, *object, addr, phdr, obj.name)
                              : SelfLoadSection(obj.elf, vm_map, object, i, addr, phdr, obj.name);
        if (error != ORBIS_OK) {
            unmap_image();
            return error;
        }
        if (wire &&
            vm_map.Wire(addr, addr + GetAlignedSize(phdr), VmMapWireFlags::User) != ORBIS_OK) {
            unmap_image();
            return ORBIS_KERNEL_ERROR_ENOMEM;
        }
    }

#ifdef ARCH_X86_64
    const bool use_static_patching = SelfPatches::UseStaticPatching();
    std::vector<std::pair<VAddr, u64>> executable_segments;
    std::vector<uintptr_t> function_starts;
#endif
    for (u16 i = 0; i < elf_header.e_phnum; i++) {
        const auto header_type = obj.elf.ElfPheaderTypeStr(elf_pheader[i].p_type);
        switch (elf_pheader[i].p_type) {
        case PT_LOAD:
        case PT_SCE_RELRO: {
            if (elf_pheader[i].p_memsz == 0) {
                LOG_ERROR(Core_Linker, "p_memsz==0 in type {}", header_type);
                continue;
            }
            const u64 segment_addr = elf_pheader[i].p_vaddr + obj.relocbase;
            const u64 segment_file_size = elf_pheader[i].p_filesz;
            const u64 segment_memory_size = GetAlignedSize(elf_pheader[i]);
            if (elf_pheader[i].p_type == PT_SCE_RELRO) {
                obj.relro_addr = segment_addr;
                obj.relro_size = segment_memory_size;
            }
#ifdef ARCH_X86_64
            if (elf_pheader[i].p_flags & PF_EXEC) {
                SelfPatches::TrackExecutableSegment(segment_addr, segment_file_size,
                                                    executable_segments);
            }
#endif
            break;
        }
        case PT_DYNAMIC:
            if (shared) {
                break;
            }
            if (elf_pheader[i].p_filesz != 0) {
                obj.dynamic.resize(elf_pheader[i].p_filesz);
                const VAddr segment_addr = std::bit_cast<VAddr>(obj.dynamic.data());
                if (!obj.elf.TryLoadSegment(segment_addr, elf_pheader[i].p_offset,
                                            elf_pheader[i].p_filesz)) {
                    unmap_image();
                    return ORBIS_KERNEL_ERROR_ENOEXEC;
                }
            } else {
                LOG_ERROR(Core_Linker, "p_filesz==0 in type {}", header_type);
            }
            break;
        case PT_SCE_DYNLIBDATA:
            if (elf_pheader[i].p_filesz != 0) {
                obj.sce_dynlib_data.resize(elf_pheader[i].p_filesz);
                const VAddr segment_addr = std::bit_cast<VAddr>(obj.sce_dynlib_data.data());
                if (!obj.elf.TryLoadSegment(segment_addr, elf_pheader[i].p_offset,
                                            elf_pheader[i].p_filesz)) {
                    unmap_image();
                    return ORBIS_KERNEL_ERROR_ENOEXEC;
                }
            } else {
                LOG_ERROR(Core_Linker, "p_filesz==0 in type {}", header_type);
            }
            break;
        case PT_TLS:
            obj.tls.init_image_size = elf_pheader[i].p_filesz;
            obj.tls.align = elf_pheader[i].p_align;
            obj.tls.image_virtual_addr = elf_pheader[i].p_vaddr + obj.relocbase;
            obj.tls.image_size = elf_pheader[i].p_memsz;
            break;
        case PT_SCE_PROCPARAM:
            obj.proc_param_virtual_addr = elf_pheader[i].p_vaddr + obj.relocbase;
            obj.proc_param_size = elf_pheader[i].p_filesz;
            break;
        case PT_SCE_MODULE_PARAM:
            obj.module_param_virtual_addr = elf_pheader[i].p_vaddr + obj.relocbase;
            obj.module_param_size = elf_pheader[i].p_filesz;
            break;
        case PT_INTERP: {
            if (elf_pheader[i].p_filesz != 0) {
                obj.interpreter_path.resize(elf_pheader[i].p_filesz);
                if (!obj.elf.TryLoadSegment(std::bit_cast<VAddr>(obj.interpreter_path.data()),
                                            elf_pheader[i].p_offset, elf_pheader[i].p_filesz)) {
                    LOG_WARNING(Core_Linker, "Unable to read {} segment of module {}", header_type,
                                obj.name);
                    obj.interpreter_path.clear();
                    break;
                }
                while (!obj.interpreter_path.empty() && obj.interpreter_path.back() == '\0') {
                    obj.interpreter_path.pop_back();
                }
                LOG_INFO(Core_Linker, "Module interpreter: '{}'", obj.interpreter_path);
            }
            break;
        }
        case PT_SCE_COMMENT: {
            if (elf_pheader[i].p_filesz != 0) {
                obj.comment.resize(elf_pheader[i].p_filesz);
                if (!obj.elf.TryLoadSegment(std::bit_cast<VAddr>(obj.comment.data()),
                                            elf_pheader[i].p_offset, elf_pheader[i].p_filesz)) {
                    LOG_WARNING(Core_Linker, "Unable to read {} segment of module {}", header_type,
                                obj.name);
                    obj.comment.clear();
                    break;
                }
                if (obj.comment.starts_with("PATH") && obj.comment.size() > 12) {
                    obj.comment = obj.comment.substr(12);
                    obj.comment = obj.comment.substr(0, obj.comment.find('\0'));
                } else {
                    for (char& c : obj.comment) {
                        if (c == '\0') {
                            c = ' ';
                        }
                    }
                    while (!obj.comment.empty() &&
                           (obj.comment.back() == ' ' || obj.comment.back() == '\0')) {
                        obj.comment.pop_back();
                    }
                }
                LOG_INFO(Core_Linker, "Module comment: '{}'", obj.comment);
            }
            break;
        }
        case PT_SCE_LIBVERSION: {
            if (elf_pheader[i].p_filesz != 0) {
                std::vector<u8> libver_data(elf_pheader[i].p_filesz);
                if (!obj.elf.TryLoadSegment(std::bit_cast<VAddr>(libver_data.data()),
                                            elf_pheader[i].p_offset, elf_pheader[i].p_filesz)) {
                    LOG_WARNING(Core_Linker, "Unable to read {} segment of module {}", header_type,
                                obj.name);
                    break;
                }
                if (!libver_data.empty()) {
                    const u8 rec_len = libver_data[0];
                    if (rec_len > 4 && 1u + rec_len <= libver_data.size()) {
                        const std::string_view rec(
                            reinterpret_cast<const char*>(libver_data.data() + 1), rec_len);
                        const auto colon = rec.find(':');
                        if (colon != std::string_view::npos && colon + 5 <= rec_len) {
                            const u8* ver_bytes =
                                reinterpret_cast<const u8*>(rec.data() + colon + 1);
                            const u32 sdk_ver = (u32(ver_bytes[0]) << 24) |
                                                (u32(ver_bytes[1]) << 16) |
                                                (u32(ver_bytes[2]) << 8) | u32(ver_bytes[3]);
                            LOG_INFO(Core_Linker, "SCE SDK version: {:x}.{:02x} [{:#010x}]",
                                     ver_bytes[0], ver_bytes[1], sdk_ver);
                        }
                    }
                }
            }
            break;
        }
        case PT_GNU_STACK:
        case PT_GNU_RELRO:
        case PT_NOTE:
        case PT_PHDR:
            break;
        case PT_GNU_EH_FRAME: {
            obj.eh_frame_hdr_addr = obj.relocbase + elf_pheader[i].p_vaddr;
            obj.eh_frame_hdr_size = elf_pheader[i].p_memsz;
            const VAddr eh_hdr_start = obj.eh_frame_hdr_addr;
            const VAddr eh_hdr_end = eh_hdr_start + obj.eh_frame_hdr_size;
            if (shared) {
                Elf64GetEhFrameInfo(eh_hdr_start, obj.eh_frame_hdr_size, obj.relocbase, obj.mapbase,
                                    obj.mapbase + obj.text_size, obj.eh_frame_addr,
                                    obj.eh_frame_size);
            }
            Dwarf::EHHeaderInfo hdr_info;
            if (Dwarf::DecodeEHHdr(eh_hdr_start, eh_hdr_end, hdr_info)) {
#ifdef ARCH_X86_64
                if (use_static_patching) {
                    SelfPatches::DecodeFunctionStarts(hdr_info, eh_hdr_end, obj.name,
                                                      function_starts);
                }
#endif
                const VAddr text_end = obj.mapbase + obj.text_size;
                if (!shared && hdr_info.eh_frame_ptr >= obj.mapbase &&
                    hdr_info.eh_frame_ptr < text_end) {
                    obj.eh_frame_addr = hdr_info.eh_frame_ptr;
                    const VAddr eh_end = obj.eh_frame_hdr_addr > obj.eh_frame_addr
                                             ? std::min(obj.eh_frame_hdr_addr, text_end)
                                             : text_end;
                    obj.eh_frame_size = eh_end - obj.eh_frame_addr;
                }
            }
            break;
        }
        default:
            LOG_ERROR(Core_Linker, "Unimplemented type {}", header_type);
        }
    }

    if (shared) {
        const auto* begin = obj.sce_dynlib_data.data() + dynamic_offset;
        obj.dynamic.assign(begin, begin + imgp.dynamic->p_filesz);
    }

#ifdef ARCH_X86_64
    if constexpr (std::is_same_v<Image, ExecImageParams>) {
        if (!patch_info) {
            unmap_image();
            return ORBIS_KERNEL_ERROR_EINVAL;
        }
        patch_info->executable_segments = std::move(executable_segments);
        patch_info->function_starts = std::move(function_starts);
        patch_info->use_static_patching = use_static_patching;
    } else {
        if (const s32 error = SelfPatches::RegisterPatchModule(obj, address_space);
            error != ORBIS_OK) {
            unmap_image();
            return error;
        }
        SelfPatches::ApplyPatches(obj, use_static_patching, executable_segments, function_starts);
    }
#endif
    return 0;
}

s32 SelfLoadSharedObject(LibraryInfo& obj, bool wire) {
    if (const s32 error = LoadSelfImage(obj, SelfImageKind::SharedObject, wire);
        error != ORBIS_OK) {
        return error;
    }
    if (const s32 error = ProtectImageSegments(obj); error != ORBIS_OK) {
        return error;
    }
    return AcquirePerFileInfoObj(obj);
}

s32 ExecSelfImgact(Proc& process, const std::filesystem::path& path, LibraryInfo*& object) {
    object = nullptr;
    ExecImageParams image{};
    image.lib_path = path;
    image.name = path.filename().string();
    image.memory = process.p_dynlib.p_vmspace;
    SelfPatchInfo patch_info{};
    if (const s32 error = LoadSelfImage(image, SelfImageKind::Executable, false, &patch_info);
        error != ORBIS_OK) {
        return error;
    }

    const auto unmap_image = [&] {
        SelfUnloadImage(*image.memory, std::exchange(image.image_base, 0), image.mapsize);
    };
    if (const s32 error = process.p_dynlib.ProcInitializeStep1(image, object); error != ORBIS_OK) {
        unmap_image();
        return error;
    }

    SelfPatches::SetMainImage(*object, object->mapsize);
#ifdef ARCH_X86_64
    auto& address_space = object->memory->GetAddressSpace();
    if (const s32 error = SelfPatches::RegisterPatchModule(*object, address_space);
        error != ORBIS_OK) {
        process.p_dynlib.DiscardExecObject();
        unmap_image();
        return error;
    }
    SelfPatches::ApplyPatches(*object, patch_info.use_static_patching,
                              patch_info.executable_segments, patch_info.function_starts);
#endif
    if (const s32 error = ProtectImageSegments(*object); error != ORBIS_OK) {
        process.p_dynlib.DiscardExecObject();
        return error;
    }
    if (const s32 error = process.p_dynlib.ProcInitializeStep2(); error != ORBIS_OK) {
        process.p_dynlib.DiscardExecObject();
        unmap_image();
        return error;
    }
    return ORBIS_OK;
}

} // namespace Core
