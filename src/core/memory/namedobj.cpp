// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include <cstring>
#include <mutex>
#include <string>

#include "core/memory/dynlib.h"
#include "core/memory/namedobj.h"
#include "core/memory/thr.h"

namespace Core {

namespace {

constexpr size_t NamedObjMaxNameLen = 0x20;
constexpr size_t NamedObjMaxCount = 0x4000;
constexpr u16 NamedObjTypeFlag = 0x1000;

} // namespace

// Matches kernel.c sys_namedobj_create (0xffffffff82470f00)
SyscallResult SysNamedObjCreate(KThread& td, const char* name, void* obj, u32 otype) {
    if (name == nullptr) {
        return SyscallResult::Err(KernelError::Inval);
    }

    // Matches copyinstr(pname, kname, 0x20, nullptr)
    const size_t len = strnlen(name, NamedObjMaxNameLen);
    if (len >= NamedObjMaxNameLen) {
        return SyscallResult::Err(KernelError::NameTooLong);
    }
    std::string kname(name, len);

    auto& table = td.td_proc->p_id_set;
    std::scoped_lock lk{table.mutex};

    const u16 tagged_type = static_cast<u16>(otype) | NamedObjTypeFlag;
    for (size_t i = 0; i < table.entries.size(); ++i) {
        if (!table.entries[i].in_use) {
            table.entries[i] = NamedObjEntry{
                .name = std::move(kname),
                .obj = obj,
                .type = tagged_type,
                .in_use = true,
            };
            return SyscallResult::Ok(static_cast<u64>(i + 1));
        }
    }

    if (table.entries.size() >= NamedObjMaxCount) {
        return SyscallResult::Err(KernelError::Again);
    }

    table.entries.push_back(NamedObjEntry{
        .name = std::move(kname),
        .obj = obj,
        .type = tagged_type,
        .in_use = true,
    });
    return SyscallResult::Ok(static_cast<u64>(table.entries.size()));
}

// Matches kernel.c sys_namedobj_delete (0xffffffff82471070)
KernelError SysNamedObjDelete(KThread& td, s32 id, u32 otype) {
    auto& table = td.td_proc->p_id_set;
    std::scoped_lock lk{table.mutex};

    if (id <= 0 || static_cast<size_t>(id) > table.entries.size()) {
        return KernelError::Srch;
    }

    auto& entry = table.entries[static_cast<size_t>(id - 1)];
    const u16 tagged_type = static_cast<u16>(otype) | NamedObjTypeFlag;
    if (!entry.in_use || entry.type != tagged_type) {
        return KernelError::Srch;
    }

    entry = {};
    return KernelError::Ok;
}

} // namespace Core
