// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <array>
#include <memory>
#include <mutex>

#include "common/enum.h"
#include "common/types.h"
#include "core/kernel/refcount.h"
#include "core/kernel/sx.h"

namespace Core {

enum class IdObjType : u32 {
    None = 0x0000,
    NamedObj = 0x1000,
    Dynlib = 0x2000,
    Budget = 0x2000,
    Ipmi = 0x8000,
    SubtypeMask = 0x0fff,
    Any = 0xffffffffu,
};
DECLARE_ENUM_FLAG_OPERATORS(IdObjType)

constexpr IdObjType MakeIdObjType(IdObjType type, u32 subtype) noexcept {
    return static_cast<IdObjType>(static_cast<u32>(type) | subtype);
}

enum class IdSlotState : u16 {
    Unused = 0,
    Free = 1,
    Allocating = 2,
    Active = 3,
};

struct IdTableEntry {
    std::unique_ptr<Sx> mtx;
    void* data{};
    RefcountPtr<RefcountObject> kobj;
    const char* name{};
    u16 otype{};
    u16 flags{};
    IdSlotState state{IdSlotState::Unused};
    u16 prev_count{};
    u32 hash{};

    ~IdTableEntry() {
        if (mtx) {
            SxDestroy(mtx.get());
        }
    }
};

class IdTable {
public:
    static constexpr u32 BlockShift = 7;
    static constexpr u32 BlockSize = 1u << BlockShift;
    static constexpr u32 MaxBlocks = 64;
    static constexpr u32 DefaultSize = 0x1000;
    static constexpr u32 IndexMask = 0x1fff;
    static constexpr u32 GenShift = 13;
    static constexpr u32 GenMask = 7;
    static constexpr u32 MaxId = 0xffff;

    explicit IdTable(u32 max_size = DefaultSize);
    ~IdTable() = default;

    IdTable(const IdTable&) = delete;
    IdTable& operator=(const IdTable&) = delete;

    s32 Alloc(IdTableEntry** out_entry);

    void Set(IdTableEntry* entry, IdObjType otype, void* data, const char* name);
    void Set(IdTableEntry* entry, IdObjType otype, RefcountPtr<RefcountObject> kobj,
             const char* name);
    void SetOpen(IdTableEntry* entry, IdObjType otype, void* data, const char* name);
    void SetOpen(IdTableEntry* entry, IdObjType otype, RefcountPtr<RefcountObject> kobj,
                 const char* name);

    static bool IsOpened(const IdTableEntry* entry) noexcept {
        return (entry->flags & 1u) != 0;
    }

    void Free(u32 id, IdTableEntry* entry);

    void* WLock(u32 id, IdObjType otype, IdTableEntry** out_entry);
    void* RLock(u32 id, IdObjType otype, IdTableEntry** out_entry);

    void Unlock(IdTableEntry* entry);

private:
    using Block = std::array<IdTableEntry, BlockSize>;

    static constexpr u32 MakeId(u32 hash, u32 idx) noexcept {
        return (((hash & GenMask) << GenShift) | idx) & MaxId;
    }

    IdTableEntry* EntryAt(u32 idx) const noexcept {
        return &(*blocks[idx >> BlockShift])[idx & (BlockSize - 1)];
    }

    std::array<std::unique_ptr<Block>, MaxBlocks> blocks{};
    std::mutex mutex_;
    u32 block_count{0};
    u32 next_free{0};
    u32 max_size{DefaultSize};
    u32 refs{0};
};

} // namespace Core
