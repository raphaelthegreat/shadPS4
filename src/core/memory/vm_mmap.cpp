// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include <algorithm>
#include <cstring>
#include <limits>
#include <string_view>

#include "core/libraries/kernel/memory.h"
#include "core/memory/dmem_map.h"
#include "core/memory/kernel.h"
#include "core/memory/vm_mmap.h"

namespace Core {

// Matches kernel.c sys_mprotect (0xffffffff822efc90)
KernelError SysMprotect(KThread&, VAddr addr, u64 len, u32 prot) {
    const VAddr start = addr & ~u64{0x3fff};
    const u64 offset = addr & u64{0x3fff};
    if (len > std::numeric_limits<u64>::max() - offset - 0x3fff) {
        return KernelError::Inval;
    }
    const u64 alen = (offset + 0x3fff + len) & ~u64{0x3fff};
    if (start + alen < start) {
        return KernelError::Inval;
    }
    const auto eff_prot = static_cast<MemoryProt>(((prot >> 1) & 1) | (prot & 0x37));
    auto* memory = Core::Memory::Instance();
    return memory->Protect(start, alen, eff_prot);
}

// Matches kernel.c sys_madvise (75, 0xffffffff822f0a50 -> vm_mmap.c)
KernelError SysMadvise(KThread&, VAddr addr, u64 len, s32 behav) {
    const auto ubehav = static_cast<u32>(behav);
    if (ubehav == 10) { // MADV_PROTECT
        return KernelError::Perm;
    }
    if (ubehav >= 10) {
        return KernelError::Inval;
    }

    auto* memory = Core::Memory::Instance();
    auto& vm_map = memory->GetVmMap();
    if (addr < vm_map.MinOffset()) {
        return KernelError::Inval;
    }
    const VAddr end = addr + len;
    if (end < addr || end > vm_map.MaxOffset()) {
        return KernelError::Inval;
    }

    const VAddr aligned_start = addr & ~u64{0x3fff};
    const VAddr aligned_end = (end + 0x3fffULL) & ~u64{0x3fff};
    return vm_map.Madvise(aligned_start, aligned_end, ubehav);
}

// Matches kernel.c sys_mlock (203, 0xffffffff822f1070)
KernelError SysMlock(KThread&, VAddr addr, u64 len) {
    const VAddr last = addr + len;
    if (last < addr) {
        return KernelError::Inval;
    }
    const VAddr start = addr & ~u64{0x3fff};
    const VAddr end = (last + 0x3fffULL) & ~u64{0x3fff};
    if (end < addr) {
        return KernelError::Inval;
    }
    auto* memory = Core::Memory::Instance();
    const KernelError err = memory->GetVmMap().Wire(start, end, VmMapWireFlags::User);
    return err == KernelError::Ok ? KernelError::Ok : KernelError::NoMem;
}

// Matches kernel.c sys_mname (0xffffffff822f0a50)
KernelError SysMname(KThread&, VAddr addr, u64 len, const char* name) {
    auto* memory = Core::Memory::Instance();
    auto& vm_map = memory->GetVmMap();
    if (addr < vm_map.MinOffset() || addr >= vm_map.MaxOffset() || len > vm_map.MaxOffset() - addr) {
        return KernelError::Inval;
    }
    if (name == nullptr) {
        return KernelError::Fault;
    }
    constexpr size_t MaxNameLen = 0x20;
    const size_t name_len = strnlen(name, MaxNameLen);
    if (name_len >= MaxNameLen) {
        return KernelError::NameTooLong;
    }

    memory->NameVirtualRange(addr, len, std::string_view(name, name_len));
    return KernelError::Ok;
}

// Matches kernel.c sys_mmap (0xffffffff822ed210)
SyscallResult SysMmap(KThread&, VAddr addr, u64 len, s32 prot, s32 flags, s32 fd, u64 pos) {
    auto* memory = Core::Memory::Instance();
    const auto mem_prot = static_cast<MemoryProt>(prot);
    const auto mem_flags = static_cast<MemoryMapFlags>(flags);
    const KernelError error = memory->MapMemory(&addr, len, mem_prot, mem_flags, fd, pos, "anon");
    if (error != KernelError::Ok) {
        return SyscallResult::Err(error);
    }
    return SyscallResult::Ok(addr);
}

// Matches kernel.c sys_munmap (73, 0xffffffff822df030)
KernelError SysMunmap(KThread&, VAddr addr, u64 len) {
    if (len == 0) {
        return KernelError::Inval;
    }

    auto* memory = Core::Memory::Instance();
    if (memory == nullptr) {
        return KernelError::Inval;
    }

    const VAddr start = addr & ~0x3fffULL;
    const u64 aligned_len = ((addr & 0x3fffULL) + 0x3fffULL + len) & ~0x3fffULL;
    if (aligned_len < len) {
        return KernelError::Inval;
    }
    const VAddr end = start + aligned_len;
    if (end < start) {
        return KernelError::Inval;
    }

    const auto& vm_map = memory->GetVmMap();
    if (start < vm_map.MinOffset() || end > vm_map.MaxOffset()) {
        return KernelError::Inval;
    }

    return memory->UnmapMemory(addr, len);
}

// Matches kernel.c sys_query_memory_protection (547, 0xffffffff822df1a0)
KernelError SysQueryMemoryProtection(KThread&, VAddr addr, void* info_out) {
    struct QueryMemoryProtInfo {
        VAddr start;
        VAddr end;
        s32 prot;
        u32 eflags;
    };
    static_assert(sizeof(QueryMemoryProtInfo) == 0x18);

    if (info_out == nullptr) {
        return KernelError::Fault;
    }
    auto* memory = Core::Memory::Instance();
    if (memory == nullptr) {
        return KernelError::Inval;
    }

    VAddr start = 0;
    VAddr end = 0;
    u32 prot = 0;
    VmEntryFlags eflags{};
    const KernelError err = memory->QueryProtection(addr, &start, &end, &prot, &eflags);
    if (err != KernelError::Ok) {
        return err;
    }

    const QueryMemoryProtInfo info{
        .start = start,
        .end = end,
        .prot = static_cast<s32>(prot),
        .eflags = static_cast<u32>(eflags),
    };
    std::memcpy(info_out, &info, sizeof(info));
    return KernelError::Ok;
}

// Matches kernel.c sys_batch_map (548, 0xffffffff822f0240)
KernelError SysBatchMap(KThread& td, s32 fd, u32 flags,
                        const Libraries::Kernel::OrbisKernelBatchMapEntry* entries,
                        s32 number_of_entries, s32* number_of_entries_out) {
    static_assert(sizeof(Libraries::Kernel::OrbisKernelBatchMapEntry) == 0x20);

    if (number_of_entries < 0) {
        if (number_of_entries_out != nullptr) {
            *number_of_entries_out = 0;
        }
        return KernelError::Inval;
    }
    if ((flags & 0xe0bffb6fu) != 0) {
        return KernelError::Inval;
    }

    auto* memory = Core::Memory::Instance();
    if (memory == nullptr) {
        return KernelError::Inval;
    }

    s32 num_out = 0;
    KernelError ret = KernelError::Ok;

    if (number_of_entries > 0) {
        if (entries == nullptr) {
            ret = KernelError::Fault;
        } else {
            const u32 sdk_version = memory->GetVmMap().SdkVersion();
            for (s32 i = 0; i < number_of_entries; ++i) {
                const auto node = entries[i];
                const u8 raw_prot = static_cast<u8>(node.protection);
                ret = KernelError::Inval;

                switch (node.operation) {
                case Libraries::Kernel::MemoryOpTypes::ORBIS_KERNEL_MAP_OP_MAP_DIRECT: {
                    if ((flags & 0x400u) == 0 && sdk_version > 0x24fffffu) {
                        const auto res = SysMmapDmem(td, node.start, node.length, -1, raw_prot,
                                                     flags, node.offset);
                        ret = res.error;
                    } else if ((node.start & 0x3fffu) == 0 && (node.length & 0x3fffu) == 0 &&
                               (node.offset & 0x8000000000003fffULL) == 0 &&
                               (raw_prot & 0xc8u) == 0) {
                        const auto res =
                            SysMmap(td, node.start, node.length, static_cast<s32>(raw_prot),
                                    static_cast<s32>(flags | 1u), fd, node.offset);
                        ret = res.error;
                    }
                    break;
                }
                case Libraries::Kernel::MemoryOpTypes::ORBIS_KERNEL_MAP_OP_UNMAP: {
                    if ((node.start & 0x3fffu) == 0 && (node.length & 0x3fffu) == 0) {
                        ret = memory->UnmapMemory(node.start, node.length);
                    }
                    break;
                }
                case Libraries::Kernel::MemoryOpTypes::ORBIS_KERNEL_MAP_OP_PROTECT: {
                    if ((node.start & 0x3fffu) == 0 && (node.length & 0x3fffu) == 0 &&
                        (raw_prot & 0xc8u) == 0 && node.start + node.length >= node.start) {
                        const u32 eff_prot = (raw_prot & 0x37u) | ((raw_prot >> 1) & 1u);
                        ret = memory->Protect(node.start, node.length,
                                              static_cast<MemoryProt>(eff_prot));
                    }
                    break;
                }
                case Libraries::Kernel::MemoryOpTypes::ORBIS_KERNEL_MAP_OP_MAP_FLEXIBLE: {
                    if ((node.start & 0x3fffu) == 0 && (node.length & 0x3fffu) == 0 &&
                        (raw_prot & 0xc8u) == 0) {
                        const auto res =
                            SysMmap(td, node.start, node.length, static_cast<s32>(raw_prot),
                                    static_cast<s32>(flags | 0x1000u), -1, 0);
                        ret = res.error;
                    }
                    break;
                }
                case Libraries::Kernel::MemoryOpTypes::ORBIS_KERNEL_MAP_OP_TYPE_PROTECT: {
                    const u32 eff_prot = (raw_prot & 2u) != 0 ? (raw_prot | 1u) : raw_prot;
                    ret = memory->ProtectType(node.start, node.length,
                                              static_cast<DmemMemoryType>(node.type),
                                              static_cast<MemoryProt>(eff_prot));
                    break;
                }
                default:
                    ret = KernelError::Inval;
                    break;
                }

                if (ret != KernelError::Ok) {
                    break;
                }
                ++num_out;
            }
        }
    }

    if (number_of_entries_out != nullptr) {
        *number_of_entries_out = num_out;
    }
    return ret;
}

// Matches kernel.c sys_virtual_query (572, 0xffffffff822ef7e0)
KernelError SysVirtualQuery(KThread&, VAddr addr, u32 flags, void* info, u64 info_size) {
    auto* memory = Core::Memory::Instance();
    if (memory == nullptr) {
        return KernelError::Inval;
    }

    addr &= ~0x3fffULL;
    if (addr > memory->GetVmMap().MaxOffset()) {
        return KernelError::Inval;
    }

    Libraries::Kernel::OrbisVirtualQueryInfo qinfo{};
    static_assert(sizeof(qinfo) == 0x48);
    const KernelError error = memory->VirtualQuery(addr, static_cast<s32>(flags), &qinfo);
    if (error != KernelError::Ok) {
        return error;
    }

    const size_t copy_size = std::min<size_t>(static_cast<u32>(info_size), sizeof(qinfo));
    if (copy_size != 0) {
        if (info == nullptr) {
            return KernelError::Fault;
        }
        std::memcpy(info, &qinfo, copy_size);
    }
    return KernelError::Ok;
}

} // namespace Core
