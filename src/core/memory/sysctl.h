// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <cstddef>
#include <cstdint>

#include "common/types.h"
#include "core/memory/errno.h"

namespace Core {

struct KThread;
struct Proc;
struct SysctlOid;
struct SysctlReq;

constexpr u32 CtlMaxName = 24;
constexpr s32 OidAuto = -1;

// Top-level MIB identifiers (FreeBSD sys/sysctl.h)
constexpr s32 CtlSysctl = 0;
constexpr s32 CtlKern = 1;
constexpr s32 CtlVm = 2;
constexpr s32 CtlVfs = 3;
constexpr s32 CtlNet = 4;
constexpr s32 CtlDebug = 5;
constexpr s32 CtlHw = 6;
constexpr s32 CtlMachdep = 7;
constexpr s32 CtlUser = 8;
constexpr s32 CtlP1003_1B = 9;

// CTL_SYSCTL identifiers
constexpr s32 SysctlName2Oid = 3;

// CTL_KERN identifiers
constexpr s32 KernProc = 14;
constexpr s32 KernOsRelDate = 24;
constexpr s32 KernUsrStack = 33;
constexpr s32 KernArnd = 37;

// KERN_PROC identifiers
constexpr s32 KernProcAppInfo = 35;
constexpr s32 KernProcSanitizer = 41;

// CTL_HW identifiers
constexpr s32 HwMachine = 1;
constexpr s32 HwModel = 2;
constexpr s32 HwNcpu = 3;
constexpr s32 HwByteOrder = 4;
constexpr s32 HwPhysMem = 5;
constexpr s32 HwUserMem = 6;
constexpr s32 HwPageSize = 7;
constexpr s32 HwFloatingPt = 9;
constexpr s32 HwMachineArch = 10;
constexpr s32 HwRealMem = 11;

// OID type field (low 4 bits of oid_kind)
constexpr u32 CtlTypeMask = 0x0000000f;
constexpr u32 CtlTypeNode = 1;
constexpr u32 CtlTypeInt = 2;
constexpr u32 CtlTypeString = 3;
constexpr u32 CtlTypeS64 = 4;
constexpr u32 CtlTypeOpaque = 5;
constexpr u32 CtlTypeUint = 6;
constexpr u32 CtlTypeLong = 7;
constexpr u32 CtlTypeUlong = 8;
constexpr u32 CtlTypeU64 = 9;

// OID flags (upper bits of oid_kind)
constexpr u32 CtlFlagRd = 0x80000000;
constexpr u32 CtlFlagWr = 0x40000000;
constexpr u32 CtlFlagRw = CtlFlagRd | CtlFlagWr;
constexpr u32 CtlFlagAnyBody = 0x10000000;
constexpr u32 CtlFlagSecure = 0x08000000;
constexpr u32 CtlFlagPrison = 0x04000000;
constexpr u32 CtlFlagDyn = 0x02000000;
constexpr u32 CtlFlagMpsafe = 0x00040000;
constexpr u32 CtlFlagDying = 0x00010000;

using SysctlHandler = KernelError (*)(SysctlOid* oidp, void* arg1, intptr_t arg2, SysctlReq* req);

struct SysctlOidList {
    SysctlOid* slh_first{};
};

struct SysctlOid {
    SysctlOidList* oid_parent{};
    SysctlOid* oid_link{};
    s32 oid_number{OidAuto};
    u32 oid_kind{};
    void* oid_arg1{};
    intptr_t oid_arg2{};
    const char* oid_name{};
    SysctlHandler oid_handler{};
    const char* oid_fmt{};
    s32 oid_refcnt{};
    u32 oid_running{};
    const char* oid_descr{};
};

struct SysctlReq {
    Proc* proc{};
    s32 lock{};
    void* oldptr{};
    size_t oldlen{};
    size_t oldidx{};
    KernelError (*oldfunc)(SysctlReq*, const void*, size_t){};
    const void* newptr{};
    size_t newlen{};
    size_t newidx{};
    KernelError (*newfunc)(SysctlReq*, void*, size_t){};
    size_t validlen{};
    s32 flags{};
};

void SysctlRegisterAll();
void SysctlRegisterOid(SysctlOid* oidp);
void SysctlUnregisterOid(SysctlOid* oidp);

KernelError SysctlOldKernel(SysctlReq* req, const void* p, size_t l);
KernelError SysctlNewKernel(SysctlReq* req, void* p, size_t l);
KernelError SysctlOldUser(SysctlReq* req, const void* p, size_t l);
KernelError SysctlNewUser(SysctlReq* req, void* p, size_t l);

KernelError SysctlHandleInt(SysctlOid* oidp, void* arg1, intptr_t arg2, SysctlReq* req);
KernelError SysctlHandleLong(SysctlOid* oidp, void* arg1, intptr_t arg2, SysctlReq* req);
KernelError SysctlHandle64(SysctlOid* oidp, void* arg1, intptr_t arg2, SysctlReq* req);
KernelError SysctlHandleString(SysctlOid* oidp, void* arg1, intptr_t arg2, SysctlReq* req);
KernelError SysctlHandleOpaque(SysctlOid* oidp, void* arg1, intptr_t arg2, SysctlReq* req);

KernelError KernelSysctl(Proc& proc, const s32* name, u32 namelen, void* oldp, size_t* oldlenp,
                         const void* newp, size_t newlen, size_t* retval, s32 flags);
KernelError KernelSysctlByName(Proc& proc, const char* name, void* oldp, size_t* oldlenp,
                               const void* newp, size_t newlen, size_t* retval, s32 flags);
KernelError UserlandSysctl(Proc& proc, const s32* name, u32 namelen, void* oldp, size_t* oldlenp,
                           bool inkernel, const void* newp, size_t newlen, size_t* retval,
                           s32 flags);

KernelError SysSysctl(KThread& td, const s32* name, u32 namelen, void* oldp, size_t* oldlenp,
                      const void* newp, size_t newlen);

} // namespace Core
