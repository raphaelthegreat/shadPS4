// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include <array>
#include <cstring>

#include "core/kernel/dynlib.h"
#include "core/kernel/namedobj.h"
#include "core/kernel/orbis_idt.h"
#include "core/kernel/refcount.h"
#include "core/kernel/thr.h"

namespace Core {

namespace {

constexpr size_t NamedObjMaxNameLen = 0x20;

struct NamedObj : RefcountObject {
    std::array<char, NamedObjMaxNameLen> name{};
    void* obj{};

    NamedObj(const char* name_, size_t len, void* obj_) : obj(obj_) {
        std::memcpy(name.data(), name_, len);
        name[len] = '\0';
    }
};

} // namespace

SyscallResult SysNamedObjCreate(KThread& td, const char* name, void* obj, u32 otype) {
    if (!name) {
        return SyscallResult::Err(KernelError::Inval);
    }

    const size_t len = strnlen(name, NamedObjMaxNameLen);
    if (len >= NamedObjMaxNameLen) {
        return SyscallResult::Err(KernelError::NameTooLong);
    }

    auto& table = td.td_proc->p_id_set;
    auto named = MakeRefcount<NamedObj>(name, len, obj);
    const char* name_ptr = named->name.data();

    IdTableEntry* entry{};
    const s32 id = table.Alloc(&entry);
    if (id < 0) {
        return SyscallResult::Err(KernelError::Again);
    }

    table.Set(entry, MakeIdObjType(IdObjType::NamedObj, otype), std::move(named), name_ptr);
    table.Unlock(entry);
    return SyscallResult::Ok(id);
}

KernelError SysNamedObjDelete(KThread& td, u32 id, u32 otype) {
    auto& table = td.td_proc->p_id_set;
    IdTableEntry* entry{};
    void* data = table.WLock(id, MakeIdObjType(IdObjType::NamedObj, otype), &entry);
    if (!data) {
        return KernelError::Srch;
    }

    table.Free(id, entry);
    table.Unlock(entry);
    return KernelError::Ok;
}

} // namespace Core
