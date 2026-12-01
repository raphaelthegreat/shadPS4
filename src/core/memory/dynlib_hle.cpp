// SPDX-FileCopyrightText: Copyright 2025-2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include <algorithm>
#include <cstring>
#include <limits>
#include <mutex>
#include <string>
#include <string_view>
#include <vector>
#include "common/alignment.h"
#include "common/logging/log.h"
#include "core/aerolib/aerolib.h"
#include "core/aerolib/stubs.h"
#include "core/devtools/widget/module_list.h"
#include "core/emulator_settings.h"
#include "core/memory/errno.h"
#include "core/libraries/sysmodule/sysmodule_internal.h"
#include "core/memory/dynlib.h"
#include "core/memory/kernel.h"

namespace Core {

static std::string EncodeHleDynlibId(u16 id) {
    static constexpr std::string_view alphabet =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+-";
    std::string encoded;
    for (; id != 0; id >>= 6) {
        encoded.push_back(alphabet[id & 0x3f]);
    }
    std::ranges::reverse(encoded);
    return encoded;
}

static u8 HleElfSymbolType(Libraries::HleExportType type) {
    switch (type) {
    case Libraries::HleExportType::Function:
        return STT_FUN;
    case Libraries::HleExportType::Object:
        return STT_OBJECT;
    case Libraries::HleExportType::Tls:
        return STT_TLS;
    default:
        return STT_NOTYPE;
    }
}

LibraryInfo* DynlibsInfo::CreateHleModule(const Libraries::HleModuleDefinition& definition,
                                          KernelError& error) {
    std::string module_filename{definition.name};
    if (!module_filename.ends_with(".sprx")) {
        module_filename += ".sprx";
    }
    const auto path = EmulatorSettings.GetSysModulesDir() / module_filename;
    if (auto* existing = FindObjByPath(path)) {
        error = KernelError::Ok;
        return existing;
    }

    struct LibraryId {
        const Libraries::HleLibraryDefinition* definition;
        u16 id;
    };
    struct ModuleId {
        std::string_view name;
        u16 id;
    };
    std::vector<LibraryId> library_ids;
    std::vector<ModuleId> module_ids;
    size_t export_count{};

    for (const auto& library : definition.libraries) {
        auto library_it = std::ranges::find_if(library_ids, [&](const LibraryId& entry) {
            return entry.definition->name == library.name &&
                   entry.definition->version == library.version;
        });
        if (library_it == library_ids.end()) {
            if (library_ids.size() >= std::numeric_limits<u16>::max()) {
                error = KernelError::Overflow;
                return nullptr;
            }
            library_ids.push_back({&library, static_cast<u16>(library_ids.size())});
        }

        auto module_it = std::ranges::find(module_ids, library.module, &ModuleId::name);
        if (module_it == module_ids.end()) {
            if (module_ids.size() >= std::numeric_limits<u16>::max()) {
                error = KernelError::Overflow;
                return nullptr;
            }
            module_ids.push_back({library.module, static_cast<u16>(module_ids.size())});
        }

        if (library.exports.size() >= std::numeric_limits<u16>::max() - export_count) {
            error = KernelError::Overflow;
            return nullptr;
        }
        export_count += library.exports.size();
    }

    size_t strings_size = 1;
    for (const auto& entry : library_ids) {
        strings_size += entry.definition->name.size() + 1;
    }
    for (const auto& entry : module_ids) {
        strings_size += entry.name.size() + 1;
    }
    for (const auto& library : definition.libraries) {
        const auto library_it = std::ranges::find_if(library_ids, [&](const LibraryId& entry) {
            return entry.definition->name == library.name &&
                   entry.definition->version == library.version;
        });
        const auto module_it = std::ranges::find(module_ids, library.module, &ModuleId::name);
        const auto library_id_string = EncodeHleDynlibId(library_it->id);
        const auto module_id_string = EncodeHleDynlibId(module_it->id);
        for (const auto& export_record : library.exports) {
            strings_size += std::char_traits<char>::length(export_record.nid) + 3 +
                            library_id_string.size() + module_id_string.size();
        }
    }

    const size_t symbol_table_offset = Common::AlignUp(strings_size, alignof(elf_symbol));
    const size_t symbol_table_size = (export_count + 1) * sizeof(elf_symbol);
    const size_t hash_table_offset =
        Common::AlignUp(symbol_table_offset + symbol_table_size, alignof(u32));
    const size_t hash_table_size = (2 + 1 + export_count + 1) * sizeof(u32);
    const size_t image_size = hash_table_offset + hash_table_size;
    constexpr u64 PageSize = 16 * 1024;
    const u64 mapping_size = Common::AlignUp(image_size, PageSize);

    auto object = ObjNew(path);
    VAddr metadata_addr{};
    error = p_vmspace->MapMemory(&metadata_addr, mapping_size, MemoryProt::CpuReadWrite,
                                 MemoryMapFlags::Private | MemoryMapFlags::Anon, -1, 0,
                                 "HLE dynlib metadata");
    if (error != KernelError::Ok) {
        return nullptr;
    }
    object->hle_metadata_addr = metadata_addr;
    object->hle_metadata_size = mapping_size;
    std::memset(reinterpret_cast<void*>(metadata_addr), 0, mapping_size);

    auto* string_table = reinterpret_cast<char*>(metadata_addr);
    auto* symbol_table = reinterpret_cast<elf_symbol*>(metadata_addr + symbol_table_offset);
    auto* hash_table = reinterpret_cast<u32*>(metadata_addr + hash_table_offset);
    size_t string_offset = 1;
    auto append_string = [&](std::string_view string) -> u32 {
        const auto offset = static_cast<u32>(string_offset);
        std::memcpy(string_table + string_offset, string.data(), string.size());
        string_offset += string.size();
        string_table[string_offset++] = '\0';
        return offset;
    };

    for (const auto& entry : library_ids) {
        auto& library = object->lib_table.push_back(*new LibraryEntry{});
        library.name_offset = append_string(entry.definition->name);
        library.version = entry.definition->version;
        library.id = entry.id;
        library.exported = true;
    }
    for (const auto& entry : module_ids) {
        auto& module = object->lib_modules.push_back(*new LibraryEntry{});
        module.name_offset = append_string(entry.name);
        module.id = entry.id;
        module.exported = true;
    }

    u32 symbol_index = 1;
    for (const auto& library : definition.libraries) {
        const auto library_it = std::ranges::find_if(library_ids, [&](const LibraryId& entry) {
            return entry.definition->name == library.name &&
                   entry.definition->version == library.version;
        });
        const auto module_it = std::ranges::find(module_ids, library.module, &ModuleId::name);
        const auto library_id_string = EncodeHleDynlibId(library_it->id);
        const auto module_id_string = EncodeHleDynlibId(module_it->id);
        for (const auto& export_record : library.exports) {
            const auto symbol_name_offset = static_cast<u32>(string_offset);
            const std::string_view nid{export_record.nid};
            std::memcpy(string_table + string_offset, nid.data(), nid.size());
            string_offset += nid.size();
            string_table[string_offset++] = '#';
            std::memcpy(string_table + string_offset, library_id_string.data(),
                        library_id_string.size());
            string_offset += library_id_string.size();
            string_table[string_offset++] = '#';
            std::memcpy(string_table + string_offset, module_id_string.data(),
                        module_id_string.size());
            string_offset += module_id_string.size();
            string_table[string_offset++] = '\0';

            symbol_table[symbol_index++] = elf_symbol{
                .st_name = symbol_name_offset,
                .st_info =
                    static_cast<u8>((STB_GLOBAL << 4) | HleElfSymbolType(export_record.type)),
                .st_other = STV_DEFAULT,
                .st_shndx = SHN_ABS,
                .st_value = export_record.address,
                .st_size = 0,
            };
        }
    }

    hash_table[0] = 1;
    hash_table[1] = static_cast<u32>(export_count + 1);
    hash_table[2] = export_count == 0 ? 0 : 1;
    for (u32 i = 1; i <= export_count; ++i) {
        hash_table[2 + 1 + i] = i == export_count ? 0 : i + 1;
    }

    error = p_vmspace->Protect(metadata_addr, mapping_size, MemoryProt::CpuRead);
    if (error != KernelError::Ok) {
        p_vmspace->UnmapMemory(metadata_addr, mapping_size);
        object->hle_metadata_addr = 0;
        object->hle_metadata_size = 0;
        return nullptr;
    }

    object->is_hle = true;
    object->rtld_flags |= RtldFlagsSystem;
    object->hle_dt_init = definition.dt_init;
    object->init_proc_addr = reinterpret_cast<VAddr>(definition.dt_init);
    object->hle_process_entry = definition.entry;
    object->hle_definition = &definition;
    object->rel_data.str_table = string_table;
    object->rel_data.str_table_size = string_offset;
    object->rel_data.hash_table = hash_table;
    object->rel_data.hash_table_size = hash_table_size;
    object->rel_data.nbuckets = hash_table[0];
    object->rel_data.nchains = hash_table[1];
    object->rel_data.symbol_table = symbol_table;
    object->rel_data.symbol_table_total_size = symbol_table_size;
    object->rel_data.symbol_table_entries_size = sizeof(elf_symbol);
    std::memcpy(object->info.name.data(), object->name.data(),
                std::min(object->name.size(), object->info.name.size() - 1));
    error = KernelError::Ok;
    return LinkObject(std::move(object));
}

KernelError DynlibsInfo::LoadHleModule(const Libraries::HleModuleDefinition& definition,
                               LibraryInfo*& object, bool& needs_init, u32 flags) {
    std::scoped_lock lock{sx_bind};
    std::string filename{definition.name};
    if (!filename.ends_with(".sprx")) {
        filename += ".sprx";
    }
    const auto path = EmulatorSettings.GetSysModulesDir() / filename;
    object = FindObjByPath(path);
    needs_init = object == nullptr;
    if (!object) {
        KernelError error{};
        object = CreateHleModule(definition, error);
        if (!object) {
            return error;
        }
        if (object->id == 0) {
            object->id = AllocHandle();
        }
        if (const auto bind_error = BindHleImports(&definition); bind_error != KernelError::Ok) {
            UnloadObject(*object);
            object = nullptr;
            return bind_error;
        }
        SetLoadPrxFlags(*object, flags);
        list_global.push_back(*new ObjListEntry{}).obj = object;
        InitDag(*object, obj_count);
        RefDag(*object);
        if (const auto relocate_error = RelocateObject(object, true); relocate_error != KernelError::Ok) {
            UnrefDag(*object);
            UnloadObject(*object);
            object = nullptr;
            return relocate_error;
        }
        Devtools::Widget::ModuleList::AddModule(object->name, object->lib_path);
    } else {
        const bool is_global = std::ranges::any_of(
            list_global, [object](const ObjListEntry& entry) { return entry.obj == object; });
        if (!is_global) {
            list_global.push_back(*new ObjListEntry{}).obj = object;
        }
        InitDag(*object, obj_count);
        RefDag(*object);
    }
    return KernelError::Ok;
}

KernelError DynlibsInfo::BindHleModuleImports(const Libraries::HleModuleDefinition& definition) {
    std::scoped_lock lock{sx_bind};
    return BindHleImports(&definition);
}

KernelError DynlibsInfo::BindHleImports(const Libraries::HleModuleDefinition* definition) {
    if (!definition || definition->imports_bound) {
        return KernelError::Ok;
    }
    for (const auto& table : definition->imports) {
        struct Context {
            DynlibsInfo& dynlibs;
            std::string_view consumer;
            const Libraries::HleImportTable& table;
        } context{*this, definition->name, table};

        const auto resolve = +[](void* data, Libraries::HleImport import) -> s32 {
            const auto& ctx = *static_cast<const Context*>(data);
            VAddr resolved_addr{};
            if (ctx.dynlibs.LookupHleImportSymbol(import.nid, ctx.table.library, ctx.table.module,
                                                  ctx.table.version, HleElfSymbolType(import.type),
                                                  resolved_addr)) {
                *import.target = resolved_addr;
                return ToErrno(KernelError::Ok);
            }
            LOG_ERROR(Core_Linker, "{} imports {} from {}:{} (version {})", ctx.consumer,
                      import.nid, ctx.table.module, ctx.table.library, ctx.table.version);
            return ToErrno(KernelError::NoEnt);
        };
        if (const s32 error = table.bind(table.storage.get(), &context, resolve); error != 0) {
            return static_cast<KernelError>(error);
        }
    }
    definition->imports_bound = true;
    return KernelError::Ok;
}

bool DynlibsInfo::ResolveStub(std::string_view name, Libraries::HleExportType sym_type,
                              LibraryInfo& object, u64& address, bool allow_stub) {
    std::string_view nid_view;
    std::string_view library;
    std::string_view module;
    if (!ParseMangledSymbol(object, name, nid_view, library, module)) {
        return false;
    }

    if (!allow_stub) {
        return false;
    }

    const std::string nid{nid_view};
    const auto aeronid = AeroLib::FindByNid(nid.c_str());
    if (sym_type == Libraries::HleExportType::Object) {
        address = 0;
    } else if (aeronid) {
        address = AeroLib::GetStub(aeronid->nid);
    } else {
        address = AeroLib::GetStub(nid.c_str());
    }
    const std::string_view nid_name = aeronid ? aeronid->name : "Unknown !!!";
    if (library != "libc" && library != "libSceFios2") {
        // LOG_WARNING(Core_Linker, "Stub resolved {} as {} (lib: {}, mod: {})", nid_view,
        // nid_name,
        //             library, module);
    } else {
        if (library == "libc" && nid_name == "Need_sceLibc") {
            Libraries::SysModule::g_need_scelibc = true;
        }
        if (library == "libSceFios2" && nid_name == "sceFiosInitialize") {
            Libraries::SysModule::g_need_fios2 = true;
        }
    }
    return false;
}

} // namespace Core
