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

#include "common/scope_exit.h"
#include "common/types.h"
#include "core/libraries/kernel/orbis_error.h"

namespace Core {

/// Return address of the most recent guest call into an HLE function on this thread.
inline thread_local VAddr g_guest_caller_address{};

template <auto f, bool posix_to_orbis = false>
struct HostCallWrapperImpl;

template <class ReturnType, class... Args, PS4_SYSV_ABI ReturnType (*func)(Args...),
          bool posix_to_orbis>
struct HostCallWrapperImpl<func, posix_to_orbis> {
    static ReturnType PS4_SYSV_ABI wrap(Args... args) {
        const VAddr previous_caller = g_guest_caller_address;
        g_guest_caller_address = reinterpret_cast<VAddr>(__builtin_return_address(0));
        SCOPE_EXIT {
            g_guest_caller_address = previous_caller;
        };

        if constexpr (std::is_void_v<ReturnType>) {
            func(args...);
        } else {
            const ReturnType result = func(args...);
            if constexpr (posix_to_orbis) {
                static_assert(std::is_integral_v<ReturnType>,
                              "POSIX-to-Orbis conversion requires an integer result");
                if (result != 0) {
                    return static_cast<ReturnType>(static_cast<u32>(result) +
                                                   ORBIS_KERNEL_ERROR_UNKNOWN);
                }
            }
            return result;
        }
    }
};

} // namespace Core

#define HOST_CALL(function) (&::Core::HostCallWrapperImpl<&function>::wrap)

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

struct HleLibraryDefinition {
    std::string name;
    std::string module;
    u16 version{1};
    std::vector<HleExport> exports;

    void Add(HleExport export_record) {
        exports.push_back(export_record);
    }
};

using HleProcessEntry = void (*)(VAddr stack_base);
using HleModuleInit = s32 (*)(u64, const void*, void*);

struct HleModuleDefinition {
    std::string_view name;
    std::vector<std::string> needed;
    std::deque<HleLibraryDefinition> libraries;
    HleModuleInit dt_init{};
    HleProcessEntry entry{};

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
        const auto it = std::ranges::find_if(
            m_modules, [&](const auto& module) {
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

template <auto function, bool posix_to_orbis = false>
u64 HleFunctionAddress() {
    using Wrapper = Core::HostCallWrapperImpl<function, posix_to_orbis>;
    return reinterpret_cast<u64>(&Wrapper::wrap);
}

#define LIB_FUNCTION(library, nid, function)                                                       \
    library.Add(Libraries::HleExport{nid, HleFunctionAddress<function>(),                          \
                                     Libraries::HleExportType::Function})

#define ORBIS_FUNCTION(library, nid, function)                                                     \
    library.Add(Libraries::HleExport{nid, HleFunctionAddress<function, true>(),                    \
                                     Libraries::HleExportType::Function})

#define LIB_OBJ(library, nid, obj)                                                                 \
    library.Add(                                                                                   \
        Libraries::HleExport{nid, reinterpret_cast<u64>(obj), Libraries::HleExportType::Object})
