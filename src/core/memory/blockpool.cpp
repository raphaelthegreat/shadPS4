// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include <algorithm>
#include <cstring>
#include <shared_mutex>
#include <utility>
#include "common/singleton.h"
#include "core/file_sys/devices/blockpool_device.h"
#include "core/file_sys/fs.h"
#include "core/libraries/kernel/memory.h"
#include "core/memory/address_space.h"
#include "core/memory/blockpool.h"
#include "core/memory/dmem_map.h"
#include "core/memory/kernel.h"
#include "core/memory/syscalls.h"
#include "core/memory/vm_map.h"
#include "video_core/renderer_vulkan/vk_rasterizer.h"

namespace Core {

bool Blockpool::Map(VmMapEntry& entry, VAddr addr, u64 size, MemoryProt prot, s32 mtype) {
    const bool onion = mtype == 0;
    const bool writeback = mtype != 3;
    const u32 block_start = ToBlocks(addr - entry.start);
    const u32 num_blocks = ToBlocks(size);

    DmemBlock* vm_blocks = entry.object->blockpool.blocks.data() + block_start;
    std::array<u32, 32> dmem_blocks;
    dmem_blocks.fill(std::numeric_limits<u32>::max());

    for (u32 chunk = 0; chunk < num_blocks; chunk += 32) {
        const u32 count = std::min(num_blocks - chunk, 32u);

        if (!Commit(count, onion, writeback, dmem_blocks.data())) {
            // We run out of physical memory, revert our changes and error out
            Decommit(vm_blocks, chunk);
            return false;
        }

        // Assign physical blocks to virtual memory
        for (u32 i = 0; i < count; ++i) {
            ASSERT_MSG(dmem_blocks[i] != std::numeric_limits<u32>::max());
            vm_blocks[chunk + i] = DmemBlock{
                .block = dmem_blocks[i],
                .onion = onion,
                .writeback = writeback,
                .prot_cpu = u32(prot & MemoryProt::CpuReadWrite),
                .prot_gpu = u32(prot & MemoryProt::GpuReadWrite) >> 4,
                .valid = true,
            };
        }
    }

    u32 block{};
    u32 pending_blocks{};

    const auto map_memory = [&] {
        const u32 start_block = block - pending_blocks + 1;
        impl.Map(addr + ToBytes(start_block), ToBytes(pending_blocks),
                 ToBytes(vm_blocks[start_block].block));
        if (rasterizer) {
            rasterizer->RegisterMemory(addr + ToBytes(start_block), ToBytes(pending_blocks));
        }
        pending_blocks = 0;
    };

    // Defer mapping of physical pages to make failure case simpler
    for (; block < num_blocks; ++block) {
        ++pending_blocks;
        if (block != num_blocks - 1 && (vm_blocks[block + 1].block - vm_blocks[block].block) != 1) {
            map_memory();
        }
    }
    if (pending_blocks) {
        --block;
        map_memory();
    }

    if (entry.IsGpuMapping()) {
        rasterizer->MapMemory(addr, size);
    }

    return true;
}

bool Blockpool::HasCommittedBlocks(const VmMapEntry& entry, VAddr addr, u64 size) const {
    const DmemBlock* vm_blocks =
        entry.object->blockpool.blocks.data() + ToBlocks(addr - entry.start);
    return std::any_of(vm_blocks, vm_blocks + ToBlocks(size),
                       [](DmemBlock block) { return block.valid != 0; });
}

void Blockpool::Unmap(VmMapEntry& entry, VAddr addr, u64 size) {
    const u32 block_start = ToBlocks(addr - entry.start);
    const u32 num_blocks = ToBlocks(size);
    DmemBlock* vm_blocks = entry.object->blockpool.blocks.data() + block_start;

    for (u32 chunk = 0; chunk < num_blocks; chunk += 2048) {
        const u32 count = std::min(num_blocks - chunk, 2048u);
        Decommit(vm_blocks + chunk, count);
    }

    u64 size_to_unmap = size;
    const VAddr unmapped_addr = impl.Unmap(addr, &size_to_unmap);
    if (rasterizer) {
        rasterizer->RegisterMemory(unmapped_addr, size_to_unmap);
    }
}

void Blockpool::UnmapRange(VmMapEntry& entry, VAddr addr, u64 size) {
    if (entry.IsGpuMapping() && rasterizer) {
        rasterizer->UnmapMemory(addr, size);
    }
    Unmap(entry, addr, size);
}

// Matches kernel.c kern_blockpool_move (0xffffffff82475bc0)
KernelError Blockpool::Move(VmMapEntry& entry, VAddr dst, VAddr src, u64 size) {
    const u32 b_dst = static_cast<u32>(ToBlocks(dst - entry.start));
    const u32 b_src = static_cast<u32>(ToBlocks(src - entry.start));
    const u32 num_blocks = static_cast<u32>(ToBlocks(size));
    DmemBlock* blocks = entry.object->blockpool.blocks.data();

    if (b_dst < b_src) {
        const u32 check_end = std::min(b_dst + num_blocks, b_src);
        for (u32 i = b_dst; i < check_end; ++i) {
            if (blocks[i].valid != 0) {
                return KernelError::Busy;
            }
        }
    } else {
        const u32 check_start = std::max(b_dst, b_src + num_blocks);
        for (u32 i = check_start; i < b_dst + num_blocks; ++i) {
            if (blocks[i].valid != 0) {
                return KernelError::Busy;
            }
        }
    }

    if (entry.IsGpuMapping() && rasterizer) {
        rasterizer->UnmapMemory(src, size);
    }
    u64 size_to_unmap = size;
    const VAddr unmapped_addr = impl.Unmap(src, &size_to_unmap);
    if (rasterizer) {
        rasterizer->RegisterMemory(unmapped_addr, size_to_unmap);
    }

    std::memmove(&blocks[b_dst], &blocks[b_src], static_cast<size_t>(num_blocks) * sizeof(DmemBlock));
    if (b_dst < b_src) {
        const u32 zero_start = std::max(b_src, b_dst + num_blocks);
        std::memset(&blocks[zero_start], 0,
                    static_cast<size_t>(b_src + num_blocks - zero_start) * sizeof(DmemBlock));
    } else {
        const u32 zero_end = std::min(b_src + num_blocks, b_dst);
        std::memset(&blocks[b_src], 0,
                    static_cast<size_t>(zero_end - b_src) * sizeof(DmemBlock));
    }

    u32 i = 0;
    while (i < num_blocks) {
        if (!blocks[b_dst + i].valid) {
            ++i;
            continue;
        }
        const u32 run_start = i;
        const u32 run_prot_cpu = blocks[b_dst + i].prot_cpu;
        const u32 run_prot_gpu = blocks[b_dst + i].prot_gpu;
        ++i;
        while (i < num_blocks && blocks[b_dst + i].valid &&
               blocks[b_dst + i].block == blocks[b_dst + i - 1].block + 1 &&
               blocks[b_dst + i].prot_cpu == run_prot_cpu &&
               blocks[b_dst + i].prot_gpu == run_prot_gpu) {
            ++i;
        }
        const u32 run_len = i - run_start;
        const VAddr run_vaddr = dst + ToBytes(run_start);
        const u64 run_bytes = ToBytes(run_len);
        impl.Map(run_vaddr, run_bytes, ToBytes(blocks[b_dst + run_start].block));
        const auto prot = static_cast<MemoryProt>(run_prot_cpu | (run_prot_gpu << 4));
        impl.Protect(run_vaddr, run_bytes, ToHostPerm(prot));
        if (rasterizer) {
            rasterizer->RegisterMemory(run_vaddr, run_bytes);
        }
    }

    if (entry.IsGpuMapping() && rasterizer) {
        rasterizer->MapMemory(dst, size);
    }

    return KernelError::Ok;
}

static void ProtectCommittedRuns(AddressSpace& impl, VAddr base, const DmemBlock* blocks,
                                 u64 start_block, u64 end_block, MemoryProt prot) {
    u64 block = start_block;
    while (block < end_block) {
        if (!blocks[block].valid) {
            ++block;
            continue;
        }
        const u64 run_start = block;
        while (block < end_block && blocks[block].valid) {
            ++block;
        }
        impl.Protect(base + Blockpool::ToBytes(run_start), Blockpool::ToBytes(block - run_start),
                     ToHostPerm(prot));
    }
}

static u32 BlockCpuProt(MemoryProt prot) {
    if (True(prot & MemoryProt::CpuWrite)) {
        prot |= MemoryProt::CpuRead;
    }
    return static_cast<u32>(prot & MemoryProt::CpuReadWrite);
}

static u32 BlockGpuProt(MemoryProt prot) {
    return static_cast<u32>(prot & MemoryProt::GpuReadWrite) >> 4;
}

KernelError Blockpool::Protect(VmMapEntry& entry, u64 start_block, u64 end_block, MemoryProt prot) {
    DmemBlock* blocks = entry.object->blockpool.blocks.data();

    // WB Garlic blocks cannot be made writable.
    if (True(prot & (MemoryProt::CpuWrite | MemoryProt::GpuWrite))) {
        for (u64 block = start_block; block < end_block; ++block) {
            if (blocks[block].writeback && !blocks[block].onion) {
                return KernelError::Acces;
            }
        }
    }

    for (u64 block = start_block; block < end_block; ++block) {
        if (blocks[block].valid) {
            blocks[block].prot_cpu = BlockCpuProt(prot);
            blocks[block].prot_gpu = BlockGpuProt(prot);
        }
    }
    ProtectCommittedRuns(impl, entry.start - entry.offset, blocks, start_block, end_block, prot);
    return KernelError::Ok;
}

void Blockpool::TypeProtect(VmMapEntry& entry, u64 start_block, u64 end_block, DmemMemoryType mtype,
                            MemoryProt prot) {
    DmemBlock* blocks = entry.object->blockpool.blocks.data();
    const bool writeback = mtype != DmemMemoryType::WcGarlic;
    const bool onion = writeback && mtype != DmemMemoryType::WbGarlic;

    s32 cached_delta = 0;
    for (u64 block = start_block; block < end_block; ++block) {
        if (blocks[block].valid && bool(blocks[block].writeback) != writeback) {
            cached_delta += writeback ? 1 : -1;
        }
    }
    {
        std::scoped_lock lk{mutex};
        cached.allocated_blocks += cached_delta;
        flushed.allocated_blocks -= cached_delta;
    }

    for (u64 block = start_block; block < end_block; ++block) {
        if (blocks[block].valid) {
            blocks[block].onion = onion;
            blocks[block].writeback = writeback;
            blocks[block].prot_cpu = BlockCpuProt(prot);
            blocks[block].prot_gpu = BlockGpuProt(prot);
        }
    }
    ProtectCommittedRuns(impl, entry.start - entry.offset, blocks, start_block, end_block, prot);
}

bool Blockpool::Commit(u32 count, bool onion, bool writeback, u32* out_blocks) {
    std::scoped_lock lk{mutex};

    if (count > (cached.available_blocks + flushed.available_blocks)) {
        return false;
    }

    while (count) {
        if (onion) {
            const u32 cached_available = cached.available_blocks;
            if (count <= cached_available) {
                cached.Allocate(count, out_blocks);
            } else {
                const u32 flushed_count = count - cached_available;
                cached.Allocate(cached_available, out_blocks);
                flushed.Allocate(flushed_count, out_blocks + cached_available);
            }
            break;
        } else {
            if (count <= flushed.available_blocks) {
                flushed.Allocate(count, out_blocks);
                break;
            }
            if (cached.available_blocks < 32) {
                const u32 flushed_available = flushed.available_blocks;
                const u32 cached_count = count - flushed_available;
                cached.Allocate(cached_count, out_blocks);
                flushed.Allocate(flushed_available, out_blocks + cached_count);
                break;
            }
        }
        Flush();
    }

    if (writeback) {
        cached.allocated_blocks += count;
    } else {
        flushed.allocated_blocks += count;
    }

    return true;
}

void Blockpool::Decommit(DmemBlock* blocks, u32 count) {
    std::scoped_lock lk{mutex};

    for (; count; ++blocks, --count) {
        if (!blocks->valid) {
            continue;
        }

        Bitmap* bitmap;
        if (blocks->writeback) {
            --cached.allocated_blocks;
            ++cached.available_blocks;
            bitmap = &cached;
        } else {
            --flushed.allocated_blocks;
            ++flushed.available_blocks;
            bitmap = &flushed;
        }
        u32 block = blocks->block;
        bitmap->bits_l0[block >> Bitmap::LEVEL_SHIFT] |= (u64{1} << (block & Bitmap::LEVEL_MASK));
        block >>= Bitmap::LEVEL_SHIFT;
        bitmap->bits_l1[block >> Bitmap::LEVEL_SHIFT] |= (u64{1} << (block & Bitmap::LEVEL_MASK));
        block >>= Bitmap::LEVEL_SHIFT;
        bitmap->bits_l2 |= (u64{1} << block);

        blocks->raw = 0u;
    }
}

void Blockpool::Flush() {
    for (u32 i = 0; i < flushed.bits_l0.size(); i++) {
        flushed.bits_l0[i] |= std::exchange(cached.bits_l0[i], u64{0});
    }
    for (u32 i = 0; i < flushed.bits_l1.size(); i++) {
        flushed.bits_l1[i] |= std::exchange(cached.bits_l1[i], u64{0});
    }
    flushed.bits_l2 |= std::exchange(cached.bits_l2, u64{0});
    flushed.available_blocks += std::exchange(cached.available_blocks, 0u);
}

void Blockpool::Query(VAddr addr, VAddr base, u64 size, const DmemBlock* blocks,
                      ::Libraries::Kernel::OrbisVirtualQueryInfo* info) {
    VAddr start = base;
    VAddr end = base + size;
    const auto next_name = blockpool_names.upper_bound(addr);
    bool in_name = false;
    if (next_name != blockpool_names.begin()) {
        const auto& prev = std::prev(next_name)->second;
        in_name = addr < prev.end;
        if (in_name) {
            start = std::max(start, prev.start);
            end = std::min(end, prev.end);
        } else {
            start = std::max(start, prev.end);
        }
    }
    if (!in_name && next_name != blockpool_names.end()) {
        end = std::min(end, next_name->second.start);
    }
    const u64 block_min = Blockpool::ToBlocks(start - base);
    const u64 block_max = Blockpool::ToBlocks(end - base);
    const u64 query_block = Blockpool::ToBlocks(addr - base);
    const auto vm_block = blocks[query_block];
    u64 start_block = query_block;
    u64 end_block = query_block + 1;
    while (start_block > block_min && blocks[start_block - 1].Props() == vm_block.Props()) {
        --start_block;
    }
    while (end_block < block_max && blocks[end_block].Props() == vm_block.Props()) {
        ++end_block;
    }
    info->start = base + Blockpool::ToBytes(start_block);
    info->end = base + Blockpool::ToBytes(end_block);
    const u32 prot_cpu = (vm_block.prot_cpu >> 1) ? 3 : vm_block.prot_cpu & 1;
    info->protection = (vm_block.prot_gpu << 4) | prot_cpu;
    if (vm_block.valid) {
        info->memory_type = 10;
        if (!vm_block.writeback || vm_block.onion) {
            info->memory_type = 0;
        }
        if (!vm_block.writeback && !vm_block.onion) {
            info->memory_type = 3;
        }
    }
    info->is_committed = vm_block.valid;
    info->is_pooled = 1;
    info->offset = info->start - base;
}

void Blockpool::SetName(VAddr start, VAddr end, const char* name) {
    NameSplit(start, end);
    if (name[0] == '\0') {
        return;
    }
    NameEntry entry{start, end, {}};
    std::strncpy(entry.name, name, 32);
    auto [it, _] = blockpool_names.emplace(start, entry);

    // Try merge with prev.
    if (it != blockpool_names.begin()) {
        auto prev = std::prev(it);
        if (prev->second.end == start && std::strcmp(prev->second.name, name) == 0) {
            prev->second.end = end;
            blockpool_names.erase(it);
            it = prev;
        }
    }
    // Try merge with next.
    auto next = std::next(it);
    if (next != blockpool_names.end() && next->second.start == it->second.end &&
        std::strcmp(next->second.name, it->second.name) == 0) {
        it->second.end = next->second.end;
        blockpool_names.erase(next);
    }
}

void Blockpool::NameSplit(VAddr start, VAddr end) {
    auto it = blockpool_names.lower_bound(start);
    if (it != blockpool_names.begin()) {
        --it;
    }
    while (it != blockpool_names.end() && it->second.start < end) {
        auto& entry = it->second;
        if (entry.end <= start) {
            ++it;
            continue;
        }
        if (entry.start < start && entry.end > end) {
            NameEntry right{end, entry.end, {}};
            std::memcpy(right.name, entry.name, sizeof(entry.name));
            entry.end = start;
            blockpool_names.emplace(end, right);
            return;
        }
        if (entry.start < start) {
            entry.end = start;
            ++it;
            continue;
        }
        if (entry.end > end) {
            entry.start = end;
            return;
        }
        it = blockpool_names.erase(it);
    }
}

// Matches kernel.c sys_blockpool_open (0xffffffff82472280)
SyscallResult SysBlockpoolOpen(KThread&, u32 flags) {
    if ((flags & 0xffafffffU) != 0) {
        return SyscallResult::Err(KernelError::Inval);
    }
    auto* h = Common::Singleton<FileSys::HandleTable>::Instance();
    const s32 fd = h->CreateHandle();
    auto* file = h->GetFile(fd);
    file->is_opened = true;
    file->type = FileSys::FileType::Blockpool;
    file->device = Devices::BlockpoolDevice::Create(static_cast<u32>(fd), nullptr, 0, 0);
    return SyscallResult::Ok(static_cast<u64>(static_cast<s64>(fd)));
}

static bool IsValidBlockpoolType(u32 mtype) {
    return mtype <= 10 && (((0x409ULL >> mtype) & 1ULL) != 0);
}

// Matches kernel.c sys_blockpool_map (0xffffffff824743d0)
SyscallResult SysBlockpoolMap(KThread&, VAddr addr, u64 len, u32 mtype, u32 prot, s32 flags) {
    auto* memory = Memory::Instance();
    auto& vm_map = memory->GetVmMap();
    auto& blockpool = memory->GetBlockpool();

    if (addr < vm_map.MinOffset() || addr >= vm_map.MaxOffset() || len > vm_map.MaxOffset() - addr) {
        return SyscallResult::Err(KernelError::Inval);
    }
    if (((addr | len) & 0xffffULL) != 0 || flags != 0) {
        return SyscallResult::Err(KernelError::Inval);
    }
    if (!IsValidBlockpoolType(mtype) || (prot & ~0x33U) != 0) {
        return SyscallResult::Err(KernelError::Inval);
    }
    if (mtype == 10 && (prot & 0x22U) != 0) {
        return SyscallResult::Err(KernelError::Acces);
    }

    std::shared_lock lk{vm_map.lock};
    auto [entry, found] = vm_map.LookupEntryReadOnly(addr);
    if (!found || !entry->IsBlockpool() || len > entry->end - addr) {
        return SyscallResult::Err(KernelError::Inval);
    }
    if (len == 0) {
        return SyscallResult::Ok(0);
    }
    if (blockpool.HasCommittedBlocks(*entry, addr, len)) {
        return SyscallResult::Err(KernelError::Busy);
    }
    if (!blockpool.Map(*entry, addr, len, static_cast<MemoryProt>(prot), static_cast<s32>(mtype))) {
        return SyscallResult::Err(KernelError::NoMem);
    }
    return SyscallResult::Ok(0);
}

// Matches kernel.c sys_blockpool_unmap (0xffffffff82474cd0)
SyscallResult SysBlockpoolUnmap(KThread&, VAddr addr, u64 len, s32 flags) {
    auto* memory = Memory::Instance();
    auto& vm_map = memory->GetVmMap();
    auto& blockpool = memory->GetBlockpool();

    if (addr < vm_map.MinOffset() || addr >= vm_map.MaxOffset() || len > vm_map.MaxOffset() - addr) {
        return SyscallResult::Err(KernelError::Inval);
    }
    if (((addr | len) & 0xffffULL) != 0 || flags != 0) {
        return SyscallResult::Err(KernelError::Inval);
    }

    std::shared_lock lk{vm_map.lock};
    auto [entry, found] = vm_map.LookupEntryReadOnly(addr);
    if (!found || !entry->IsBlockpool() || len > entry->end - addr) {
        return SyscallResult::Err(KernelError::Inval);
    }
    if (len != 0) {
        blockpool.UnmapRange(*entry, addr, len);
    }
    return SyscallResult::Ok(0);
}

// Matches kernel.c sys_blockpool_batch (0xffffffff82474dc0)
SyscallResult SysBlockpoolBatch(KThread&, const BlockpoolBatchEntry* entries, s32 n, s32* index_out,
                                s32 flags) {
    u32 processed = 0;
    const auto finish = [&](KernelError err) -> SyscallResult {
        if (index_out != nullptr) {
            *index_out = static_cast<s32>(processed);
        }
        return err == KernelError::Ok ? SyscallResult::Ok(0) : SyscallResult::Err(err);
    };

    if (flags != 0 || n < 0) {
        return finish(KernelError::Inval);
    }
    if (n == 0) {
        return finish(KernelError::Ok);
    }
    if (entries == nullptr) {
        return finish(KernelError::Fault);
    }

    auto* memory = Memory::Instance();
    auto& vm_map = memory->GetVmMap();
    auto& blockpool = memory->GetBlockpool();

    BlockpoolBatchEntry cur = entries[0];
    std::shared_lock lk{vm_map.lock};
    auto [entry, found] = vm_map.LookupEntryReadOnly(cur.commit.addr);
    if (!found || !entry->IsBlockpool()) {
        return finish(KernelError::Inval);
    }

    const VAddr vm_start = entry->start;
    const VAddr vm_end = entry->end;
    const VAddr obj_base = entry->start - entry->offset;
    const auto valid_range = [&](VAddr addr, u64 len) -> bool {
        return addr >= vm_start && addr < vm_end && len <= vm_end - addr &&
               ((addr | len) & 0xffffULL) == 0;
    };

    const u32 count = static_cast<u32>(n);
    KernelError ret = KernelError::Ok;
    for (u32 i = 0; i < count; ++i) {
        if (i != 0) {
            cur = entries[i];
        }
        processed = i;

        switch (cur.op) {
        case BlockpoolBatchOp::Commit: {
            const VAddr addr = cur.commit.addr;
            const u64 len = cur.commit.len;
            const u8 prot = cur.commit.prot;
            const u8 mtype = cur.commit.type;
            if ((prot & ~0x33U) != 0 || !valid_range(addr, len) || cur.flags != 0 ||
                !IsValidBlockpoolType(mtype)) {
                ret = KernelError::Inval;
                break;
            }
            if (mtype == 10 && (prot & 0x22U) != 0) {
                ret = KernelError::Acces;
                break;
            }
            if (len != 0) {
                if (blockpool.HasCommittedBlocks(*entry, addr, len)) {
                    ret = KernelError::Busy;
                    break;
                }
                if (!blockpool.Map(*entry, addr, len, static_cast<MemoryProt>(prot),
                                   static_cast<s32>(mtype))) {
                    ret = KernelError::NoMem;
                    break;
                }
            }
            break;
        }
        case BlockpoolBatchOp::Decommit: {
            const VAddr addr = cur.decommit.addr;
            const u64 len = cur.decommit.len;
            if (!valid_range(addr, len) || cur.flags != 0) {
                ret = KernelError::Inval;
                break;
            }
            if (len != 0) {
                blockpool.UnmapRange(*entry, addr, len);
            }
            break;
        }
        case BlockpoolBatchOp::Protect: {
            const VAddr addr = cur.protect.addr;
            const u64 len = cur.protect.len;
            const u8 prot = cur.protect.prot;
            if ((prot & ~0x33U) != 0 || !valid_range(addr, len) || cur.flags != 0) {
                ret = KernelError::Inval;
                break;
            }
            if (len != 0) {
                ret = blockpool.Protect(*entry, Blockpool::ToBlocks(addr - obj_base),
                                        Blockpool::ToBlocks(addr + len - obj_base),
                                        static_cast<MemoryProt>(prot));
            }
            break;
        }
        case BlockpoolBatchOp::TypeProtect: {
            const VAddr addr = cur.type_protect.addr;
            const u64 len = cur.type_protect.len;
            const u8 prot = cur.type_protect.prot;
            const u8 mtype = cur.type_protect.type;
            if ((prot & ~0x33U) != 0 || !valid_range(addr, len) || cur.flags != 0 ||
                !IsValidBlockpoolType(mtype)) {
                ret = KernelError::Inval;
                break;
            }
            if (len != 0) {
                blockpool.TypeProtect(*entry, Blockpool::ToBlocks(addr - obj_base),
                                      Blockpool::ToBlocks(addr + len - obj_base),
                                      static_cast<DmemMemoryType>(mtype),
                                      static_cast<MemoryProt>(prot));
            }
            break;
        }
        case BlockpoolBatchOp::Move: {
            const VAddr dst = cur.move.dst;
            const VAddr src = cur.move.src;
            const u64 len = cur.move.len;
            if (!valid_range(dst, len) || !valid_range(src, len) || cur.flags != 0) {
                ret = KernelError::Inval;
                break;
            }
            if (src != dst && len != 0) {
                ret = blockpool.Move(*entry, dst, src, len);
            }
            break;
        }
        default:
            ret = KernelError::NotSup;
            break;
        }

        if (ret != KernelError::Ok) {
            return finish(ret);
        }
        processed = i + 1;
    }

    return finish(KernelError::Ok);
}

} // namespace Core
