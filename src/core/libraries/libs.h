// SPDX-FileCopyrightText: Copyright 2024 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <algorithm>
#include <deque>
#include <memory>
#include <mutex>
#include <ranges>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

#include <boost/pfr/core.hpp>

#include "common/assert.h"
#include "common/types.h"
#include "core/libraries/host_call.h"

namespace Libraries {

enum class HleExportType {
    Function,
    Object,
    Tls,
    NoType,
};

struct HleExport {
    const char* nid{};
    u64 address{};
    HleExportType type{HleExportType::Function};
};

struct HleImport {
    std::string_view nid;
    VAddr* target{};
    HleExportType type{HleExportType::Function};
};

namespace Hle {

template <size_t N>
struct NidString {
    char value[N]{};

    constexpr NidString(const char (&nid)[N]) {
        std::copy_n(nid, N, value);
    }
};

namespace Import {

template <auto Signature, NidString Nid>
struct Func;

template <typename Return, typename... Args, PS4_SYSV_ABI Return (*Signature)(Args...),
          NidString Nid>
struct Func<Signature, Nid> {
    static constexpr auto nid = Nid;
    static constexpr auto type = HleExportType::Function;
    VAddr target{};

    Return operator()(Args... args) const {
        ASSERT(target != 0);
        const auto previous_target = Core::g_host_import_target;
        Core::g_host_import_target = target;
        SCOPE_EXIT {
            Core::g_host_import_target = previous_target;
        };
        return reinterpret_cast<decltype(Signature)>(target)(std::forward<Args>(args)...);
    }
};

template <typename T, NidString Nid>
struct Obj {
    static constexpr auto nid = Nid;
    static constexpr auto type = HleExportType::Object;
    VAddr target{};

    T& Get() const {
        ASSERT(target != 0);
        return *reinterpret_cast<T*>(target);
    }
};

} // namespace Import

namespace Export {

template <auto Function, NidString Nid, bool PosixToOrbis>
struct FunctionExport {
    static void AppendTo(std::vector<HleExport>& exports) {
        exports.emplace_back(Nid.value, HleFunctionAddress<Function, PosixToOrbis>(),
                             HleExportType::Function);
    }
};

template <auto Function, NidString Nid>
inline constexpr FunctionExport<Function, Nid, false> Func{};

template <auto Function, NidString Nid>
inline constexpr FunctionExport<Function, Nid, true> Orbis{};

template <auto Object, NidString Nid>
struct ObjectExport {
    static void AppendTo(std::vector<HleExport>& exports) {
        exports.emplace_back(Nid.value, reinterpret_cast<VAddr>(Object), HleExportType::Object);
    }
};

template <auto Object, NidString Nid>
inline constexpr ObjectExport<Object, Nid> Obj{};

} // namespace Export
} // namespace Hle

struct HleImportTable {
    using Bind = s32 (*)(void*, HleImport);

    std::string module;
    std::string library;
    u16 version;
    std::unique_ptr<void, void (*)(void*)> storage;
    s32 (*bind)(void* storage, void* context, Bind resolve);
};

struct HleLibraryDefinition {
    std::string name;
    std::string module;
    u16 version{1};
    std::vector<HleExport> exports;
};

using HleProcessEntry = void (*)(VAddr stack_base);
using HleModuleInit = s32 (*)(u64, const void*, void*);

struct HleModuleDefinition {
    std::string_view name;
    std::vector<std::string> needed;
    std::deque<HleLibraryDefinition> libraries;
    HleModuleInit dt_init{};
    HleProcessEntry entry{};
    std::vector<HleImportTable> imports;
    mutable bool imports_bound{};

    template <typename Table>
    Table& AddImports(std::string_view module, std::string_view library, u16 version) {
        auto table = std::make_unique<Table>();
        auto& result = *table;
        imports.push_back({
            .module = std::string{module},
            .library = std::string{library},
            .version = version,
            .storage = {table.release(),
                        +[](void* storage) { delete static_cast<Table*>(storage); }},
            .bind =
                +[](void* storage, void* context, HleImportTable::Bind resolve) {
                    auto& table = *static_cast<Table*>(storage);
                    s32 error{};
                    boost::pfr::for_each_field(table, [&](auto& slot) {
                        if (error == 0) {
                            using Slot = std::remove_reference_t<decltype(slot)>;
                            error = resolve(context, {Slot::nid.value, &slot.target, Slot::type});
                        }
                    });
                    return error;
                },
        });
        return result;
    }

    template <typename... Exports>
    void AddExports(std::string_view library, u16 version, std::string_view module, Exports...) {
        auto& exports = AddLibrary(library, version, module).exports;
        exports.reserve(exports.size() + sizeof...(Exports));
        (Exports::AppendTo(exports), ...);
    }

    HleLibraryDefinition& AddLibrary(std::string_view name, u16 version, std::string_view module) {
        const auto it = std::ranges::find_if(libraries, [&](const auto& library) {
            return library.name == name && library.version == version && library.module == module;
        });
        if (it != libraries.end()) {
            return *it;
        }
        libraries.push_back(
            {.name = std::string{name}, .module = std::string{module}, .version = version});
        return libraries.back();
    }
};

using HleInitDef = void (*)(HleModuleDefinition& module);

struct HleSysModule {
    std::string_view module_name;
    HleInitDef callback;
};

class HleModuleRegistry {
public:
    void RegisterModule(HleModuleDefinition definition) {
        std::erase_if(definition.libraries,
                      [](const auto& library) { return library.exports.empty(); });
        std::scoped_lock lock{m_mutex};
        const auto it = std::ranges::find_if(
            m_modules, [&](const auto& module) { return module->name == definition.name; });
        if (it != m_modules.end()) {
            **it = std::move(definition);
            return;
        }
        m_modules.push_back(std::make_unique<HleModuleDefinition>(std::move(definition)));
    }

    const HleModuleDefinition* FindModule(std::string_view name) const {
        constexpr std::string_view Extension = ".sprx";
        if (name.ends_with(Extension)) {
            name.remove_suffix(Extension.size());
        }
        std::scoped_lock lock{m_mutex};
        const auto it = std::ranges::find_if(m_modules, [&](const auto& module) {
            auto registered_name = module->name;
            if (registered_name.ends_with(Extension)) {
                registered_name.remove_suffix(Extension.size());
            }
            return registered_name == name;
        });
        if (it == m_modules.end()) {
            return nullptr;
        }
        return it->get();
    }

private:
    mutable std::mutex m_mutex;
    std::vector<std::unique_ptr<HleModuleDefinition>> m_modules;
};

void InitHLELibs(HleModuleRegistry& hle_modules);

} // namespace Libraries
