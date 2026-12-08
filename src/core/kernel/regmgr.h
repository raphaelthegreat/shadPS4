// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include "common/types.h"
#include "core/kernel/errno.h"
#include "core/kernel/syscalls.h"

namespace Core {

struct KThread;

enum class RegmgrEntKey : u32 {
    SystemLibcIntmemPeakSize = 0x2C30100,
    SystemLibcIntmemShortageCount = 0x2C30200,
    VideooutEnableSupersamplingMode = 0x0A170000,
    NpEnv = 0x19800000,
    NpDebug = 0x19810000,
    BrowserDebugNotification = 0x3CC80700,
    MorpheusDebugVrcapture = 0x58800C00,
    DevenvToolGpi00 = 0x78020400,
    DevenvToolTrcNotify = 0x78026400,
    DevenvToolSysPrxPreload = 0x78028A00,
    DevenvToolUseDefaultLib = 0x78028300,
    DevenvToolGameIntmemDbg = 0x7802BF00,
    DevenvToolSceModuleDbg = 0x7802C000,
    DevenvToolPreloadChkOff = 0x78020500,
    DevenvToolDisableSceModuleVerChk = 0x78020B00,
    DevenvToolGameHeapTrace = 0x7802B700,
    DevenvToolExposeUnder2k = 0x7802B900,
    DevenvToolCommondialogWatchDog = 0x7802CD01,
};

enum class RegmgrOp : u32 {
    GetVersion = 0,
    SetInt = 1,
    GetInt = 2,
    SetStr = 3,
    GetStr = 4,
    SetBin = 5,
    GetBin = 6,
    GetIntInitVal = 7,
    GetStrInitVal = 8,
    GetBinInitVal = 9,
    SetInitLevel = 10,
    ResetVal = 11,
    UnkSetInt = 12,
    PrivateStorageCount = 13,
    PrivateStorageMeasure = 14,
    PrivateStorageRead = 15,
    Unk16 = 16,
    PrivateStorageStart = 17,
    SrvGetRegion = 18,
    SrvGetRegionStr = 19,
    SrvCnvRegionStr = 20,
    SrvCnvRegionInt = 21,
    SrvGetMachineType = 22,
    SrvGetQAFforReg = 23,
    NonSysSetInt = 24,
    NonSysGetInt = 25,
    NonSysSetStr = 26,
    NonSysGetStr = 27,
    NonSysSetBin = 28,
    NonSysGetBin = 29,
    UnkSetInt2 = 30,
    Unk31 = 31,
    Unk32 = 32,
    SrvGetRealMachineType = 36,
    Unk37 = 37,
    Unk38 = 38,
    Unk40 = 40,
    DrvGetUpdateCnt = 41,
    DrvGetEntCnt = 42,
    DrvDataOpen = 43,
    Unk44 = 44,
    DrvDataClose = 45,
    Unk46 = 46,
    Unk47 = 47,
    IsChange = 48,
    Unk49 = 49,
    BackupNeedMem = 51,
    BackupPullData = 52,
    BackupPushData = 53,
    Unk54 = 54,
    CntlStart = 55,
    CntlDeleteReg = 56,
    RecoverRegNvs = 57,
    Unk58 = 58,
};

KernelError SysRegMgrCall(KThread& td, RegmgrOp op, u32 key, s32* uresult, void* pvalue, u64 vlen);
SyscallResult SysWorkaround8849(KThread& td, RegmgrEntKey key);

} // namespace Core
