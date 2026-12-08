// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include <algorithm>
#include <cstring>
#include "common/logging/log.h"
#include "core/kernel/regmgr.h"
#include "core/kernel/thr.h"

namespace Core {

namespace {

struct RegMgrIoctlData {
    u64 enc1;
    u32 enc2;
    s32 int_val;
    u64 size;
    u8 data[0x800];
};
static_assert(sizeof(RegMgrIoctlData) == 0x818);

constexpr u32 RegMgrOk = 0;
constexpr u32 RegMgrErrInvalidParam = 0x800d0202u;
constexpr u32 RegMgrErrInvalidSize = 0x800d0208u;
constexpr u32 RegMgrErrNotSupported = 0x800d0219u;

bool IsNonSysAllowedOp(RegmgrOp op) {
    switch (op) {
    case RegmgrOp::NonSysSetInt:
    case RegmgrOp::NonSysGetInt:
    case RegmgrOp::NonSysSetStr:
    case RegmgrOp::NonSysGetStr:
    case RegmgrOp::NonSysSetBin:
    case RegmgrOp::NonSysGetBin:
    case RegmgrOp::UnkSetInt2:
    case RegmgrOp::Unk46:
    case RegmgrOp::Unk47:
        return true;
    default:
        return false;
    }
}

bool AllowsNullValue(RegmgrOp op) {
    switch (op) {
    case RegmgrOp::GetVersion:
    case RegmgrOp::PrivateStorageCount:
    case RegmgrOp::PrivateStorageMeasure:
    case RegmgrOp::Unk16:
    case RegmgrOp::PrivateStorageStart:
    case RegmgrOp::SrvGetRegion:
    case RegmgrOp::SrvGetMachineType:
    case RegmgrOp::SrvGetQAFforReg:
    case RegmgrOp::Unk32:
    case RegmgrOp::SrvGetRealMachineType:
    case RegmgrOp::Unk37:
    case RegmgrOp::Unk38:
    case RegmgrOp::DrvGetUpdateCnt:
    case RegmgrOp::DrvGetEntCnt:
    case RegmgrOp::DrvDataOpen:
    case RegmgrOp::DrvDataClose:
    case RegmgrOp::Unk46:
    case RegmgrOp::Unk47:
    case RegmgrOp::Unk49:
    case RegmgrOp::BackupNeedMem:
    case RegmgrOp::CntlStart:
    case RegmgrOp::CntlDeleteReg:
    case RegmgrOp::RecoverRegNvs:
    case RegmgrOp::Unk58:
        return true;
    default:
        return false;
    }
}

bool AllowsLargeValueLen(RegmgrOp op) {
    switch (op) {
    case RegmgrOp::Unk31:
    case RegmgrOp::Unk40:
    case RegmgrOp::Unk44:
    case RegmgrOp::Unk46:
    case RegmgrOp::Unk47:
    case RegmgrOp::Unk54:
        return true;
    default:
        return false;
    }
}

} // namespace

KernelError SysRegMgrCall(KThread&, RegmgrOp op, u32 key, s32* uresult, void* pvalue, u64 vlen) {
    if (!IsNonSysAllowedOp(op)) {
        return KernelError::Perm;
    }
    if (!uresult) {
        return KernelError::Fault;
    }

    if (!pvalue && !AllowsNullValue(op)) {
        *uresult = RegMgrErrInvalidParam;
        return KernelError::Ok;
    }

    if (vlen > 0x800u) {
        if (op >= RegmgrOp::NonSysSetStr && op <= RegmgrOp::NonSysGetBin) {
            if (vlen > 0x818u) {
                *uresult = RegMgrErrInvalidSize;
                return KernelError::Ok;
            }
        } else if (!AllowsLargeValueLen(op)) {
            *uresult = RegMgrErrInvalidSize;
            return KernelError::Ok;
        }
    }

    s32 reg_result = RegMgrOk;
    switch (op) {
    case RegmgrOp::NonSysSetInt:
    case RegmgrOp::NonSysGetInt: {
        RegMgrIoctlData data{};
        std::memcpy(&data, pvalue, 0x10);
        LOG_WARNING(Core, "(STUBBED) op={:#x} key={:#x} enc1={:#x} enc2={:#x}", u32(op),
                    key, data.enc1, data.enc2);
        if (op == RegmgrOp::NonSysGetInt) {
            data.int_val = 0;
            std::memcpy(pvalue, &data, 0x10);
        }
        break;
    }
    case RegmgrOp::NonSysSetStr:
    case RegmgrOp::NonSysGetStr:
    case RegmgrOp::NonSysSetBin:
    case RegmgrOp::NonSysGetBin: {
        RegMgrIoctlData data{};
        const size_t copy_len = std::min<size_t>(vlen, sizeof(data));
        std::memcpy(&data, pvalue, copy_len);
        LOG_WARNING(Core,
                    "(STUBBED) op={:#x} key={:#x} enc1={:#x} enc2={:#x} size={:#x}",
                    u32(op), key, data.enc1, data.enc2, data.size);
        if (op == RegmgrOp::NonSysGetStr || op == RegmgrOp::NonSysGetBin) {
            std::memset(data.data, 0, sizeof(data.data));
            std::memcpy(pvalue, &data, copy_len);
        }
        break;
    }
    case RegmgrOp::UnkSetInt2:
    case RegmgrOp::Unk46:
        reg_result = RegMgrOk;
        break;
    default:
        reg_result = RegMgrErrNotSupported;
        break;
    }

    *uresult = reg_result;
    return KernelError::Ok;
}

SyscallResult SysWorkaround8849(KThread&, RegmgrEntKey key) {
    switch (key) {
    case RegmgrEntKey::NpDebug:
    case RegmgrEntKey::BrowserDebugNotification:
    case RegmgrEntKey::DevenvToolTrcNotify:
    case RegmgrEntKey::DevenvToolUseDefaultLib:
    case RegmgrEntKey::DevenvToolSysPrxPreload:
        return SyscallResult::Ok(0);
    default:
        return SyscallResult::Err(KernelError::Inval);
    }
}

} // namespace Core
