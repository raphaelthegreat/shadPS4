// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include <algorithm>
#include <array>
#include <cstring>
#include <mutex>
#include <random>
#include <string>

#include "common/elf_info.h"
#include "common/logging/log.h"
#include "core/libraries/kernel/process.h"
#include "core/libraries/kernel/time.h"
#include "core/memory/dynlib.h"
#include "core/memory/kernel.h"
#include "core/memory/sysctl.h"
#include "core/memory/thr.h"

namespace Core {

namespace {

constexpr s32 CtlAutoStart = 0x100;

std::mutex g_sysctl_lock;
std::once_flag g_sysctl_init_flag;
SysctlOidList g_sysctl_children{};
s32 g_next_auto_oid = CtlAutoStart;

// Static OID lists for standard hierarchy nodes
SysctlOidList g_sysctl_node_sysctl{};
SysctlOidList g_sysctl_node_kern{};
SysctlOidList g_sysctl_node_kern_smp{};
SysctlOidList g_sysctl_node_kern_sched{};
SysctlOidList g_sysctl_node_kern_proc{};
SysctlOidList g_sysctl_node_vm{};
SysctlOidList g_sysctl_node_vm_budgets{};
SysctlOidList g_sysctl_node_vm_ps4dev{};
SysctlOidList g_sysctl_node_hw{};
SysctlOidList g_sysctl_node_machdep{};
SysctlOidList g_sysctl_node_machdep_bootparams{};
SysctlOidList g_sysctl_node_dev{};
SysctlOidList g_sysctl_node_dev_cpu{};
SysctlOidList g_sysctl_node_dev_cpu_0{};

void SysctlRegisterOidLocked(SysctlOid* oidp) {
    SysctlOidList* parent = oidp->oid_parent;
    for (SysctlOid* cur = parent->slh_first; cur != nullptr; cur = cur->oid_link) {
        if (std::strcmp(cur->oid_name, oidp->oid_name) == 0) {
            if ((cur->oid_kind & CtlTypeMask) == CtlTypeNode) {
                ++cur->oid_refcnt;
                return;
            }
            LOG_WARNING(Core, "sysctl_register_oid: can't re-use a leaf ({})", cur->oid_name);
            return;
        }
    }

    if (oidp->oid_number == OidAuto) {
        oidp->oid_number = g_next_auto_oid++;
    }
    const s32 number = oidp->oid_number;

    SysctlOid* head = parent->slh_first;
    if (head != nullptr && number >= head->oid_number) {
        SysctlOid* prev = head;
        while (prev->oid_link != nullptr && prev->oid_link->oid_number <= number) {
            prev = prev->oid_link;
        }
        oidp->oid_link = prev->oid_link;
        prev->oid_link = oidp;
        return;
    }

    oidp->oid_link = head;
    parent->slh_first = oidp;
}

// Matches kernel.c sysctl_root (0xffffffff8225ee60)
KernelError SysctlRootLocked(std::unique_lock<std::mutex>& lock, const s32* name, size_t namelen,
                             SysctlReq* req) {
    size_t indx = 0;
    SysctlOidList* lsp = &g_sysctl_children;

    while (true) {
        SysctlOid* oid = lsp->slh_first;
        while (oid != nullptr && oid->oid_number != name[indx]) {
            oid = oid->oid_link;
        }
        if (oid == nullptr) {
            return KernelError::NoEnt;
        }

        const u32 oid_kind = oid->oid_kind;
        ++indx;

        if ((oid_kind & CtlTypeMask) == CtlTypeNode) {
            if (indx < namelen && oid->oid_handler == nullptr) {
                lsp = static_cast<SysctlOidList*>(oid->oid_arg1);
                if (indx == CtlMaxName) {
                    return KernelError::NoEnt;
                }
                continue;
            }
        } else if (indx != namelen) {
            return KernelError::NotDir;
        }

        if ((oid_kind & CtlTypeMask) == CtlTypeNode && oid->oid_handler == nullptr) {
            return KernelError::IsDir;
        }

        if (req->newptr != nullptr && (oid_kind & CtlFlagWr) == 0) {
            return KernelError::Perm;
        }

        if (oid->oid_handler == nullptr) {
            return KernelError::Inval;
        }

        void* arg1 = oid->oid_arg1;
        intptr_t arg2 = oid->oid_arg2;
        if ((oid_kind & CtlTypeMask) == CtlTypeNode) {
            arg1 = const_cast<s32*>(name + indx);
            arg2 = static_cast<intptr_t>(namelen - indx);
        }

        ++oid->oid_running;
        lock.unlock();
        const KernelError error = oid->oid_handler(oid, arg1, arg2, req);
        lock.lock();
        --oid->oid_running;
        return error;
    }
}

// Matches kernel.c sysctl_sysctl_name2oid (0xffffffff8225f910)
KernelError SysctlSysctlName2Oid(SysctlOid*, void*, intptr_t, SysctlReq* req) {
    if (req->newlen == 0) {
        return KernelError::NoEnt;
    }
    if (req->newlen >= 0x400) {
        return KernelError::NameTooLong;
    }

    std::string name(req->newlen, '\0');
    KernelError error = req->newfunc(req, name.data(), req->newlen);
    if (error != KernelError::Ok) {
        return error;
    }

    std::array<s32, CtlMaxName> oid{};
    u32 oid_len = 0;

    {
        std::scoped_lock lock{g_sysctl_lock};
        if (!name.empty() && name.back() == '.') {
            name.pop_back();
        }
        if (name.empty()) {
            error = KernelError::NoEnt;
        } else {
            size_t pos = 0;
            SysctlOid* cur = g_sysctl_children.slh_first;
            error = KernelError::NoEnt;

            while (cur != nullptr && oid_len < CtlMaxName) {
                const size_t dot = name.find('.', pos);
                const std::string_view segment =
                    dot == std::string::npos ? std::string_view(name).substr(pos)
                                             : std::string_view(name).substr(pos, dot - pos);
                if (segment == cur->oid_name) {
                    oid[oid_len++] = cur->oid_number;
                    if (dot == std::string::npos) {
                        error = KernelError::Ok;
                        break;
                    }
                    if ((cur->oid_kind & CtlTypeMask) != CtlTypeNode ||
                        cur->oid_handler != nullptr) {
                        error = KernelError::NoEnt;
                        break;
                    }
                    cur = static_cast<SysctlOidList*>(cur->oid_arg1)->slh_first;
                    pos = dot + 1;
                } else {
                    cur = cur->oid_link;
                }
            }
        }
    }

    if (error != KernelError::Ok) {
        LOG_WARNING(Core, "sysctl_name2oid: unknown sysctl '{}'", name);
        return error;
    }

    return req->oldfunc(req, oid.data(), static_cast<size_t>(oid_len) * sizeof(s32));
}

// Matches kernel.c sysctl_kern_arandom (0xffffffff82330050)
KernelError SysctlKernArandom(SysctlOid*, void*, intptr_t, SysctlReq* req) {
    const size_t len = std::min<size_t>(req->oldlen, 256);
    std::array<u8, 256> buf{};
    std::random_device rd;
    for (size_t i = 0; i < len; i += sizeof(u32)) {
        const u32 val = rd();
        const size_t chunk = std::min(sizeof(u32), len - i);
        std::memcpy(buf.data() + i, &val, chunk);
    }
    return req->oldfunc(req, buf.data(), len);
}

KernelError SysctlKernUsrStack(SysctlOid* oidp, void*, intptr_t, SysctlReq* req) {
    u64 usrstack = 0;
    if (req->proc != nullptr) {
        usrstack = req->proc->initial_stack_start + req->proc->initial_stack_size;
    }
    return SysctlHandle64(oidp, &usrstack, 0, req);
}

KernelError SysctlKernSdkVersion(SysctlOid* oidp, void*, intptr_t, SysctlReq* req) {
    s32 sdk_version = GetGuestCompiledSdkVersion();
    return SysctlHandleInt(oidp, &sdk_version, 0, req);
}

KernelError SysctlKernNeoMode(SysctlOid* oidp, void*, intptr_t, SysctlReq* req) {
    s32 neomode = IsGuestNeoMode();
    return SysctlHandleInt(oidp, &neomode, 0, req);
}

// Matches kernel.c sysctl_kern_cpumode (0xffffffff8244dac0) / cpumode_game_exec
KernelError SysctlKernCpuMode(SysctlOid*, void*, intptr_t, SysctlReq* req) {
    constexpr s32 CpuMode6Cpu = 0;
    constexpr s32 CpuMode7CpuLow = 1;
    constexpr s32 CpuMode7CpuNormal = 5;

    const s32 sdk_version = GetGuestCompiledSdkVersion();
    const s32 mode = sdk_version < 0x3000000 ? CpuMode6Cpu : CpuMode7CpuNormal;
    (void)CpuMode7CpuLow;
    return req->oldfunc(req, &mode, sizeof(mode));
}

KernelError SysctlKernProcPtc(SysctlOid* oidp, void*, intptr_t, SysctlReq* req) {
    u64 ptc = Libraries::Kernel::Dev::GetInitialPtc();
    return SysctlHandle64(oidp, &ptc, 0, req);
}

// Matches kernel.c sysctl_kern_proc_sanitizer (0xffffffff82765c20)
KernelError SysctlKernProcSanitizer(SysctlOid*, void*, intptr_t, SysctlReq* req) {
    const u32 sanitizer = 0;
    return req->oldfunc(req, &sanitizer, sizeof(sanitizer));
}

// Matches kernel.c sysctl_kern_proc_appinfo (0xffffffff82765110)
KernelError SysctlKernProcAppInfo(SysctlOid*, void* arg1, intptr_t arg2, SysctlReq* req) {
    if (arg2 != 1 || req->oldlen > sizeof(KernelAppInfo)) {
        return KernelError::Inval;
    }
    if (req->proc == nullptr) {
        return KernelError::Srch;
    }

    const s32 pid = *static_cast<const s32*>(arg1);
    if (pid != req->proc->p_pid) {
        return KernelError::Srch;
    }

    if (!req->proc->app_info_initialized) {
        req->proc->app_info = {};
        req->proc->app_info.has_param_sfo = 1;
        const auto serial = Common::ElfInfo::Instance().GameSerial();
        std::strncpy(req->proc->app_info.cusa_name, serial.data(),
                     sizeof(req->proc->app_info.cusa_name));
        req->proc->app_info_initialized = true;
    }

    const s32 prev_mmap_flags = req->proc->app_info.mmap_flags;
    KernelError error = req->oldfunc(req, &req->proc->app_info, req->oldlen);
    if (error == KernelError::Ok && req->newlen == sizeof(KernelAppInfo)) {
        KernelAppInfo new_info{};
        error = req->newfunc(req, &new_info, sizeof(new_info));
        if (error == KernelError::Ok) {
            new_info.mmap_flags |= (prev_mmap_flags & 2);
            req->proc->app_info = new_info;
        }
    }
    return error;
}

KernelError SysctlMachdepTscFreq(SysctlOid* oidp, void*, intptr_t, SysctlReq* req) {
    u64 freq = IsGuestNeoMode() ? 2'133'000'000ULL : 1'594'000'000ULL;
    return SysctlHandle64(oidp, &freq, 0, req);
}

KernelError SysctlMachdepBasePs4Mode(SysctlOid* oidp, void*, intptr_t, SysctlReq* req) {
    s32 base_ps4_mode = IsGuestNeoMode() ? 0 : 1;
    return SysctlHandleInt(oidp, &base_ps4_mode, 0, req);
}

// Matches kernel.c sysctl__openpsid (kernel.c:494786)
KernelError SysctlMachdepOpenPsId(SysctlOid*, void*, intptr_t, SysctlReq* req) {
    static constexpr std::array<u8, 16> open_psid = {0x01, 0x02, 0x03, 0x04, 0x05, 0x06,
                                                     0x07, 0x08, 0x09, 0x0a, 0x0b, 0x0c,
                                                     0x0d, 0x0e, 0x0f, 0x10};
    return req->oldfunc(req, open_psid.data(), open_psid.size());
}

KernelError SysctlDevCpu0Freq(SysctlOid* oidp, void*, intptr_t, SysctlReq* req) {
    s32 freq = IsGuestNeoMode() ? 2133 : 1594;
    return SysctlHandleInt(oidp, &freq, 0, req);
}

// Matches kernel.c get_mlock_avail (0xffffffff82599bf0)
KernelError SysctlVmBudgetsMlockAvail(SysctlOid*, void*, intptr_t, SysctlReq* req) {
    u64 avail = 0;
    if (auto* memory = Core::Memory::Instance()) {
        auto& budget = memory->GetBudget();
        const auto idx = static_cast<u8>(memory->GetVmMap().GetProcessBudget());
        std::scoped_lock lock{budget.mutex};
        avail = budget.mlock_limit[idx] - budget.mlock_used[idx];
    }
    return req->oldfunc(req, &avail, sizeof(avail));
}

// Matches kernel.c get_mlock_total (0xffffffff82599c70)
KernelError SysctlVmBudgetsMlockTotal(SysctlOid*, void*, intptr_t, SysctlReq* req) {
    u64 total = 0;
    if (auto* memory = Core::Memory::Instance()) {
        auto& budget = memory->GetBudget();
        const auto idx = static_cast<u8>(memory->GetVmMap().GetProcessBudget());
        std::scoped_lock lock{budget.mutex};
        total = budget.mlock_limit[idx];
    }
    return req->oldfunc(req, &total, sizeof(total));
}

// Static values for read-only scalar/string OIDs
s32 g_kern_osreldate = 0xdbbcc;
s32 g_kern_smp_cpus = 8;
s32 g_kern_sched_cpusetsize = 8;
u64 g_vm_ps4dev_trcmem_total = 0;
u64 g_vm_ps4dev_trcmem_avail = 0;

char g_hw_machine[] = "amd64";
char g_hw_model[] = "PlayStation 4";
s32 g_hw_ncpu = 8;
s32 g_hw_byteorder = 1234;
u64 g_hw_physmem = 8_GB;
u64 g_hw_usermem = 5_GB;
s32 g_hw_pagesize = GUEST_PAGE_SIZE;
s32 g_hw_floatingpt = 1;
char g_hw_machine_arch[] = "amd64";
u64 g_hw_realmem = 8_GB;

SysctlOid g_default_oids[] = {
    // Top-level nodes
    {&g_sysctl_children, nullptr, CtlSysctl, CtlTypeNode | CtlFlagRw | CtlFlagMpsafe,
     &g_sysctl_node_sysctl, 0, "sysctl", nullptr, "N", 0, 0, "Sysctl internal magic"},
    {&g_sysctl_children, nullptr, CtlKern, CtlTypeNode | CtlFlagRw | CtlFlagMpsafe,
     &g_sysctl_node_kern, 0, "kern", nullptr, "N", 0, 0, "High kernel, proc, limits &c"},
    {&g_sysctl_children, nullptr, CtlVm, CtlTypeNode | CtlFlagRw | CtlFlagMpsafe, &g_sysctl_node_vm,
     0, "vm", nullptr, "N", 0, 0, "Virtual memory"},
    {&g_sysctl_children, nullptr, CtlHw, CtlTypeNode | CtlFlagRw | CtlFlagMpsafe, &g_sysctl_node_hw,
     0, "hw", nullptr, "N", 0, 0, "hardware"},
    {&g_sysctl_children, nullptr, CtlMachdep, CtlTypeNode | CtlFlagRw | CtlFlagMpsafe,
     &g_sysctl_node_machdep, 0, "machdep", nullptr, "N", 0, 0, "machine dependent"},
    {&g_sysctl_children, nullptr, OidAuto, CtlTypeNode | CtlFlagRw | CtlFlagMpsafe,
     &g_sysctl_node_dev, 0, "dev", nullptr, "N", 0, 0, "device tree"},

    // sysctl.*
    {&g_sysctl_node_sysctl, nullptr, SysctlName2Oid,
     CtlTypeInt | CtlFlagRw | CtlFlagAnyBody | CtlFlagMpsafe, nullptr, 0, "name2oid",
     &SysctlSysctlName2Oid, "I", 0, 0, ""},

    // kern.*
    {&g_sysctl_node_kern, nullptr, KernOsRelDate, CtlTypeInt | CtlFlagRd | CtlFlagMpsafe,
     &g_kern_osreldate, 0, "osreldate", &SysctlHandleInt, "I", 0, 0, "Kernel version"},
    {&g_sysctl_node_kern, nullptr, KernUsrStack, CtlTypeUlong | CtlFlagRd | CtlFlagMpsafe, nullptr,
     0, "usrstack", &SysctlKernUsrStack, "LU", 0, 0, "Top of user stack"},
    {&g_sysctl_node_kern, nullptr, KernArnd, CtlTypeOpaque | CtlFlagRd | CtlFlagMpsafe, nullptr, 0,
     "arandom", &SysctlKernArandom, "", 0, 0, "arc4rand"},
    {&g_sysctl_node_kern, nullptr, OidAuto, CtlTypeInt | CtlFlagRd | CtlFlagMpsafe, nullptr, 0,
     "sdk_version", &SysctlKernSdkVersion, "I", 0, 0, "Compiled SDK version"},
    {&g_sysctl_node_kern, nullptr, OidAuto, CtlTypeInt | CtlFlagRd | CtlFlagMpsafe, nullptr, 0,
     "neomode", &SysctlKernNeoMode, "I", 0, 0, "Neo mode"},
    {&g_sysctl_node_kern, nullptr, OidAuto, CtlTypeInt | CtlFlagRd | CtlFlagMpsafe, nullptr, 0,
     "cpumode", &SysctlKernCpuMode, "I", 0, 0, "CPU mode"},
    {&g_sysctl_node_kern, nullptr, OidAuto, CtlTypeNode | CtlFlagRw | CtlFlagMpsafe,
     &g_sysctl_node_kern_smp, 0, "smp", nullptr, "N", 0, 0, "SMP"},
    {&g_sysctl_node_kern_smp, nullptr, OidAuto, CtlTypeInt | CtlFlagRd | CtlFlagMpsafe,
     &g_kern_smp_cpus, 0, "cpus", &SysctlHandleInt, "I", 0, 0, "Number of CPUs"},
    {&g_sysctl_node_kern, nullptr, OidAuto, CtlTypeNode | CtlFlagRw | CtlFlagMpsafe,
     &g_sysctl_node_kern_sched, 0, "sched", nullptr, "N", 0, 0, "Scheduler"},
    {&g_sysctl_node_kern_sched, nullptr, OidAuto, CtlTypeInt | CtlFlagRd | CtlFlagMpsafe,
     &g_kern_sched_cpusetsize, 0, "cpusetsize", &SysctlHandleInt, "I", 0, 0, "sizeof(cpuset_t)"},
    {&g_sysctl_node_kern, nullptr, KernProc, CtlTypeNode | CtlFlagRw | CtlFlagMpsafe,
     &g_sysctl_node_kern_proc, 0, "proc", nullptr, "N", 0, 0, "Process table"},
    {&g_sysctl_node_kern_proc, nullptr, KernProcAppInfo,
     CtlTypeNode | CtlFlagRw | CtlFlagAnyBody | CtlFlagMpsafe, nullptr, 0, "appinfo",
     &SysctlKernProcAppInfo, "", 0, 0, "Application info"},
    {&g_sysctl_node_kern_proc, nullptr, KernProcSanitizer, CtlTypeUint | CtlFlagRd | CtlFlagMpsafe,
     nullptr, 0, "sanitizer", &SysctlKernProcSanitizer, "IU", 0, 0, "Sanitizer flags"},
    {&g_sysctl_node_kern_proc, nullptr, OidAuto, CtlTypeU64 | CtlFlagRd | CtlFlagMpsafe, nullptr, 0,
     "ptc", &SysctlKernProcPtc, "QU", 0, 0, "Process time counter"},

    // vm.*
    {&g_sysctl_node_vm, nullptr, OidAuto, CtlTypeNode | CtlFlagRw | CtlFlagMpsafe,
     &g_sysctl_node_vm_budgets, 0, "budgets", nullptr, "N", 0, 0, "VM budget parameters"},
    {&g_sysctl_node_vm_budgets, nullptr, OidAuto, CtlTypeU64 | CtlFlagRd | CtlFlagMpsafe, nullptr,
     0, "mlock_avail", &SysctlVmBudgetsMlockAvail, "QU", 0, 0, "Available mlock budget"},
    {&g_sysctl_node_vm_budgets, nullptr, OidAuto, CtlTypeU64 | CtlFlagRd | CtlFlagMpsafe, nullptr,
     0, "mlock_total", &SysctlVmBudgetsMlockTotal, "QU", 0, 0, "Total mlock budget"},
    {&g_sysctl_node_vm, nullptr, OidAuto, CtlTypeNode | CtlFlagRw | CtlFlagMpsafe,
     &g_sysctl_node_vm_ps4dev, 0, "ps4dev", nullptr, "N", 0, 0, "PS4 dev VM parameters"},
    {&g_sysctl_node_vm_ps4dev, nullptr, OidAuto, CtlTypeU64 | CtlFlagRd | CtlFlagMpsafe,
     &g_vm_ps4dev_trcmem_total, 0, "trcmem_total", &SysctlHandle64, "QU", 0, 0,
     "Total trace memory"},
    {&g_sysctl_node_vm_ps4dev, nullptr, OidAuto, CtlTypeU64 | CtlFlagRd | CtlFlagMpsafe,
     &g_vm_ps4dev_trcmem_avail, 0, "trcmem_avail", &SysctlHandle64, "QU", 0, 0,
     "Available trace memory"},

    // hw.*
    {&g_sysctl_node_hw, nullptr, HwMachine, CtlTypeString | CtlFlagRd | CtlFlagMpsafe, g_hw_machine,
     sizeof(g_hw_machine), "machine", &SysctlHandleString, "A", 0, 0, "Machine class"},
    {&g_sysctl_node_hw, nullptr, HwModel, CtlTypeString | CtlFlagRd | CtlFlagMpsafe, g_hw_model,
     sizeof(g_hw_model), "model", &SysctlHandleString, "A", 0, 0, "Machine model"},
    {&g_sysctl_node_hw, nullptr, HwNcpu, CtlTypeInt | CtlFlagRd | CtlFlagMpsafe, &g_hw_ncpu, 0,
     "ncpu", &SysctlHandleInt, "I", 0, 0, "Number of active CPUs"},
    {&g_sysctl_node_hw, nullptr, HwByteOrder, CtlTypeInt | CtlFlagRd | CtlFlagMpsafe,
     &g_hw_byteorder, 0, "byteorder", &SysctlHandleInt, "I", 0, 0, "System byte order"},
    {&g_sysctl_node_hw, nullptr, HwPhysMem, CtlTypeUlong | CtlFlagRd | CtlFlagMpsafe, &g_hw_physmem,
     0, "physmem", &SysctlHandleLong, "LU", 0, 0, "Physical memory"},
    {&g_sysctl_node_hw, nullptr, HwUserMem, CtlTypeUlong | CtlFlagRd | CtlFlagMpsafe, &g_hw_usermem,
     0, "usermem", &SysctlHandleLong, "LU", 0, 0, "User memory"},
    {&g_sysctl_node_hw, nullptr, HwPageSize, CtlTypeInt | CtlFlagRd | CtlFlagMpsafe, &g_hw_pagesize,
     0, "pagesize", &SysctlHandleInt, "I", 0, 0, "System memory page size"},
    {&g_sysctl_node_hw, nullptr, HwFloatingPt, CtlTypeInt | CtlFlagRd | CtlFlagMpsafe,
     &g_hw_floatingpt, 0, "floatingpoint", &SysctlHandleInt, "I", 0, 0, "Floating point"},
    {&g_sysctl_node_hw, nullptr, HwMachineArch, CtlTypeString | CtlFlagRd | CtlFlagMpsafe,
     g_hw_machine_arch, sizeof(g_hw_machine_arch), "machine_arch", &SysctlHandleString, "A", 0, 0,
     "Cpu architecture"},
    {&g_sysctl_node_hw, nullptr, HwRealMem, CtlTypeUlong | CtlFlagRd | CtlFlagMpsafe, &g_hw_realmem,
     0, "realmem", &SysctlHandleLong, "LU", 0, 0, "Real memory"},

    // machdep.*
    {&g_sysctl_node_machdep, nullptr, OidAuto, CtlTypeU64 | CtlFlagRd | CtlFlagMpsafe, nullptr, 0,
     "tsc_freq", &SysctlMachdepTscFreq, "QU", 0, 0, "Time Stamp Counter frequency"},
    {&g_sysctl_node_machdep, nullptr, OidAuto, CtlTypeOpaque | CtlFlagRd | CtlFlagMpsafe, nullptr,
     0, "openpsid", &SysctlMachdepOpenPsId, "S", 0, 0, "Open PSID"},
    {&g_sysctl_node_machdep, nullptr, OidAuto, CtlTypeNode | CtlFlagRw | CtlFlagMpsafe,
     &g_sysctl_node_machdep_bootparams, 0, "bootparams", nullptr, "N", 0, 0, "Boot parameters"},
    {&g_sysctl_node_machdep_bootparams, nullptr, OidAuto, CtlTypeInt | CtlFlagRd | CtlFlagMpsafe,
     nullptr, 0, "base_ps4_mode", &SysctlMachdepBasePs4Mode, "I", 0, 0, "Base PS4 mode"},

    // dev.cpu.0.freq
    {&g_sysctl_node_dev, nullptr, OidAuto, CtlTypeNode | CtlFlagRw | CtlFlagMpsafe,
     &g_sysctl_node_dev_cpu, 0, "cpu", nullptr, "N", 0, 0, "CPU devices"},
    {&g_sysctl_node_dev_cpu, nullptr, OidAuto, CtlTypeNode | CtlFlagRw | CtlFlagMpsafe,
     &g_sysctl_node_dev_cpu_0, 0, "0", nullptr, "N", 0, 0, "CPU 0"},
    {&g_sysctl_node_dev_cpu_0, nullptr, OidAuto, CtlTypeInt | CtlFlagRd | CtlFlagMpsafe, nullptr, 0,
     "freq", &SysctlDevCpu0Freq, "I", 0, 0, "Current CPU frequency"},
};

} // namespace

void SysctlRegisterAll() {
    std::call_once(g_sysctl_init_flag, [] {
        std::scoped_lock lock{g_sysctl_lock};
        for (auto& oid : g_default_oids) {
            SysctlRegisterOidLocked(&oid);
        }
    });
}

void SysctlRegisterOid(SysctlOid* oidp) {
    SysctlRegisterAll();
    std::scoped_lock lock{g_sysctl_lock};
    SysctlRegisterOidLocked(oidp);
}

void SysctlUnregisterOid(SysctlOid* oidp) {
    if (oidp->oid_number == OidAuto) {
        return;
    }
    std::scoped_lock lock{g_sysctl_lock};
    SysctlOidList* parent = oidp->oid_parent;
    SysctlOid** link = &parent->slh_first;
    while (*link != nullptr) {
        if (*link == oidp) {
            *link = oidp->oid_link;
            oidp->oid_link = nullptr;
            return;
        }
        link = &(*link)->oid_link;
    }
    LOG_WARNING(Core, "sysctl_unregister_oid: failed to unregister sysctl '{}'", oidp->oid_name);
}

// Matches kernel.c sysctl_old_kernel (0xffffffff8225eda0)
KernelError SysctlOldKernel(SysctlReq* req, const void* p, size_t l) {
    size_t i = 0;
    if (req->oldptr != nullptr && req->oldidx < req->oldlen) {
        i = std::min(l, req->oldlen - req->oldidx);
        if (i != 0) {
            std::memcpy(static_cast<u8*>(req->oldptr) + req->oldidx, p, i);
        }
    }
    req->oldidx += l;
    if (req->oldptr != nullptr && i != l) {
        return KernelError::NoMem;
    }
    return KernelError::Ok;
}

// Matches kernel.c sysctl_new_kernel (0xffffffff8225ee10)
KernelError SysctlNewKernel(SysctlReq* req, void* p, size_t l) {
    if (req->newptr == nullptr) {
        return KernelError::Ok;
    }
    if (l > req->newlen - req->newidx) {
        return KernelError::Inval;
    }
    std::memcpy(p, static_cast<const u8*>(req->newptr) + req->newidx, l);
    req->newidx += l;
    return KernelError::Ok;
}

// Matches kernel.c sysctl_old_user (0xffffffff8225f240)
KernelError SysctlOldUser(SysctlReq* req, const void* p, size_t l) {
    const size_t oldidx = req->oldidx;
    req->oldidx = oldidx + l;
    if (req->oldptr == nullptr) {
        return KernelError::Ok;
    }

    size_t len = 0;
    if (oldidx < req->validlen) {
        len = std::min(l, req->validlen - oldidx);
        if (len != 0) {
            std::memcpy(static_cast<u8*>(req->oldptr) + oldidx, p, len);
        }
    }
    return len < l ? KernelError::NoMem : KernelError::Ok;
}

// Matches kernel.c sysctl_new_user (0xffffffff8225f7e0)
KernelError SysctlNewUser(SysctlReq* req, void* p, size_t l) {
    if (req->newptr == nullptr) {
        return KernelError::Ok;
    }
    if (l > req->newlen - req->newidx) {
        return KernelError::Inval;
    }
    std::memcpy(p, static_cast<const u8*>(req->newptr) + req->newidx, l);
    req->newidx += l;
    return KernelError::Ok;
}

// Matches kernel.c sysctl_handle_int (0xffffffff8225e790)
KernelError SysctlHandleInt(SysctlOid*, void* arg1, intptr_t arg2, SysctlReq* req) {
    s32 tmpout = arg1 != nullptr ? *static_cast<const s32*>(arg1) : static_cast<s32>(arg2);
    KernelError error = req->oldfunc(req, &tmpout, sizeof(tmpout));
    if (error != KernelError::Ok || req->newptr == nullptr) {
        return error;
    }
    if (arg1 == nullptr) {
        return KernelError::Perm;
    }
    return req->newfunc(req, arg1, sizeof(s32));
}

// Matches kernel.c FUN_ffffffff8225e8f0 (sysctl_handle_long)
KernelError SysctlHandleLong(SysctlOid*, void* arg1, intptr_t, SysctlReq* req) {
    if (arg1 == nullptr) {
        return KernelError::Inval;
    }
    s64 tmpout = *static_cast<const s64*>(arg1);
    KernelError error = req->oldfunc(req, &tmpout, sizeof(tmpout));
    if (error != KernelError::Ok || req->newptr == nullptr) {
        return error;
    }
    return req->newfunc(req, arg1, sizeof(s64));
}

// Matches kernel.c sysctl_handle_64 (0xffffffff8225e9c0)
KernelError SysctlHandle64(SysctlOid*, void* arg1, intptr_t, SysctlReq* req) {
    if (arg1 == nullptr) {
        return KernelError::Inval;
    }
    u64 tmpout = *static_cast<const u64*>(arg1);
    KernelError error = req->oldfunc(req, &tmpout, sizeof(tmpout));
    if (error != KernelError::Ok || req->newptr == nullptr) {
        return error;
    }
    return req->newfunc(req, arg1, sizeof(u64));
}

// Matches kernel.c sysctl_handle_string (0xffffffff8225ea40)
KernelError SysctlHandleString(SysctlOid*, void* arg1, intptr_t arg2, SysctlReq* req) {
    auto* str = static_cast<char*>(arg1);
    const size_t outlen = std::strlen(str) + 1;
    KernelError error = req->oldfunc(req, str, outlen);
    if (error != KernelError::Ok || req->newptr == nullptr) {
        return error;
    }
    const size_t new_remaining = req->newlen - req->newidx;
    if (new_remaining >= static_cast<size_t>(arg2)) {
        return KernelError::Inval;
    }
    error = req->newfunc(req, str, new_remaining);
    if (error == KernelError::Ok) {
        str[new_remaining] = '\0';
    }
    return error;
}

KernelError SysctlHandleOpaque(SysctlOid*, void* arg1, intptr_t arg2, SysctlReq* req) {
    const size_t size = static_cast<size_t>(arg2);
    KernelError error = req->oldfunc(req, arg1, size);
    if (error != KernelError::Ok || req->newptr == nullptr) {
        return error;
    }
    return req->newfunc(req, arg1, size);
}

// Matches kernel.c kernel_sysctl (0xffffffff8225ec70)
KernelError KernelSysctl(Proc& proc, const s32* name, u32 namelen, void* oldp, size_t* oldlenp,
                         const void* newp, size_t newlen, size_t* retval, s32 flags) {
    SysctlRegisterAll();

    SysctlReq req{};
    req.flags = flags;
    req.proc = &proc;
    if (oldlenp != nullptr) {
        req.oldlen = *oldlenp;
    }
    if (oldp != nullptr) {
        req.oldptr = oldp;
    }
    if (newp != nullptr) {
        req.newlen = newlen;
        req.newptr = newp;
    }
    req.oldfunc = &SysctlOldKernel;
    req.newfunc = &SysctlNewKernel;
    req.lock = 1;
    req.validlen = req.oldlen;

    KernelError error{};
    {
        std::unique_lock lock{g_sysctl_lock};
        error = SysctlRootLocked(lock, name, namelen, &req);
    }

    if ((error == KernelError::NoMem || error == KernelError::Ok) && retval != nullptr) {
        if (req.oldptr != nullptr && req.validlen < req.oldidx) {
            *retval = req.validlen;
        } else {
            *retval = req.oldidx;
        }
    }
    return error;
}

// Matches kernel.c kernel_sysctlbyname (0xffffffff8225f120)
KernelError KernelSysctlByName(Proc& proc, const char* name, void* oldp, size_t* oldlenp,
                               const void* newp, size_t newlen, size_t* retval, s32 flags) {
    if (name == nullptr) {
        return KernelError::Fault;
    }
    std::array<s32, CtlMaxName> oid{};
    oid[0] = CtlSysctl;
    oid[1] = SysctlName2Oid;
    size_t oidlen = oid.size() * sizeof(s32);
    size_t out_oidlen = 0;

    KernelError error = KernelSysctl(proc, oid.data(), 2, oid.data(), &oidlen, name,
                                     std::strlen(name), &out_oidlen, flags);
    if (error != KernelError::Ok) {
        return error;
    }
    return KernelSysctl(proc, oid.data(), static_cast<u32>(out_oidlen / sizeof(s32)), oldp, oldlenp,
                        newp, newlen, retval, flags);
}

// Matches kernel.c userland_sysctl (0xffffffff8225f580)
KernelError UserlandSysctl(Proc& proc, const s32* name, u32 namelen, void* oldp, size_t* oldlenp,
                           bool inkernel, const void* newp, size_t newlen, size_t* retval,
                           s32 flags) {
    SysctlRegisterAll();

    SysctlReq req{};
    req.flags = flags;
    req.proc = &proc;
    if (oldlenp != nullptr) {
        req.oldlen = *oldlenp;
    }
    req.validlen = req.oldlen;
    if (oldp != nullptr) {
        req.oldptr = oldp;
    }
    if (newp != nullptr) {
        req.newlen = newlen;
        req.newptr = newp;
    }
    req.oldfunc = inkernel ? &SysctlOldKernel : &SysctlOldUser;
    req.newfunc = inkernel ? &SysctlNewKernel : &SysctlNewUser;
    req.lock = 1;

    KernelError error{};
    do {
        req.oldidx = 0;
        req.newidx = 0;
        std::unique_lock lock{g_sysctl_lock};
        error = SysctlRootLocked(lock, name, namelen, &req);
    } while (error == KernelError::Again);

    if ((error == KernelError::NoMem || error == KernelError::Ok) && retval != nullptr) {
        if (req.oldptr != nullptr && req.validlen < req.oldidx) {
            *retval = req.validlen;
        } else {
            *retval = req.oldidx;
        }
    }
    return error;
}

// Matches kernel.c sys___sysctl (0xffffffff8225f3f0)
KernelError SysSysctl(KThread& td, const s32* name, u32 namelen, void* oldp, size_t* oldlenp,
                      const void* newp, size_t newlen) {
    auto& proc = *td.td_proc;
    if (namelen < 2 || namelen > CtlMaxName) {
        return KernelError::Inval;
    }
    if (name == nullptr) {
        return KernelError::Fault;
    }

    std::array<s32, CtlMaxName> local_name{};
    std::memcpy(local_name.data(), name, static_cast<size_t>(namelen) * sizeof(s32));

    size_t j = 0;
    const KernelError error =
        UserlandSysctl(proc, local_name.data(), namelen, oldp, oldlenp, false, newp, newlen, &j, 0);
    if ((error == KernelError::NoMem || error == KernelError::Ok) && oldlenp != nullptr) {
        *oldlenp = j;
    }
    if (error == KernelError::NoEnt &&
        !(local_name[0] == CtlSysctl && local_name[1] == SysctlName2Oid)) {
        std::string mib_str;
        for (u32 i = 0; i < namelen; ++i) {
            if (i != 0) {
                mib_str += '.';
            }
            mib_str += std::to_string(local_name[i]);
        }
        LOG_WARNING(Core, "sys___sysctl: unhandled MIB [{}] (namelen={})", mib_str, namelen);
    }
    return error;
}

} // namespace Core
