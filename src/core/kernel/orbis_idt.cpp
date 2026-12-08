// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include <algorithm>
#include <utility>

#include "core/kernel/orbis_idt.h"

namespace Core {

IdTable::IdTable(u32 max_size_)
    : max_size(std::clamp(max_size_, BlockSize, MaxBlocks * BlockSize)) {
    blocks[0] = std::make_unique<Block>();
    block_count = 1;
}

s32 IdTable::Alloc(IdTableEntry** out_entry) {
    std::unique_lock lk{mutex_};

    while (next_free >= block_count * BlockSize) {
        const u32 cur_blocks = block_count;
        const u32 cur_capacity = cur_blocks * BlockSize;
        if (cur_blocks >= MaxBlocks || cur_capacity + BlockSize > max_size) {
            return -1;
        }

        lk.unlock();
        auto new_block = std::make_unique<Block>();
        lk.lock();

        if (block_count == cur_blocks) {
            blocks[cur_blocks] = std::move(new_block);
            block_count = cur_blocks + 1;
            next_free = cur_blocks * BlockSize;
            break;
        }
    }

    const u32 idx = next_free;
    IdTableEntry* entry = EntryAt(idx);
    const bool is_unused = entry->state == IdSlotState::Unused;

    if (entry->state == IdSlotState::Free) {
        next_free = entry->prev_count;
    } else if (is_unused) {
        next_free = idx + 1;
    } else {
        return -1;
    }

    ++refs;
    entry->state = IdSlotState::Allocating;
    lk.unlock();

    if (is_unused) {
        auto slot_sx = std::make_unique<Sx>();
        SxInit(slot_sx.get(), "idt sx");
        entry->mtx = std::move(slot_sx);
    }

    SxXLock(entry->mtx.get());
    lk.lock();
    entry->state = IdSlotState::Active;
    lk.unlock();

    Set(entry, IdObjType::None, nullptr, nullptr);
    if (is_unused) {
        entry->hash = 0;
    }

    *out_entry = entry;
    return MakeId(entry->hash, idx);
}

void IdTable::Set(IdTableEntry* entry, IdObjType otype, void* data, const char* name) {
    entry->otype = static_cast<u16>(otype);
    entry->data = data;
    entry->kobj.Reset();
    entry->name = name;
    entry->flags = 0;
}

void IdTable::Set(IdTableEntry* entry, IdObjType otype, RefcountPtr<RefcountObject> kobj,
                  const char* name) {
    entry->otype = static_cast<u16>(otype);
    entry->data = kobj.get();
    entry->kobj = std::move(kobj);
    entry->name = name;
    entry->flags = 0;
}

void IdTable::SetOpen(IdTableEntry* entry, IdObjType otype, void* data, const char* name) {
    entry->otype = static_cast<u16>(otype);
    entry->data = data;
    entry->kobj.Reset();
    entry->name = name;
    entry->flags = 1;
}

void IdTable::SetOpen(IdTableEntry* entry, IdObjType otype, RefcountPtr<RefcountObject> kobj,
                      const char* name) {
    entry->otype = static_cast<u16>(otype);
    entry->data = kobj.get();
    entry->kobj = std::move(kobj);
    entry->name = name;
    entry->flags = 1;
}

void IdTable::Free(u32 id, IdTableEntry* entry) {
    {
        std::scoped_lock lk{mutex_};
        entry->state = IdSlotState::Free;
        entry->prev_count = next_free;
        next_free = id & IndexMask;
        --refs;
        ++entry->hash;
    }
    entry->data = nullptr;
    entry->name = nullptr;
    entry->kobj.Reset();
}

void* IdTable::WLock(u32 id, IdObjType otype, IdTableEntry** out_entry) {
    if (id > MaxId) {
        return nullptr;
    }

    const u32 type = static_cast<u32>(otype);
    const u32 idx = id & IndexMask;
    std::unique_lock lk{mutex_};
    if (idx >= block_count * BlockSize) {
        return nullptr;
    }

    IdTableEntry* entry = EntryAt(idx);
    if (MakeId(entry->hash, idx) != id) {
        return nullptr;
    }
    if (entry->state != IdSlotState::Active || entry->otype != type) {
        return nullptr;
    }
    lk.unlock();

    SxXLock(entry->mtx.get());

    lk.lock();
    const bool valid = entry->state == IdSlotState::Active && MakeId(entry->hash, idx) == id &&
                       entry->otype == type;
    lk.unlock();

    if (valid && entry->data) {
        *out_entry = entry;
        return entry->data;
    }

    SxXUnlock(entry->mtx.get());
    return nullptr;
}

void* IdTable::RLock(u32 id, IdObjType otype, IdTableEntry** out_entry) {
    if (id > MaxId) {
        return nullptr;
    }

    const u32 type = static_cast<u32>(otype);
    const u32 idx = id & IndexMask;
    std::unique_lock lk{mutex_};
    if (idx >= block_count * BlockSize) {
        return nullptr;
    }

    IdTableEntry* entry = EntryAt(idx);
    if (MakeId(entry->hash, idx) != id) {
        return nullptr;
    }
    if (entry->state != IdSlotState::Active || (otype != IdObjType::Any && entry->otype != type)) {
        return nullptr;
    }
    lk.unlock();

    SxSLock(entry->mtx.get());

    lk.lock();
    const bool valid = entry->state == IdSlotState::Active && MakeId(entry->hash, idx) == id &&
                       (otype == IdObjType::Any || entry->otype == type);
    lk.unlock();

    if (valid && entry->data) {
        *out_entry = entry;
        return entry->data;
    }

    SxSUnlock(entry->mtx.get());
    return nullptr;
}

void IdTable::Unlock(IdTableEntry* entry) {
    SxUnlock(entry->mtx.get());
}

} // namespace Core
