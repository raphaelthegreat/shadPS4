// SPDX-FileCopyrightText: Copyright 2024 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include "common/logging/log.h"
#include "core/libraries/error_codes.h"
#include "core/libraries/libs.h"
#include "core/libraries/system/commondialog.h"

namespace Libraries::CommonDialog {

bool g_isInitialized = false;
bool g_isUsed = false;

int PS4_SYSV_ABI _ZN3sce16CommonDialogUtil12getSelfAppIdEv() {
    LOG_ERROR(Lib_CommonDlg, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI _ZN3sce16CommonDialogUtil6Client11closeModuleEv() {
    LOG_ERROR(Lib_CommonDlg, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI _ZN3sce16CommonDialogUtil6Client11updateStateEv() {
    LOG_ERROR(Lib_CommonDlg, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI _ZN3sce16CommonDialogUtil6Client15launchCmnDialogEv() {
    LOG_ERROR(Lib_CommonDlg, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI _ZN3sce16CommonDialogUtil6ClientD0Ev() {
    LOG_ERROR(Lib_CommonDlg, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI _ZN3sce16CommonDialogUtil6ClientD1Ev() {
    LOG_ERROR(Lib_CommonDlg, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI _ZN3sce16CommonDialogUtil6ClientD2Ev() {
    LOG_ERROR(Lib_CommonDlg, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI _ZNK3sce16CommonDialogUtil6Client10isCloseReqEv() {
    LOG_ERROR(Lib_CommonDlg, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI _ZNK3sce16CommonDialogUtil6Client13getFinishDataEPvm() {
    LOG_ERROR(Lib_CommonDlg, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI _ZNK3sce16CommonDialogUtil6Client14getClientStateEv() {
    LOG_ERROR(Lib_CommonDlg, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI _ZNK3sce16CommonDialogUtil6Client19isInitializedStatusEv() {
    LOG_ERROR(Lib_CommonDlg, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI _ZNK3sce16CommonDialogUtil6Client8getAppIdEv() {
    LOG_ERROR(Lib_CommonDlg, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI _ZNK3sce16CommonDialogUtil6Client8isFinishEv() {
    LOG_ERROR(Lib_CommonDlg, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI _ZNK3sce16CommonDialogUtil6Client9getResultEv() {
    LOG_ERROR(Lib_CommonDlg, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI _ZTVN3sce16CommonDialogUtil6ClientE() {
    LOG_ERROR(Lib_CommonDlg, "(STUBBED) called");
    return ORBIS_OK;
}

Error PS4_SYSV_ABI sceCommonDialogInitialize() {
    if (g_isInitialized) {
        LOG_INFO(Lib_CommonDlg, "already initialized");
        return Error::ALREADY_SYSTEM_INITIALIZED;
    }
    LOG_DEBUG(Lib_CommonDlg, "initialized");
    g_isInitialized = true;
    return Error::OK;
}

bool PS4_SYSV_ABI sceCommonDialogIsUsed() {
    LOG_TRACE(Lib_CommonDlg, "called");
    return g_isUsed;
}

int PS4_SYSV_ABI Func_0FF577E4E8457883() {
    LOG_ERROR(Lib_CommonDlg, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI Func_41716C2CE379416C() {
    LOG_ERROR(Lib_CommonDlg, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI Func_483A427D8F6E0748() {
    LOG_ERROR(Lib_CommonDlg, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI Func_6944B83E02727BDF() {
    LOG_ERROR(Lib_CommonDlg, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI Func_69F2DD23A8B4950C() {
    LOG_ERROR(Lib_CommonDlg, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI Func_9954673DEAC170AD() {
    LOG_ERROR(Lib_CommonDlg, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI Func_A7D4D3AB86CB7455() {
    LOG_ERROR(Lib_CommonDlg, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI Func_ADE4C51256B8350C() {
    LOG_ERROR(Lib_CommonDlg, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI Func_B71349CF15FACAB0() {
    LOG_ERROR(Lib_CommonDlg, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI Func_CB18E00EFA946C64() {
    LOG_ERROR(Lib_CommonDlg, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI Func_F2AEE270605622B0() {
    LOG_ERROR(Lib_CommonDlg, "(STUBBED) called");
    return ORBIS_OK;
}

void RegisterLib(HleModuleDefinition& module) {
    auto& libSceCommonDialog = module.AddLibrary("libSceCommonDialog", 1, "libSceCommonDialog");
    LIB_FUNCTION(libSceCommonDialog, "2RdicdHhtGA", _ZN3sce16CommonDialogUtil12getSelfAppIdEv);
    LIB_FUNCTION(libSceCommonDialog, "I+tdxsCap08", _ZN3sce16CommonDialogUtil6Client11closeModuleEv);
    LIB_FUNCTION(libSceCommonDialog, "v4+gzuTkv6k", _ZN3sce16CommonDialogUtil6Client11updateStateEv);
    LIB_FUNCTION(libSceCommonDialog, "CwCzG0nnLg8", _ZN3sce16CommonDialogUtil6Client15launchCmnDialogEv);
    LIB_FUNCTION(libSceCommonDialog, "Ib1SMmbr07k", _ZN3sce16CommonDialogUtil6ClientD0Ev);
    LIB_FUNCTION(libSceCommonDialog, "6TIMpGvsrC4", _ZN3sce16CommonDialogUtil6ClientD1Ev);
    LIB_FUNCTION(libSceCommonDialog, "+UyKxWAnqIU", _ZN3sce16CommonDialogUtil6ClientD2Ev);
    LIB_FUNCTION(libSceCommonDialog, "bUCx72-9f0g", _ZNK3sce16CommonDialogUtil6Client10isCloseReqEv);
    LIB_FUNCTION(libSceCommonDialog, "xZtXq554Lbg", _ZNK3sce16CommonDialogUtil6Client13getFinishDataEPvm);
    LIB_FUNCTION(libSceCommonDialog, "C-EZ3PkhibQ", _ZNK3sce16CommonDialogUtil6Client14getClientStateEv);
    LIB_FUNCTION(libSceCommonDialog, "70niEKUAnZ0", _ZNK3sce16CommonDialogUtil6Client19isInitializedStatusEv);
    LIB_FUNCTION(libSceCommonDialog, "mdJgdwoM0Mo", _ZNK3sce16CommonDialogUtil6Client8getAppIdEv);
    LIB_FUNCTION(libSceCommonDialog, "87GekE1nowg", _ZNK3sce16CommonDialogUtil6Client8isFinishEv);
    LIB_FUNCTION(libSceCommonDialog, "6ljeTSi+fjs", _ZNK3sce16CommonDialogUtil6Client9getResultEv);
    LIB_FUNCTION(libSceCommonDialog, "W2MzrWix2mM", _ZTVN3sce16CommonDialogUtil6ClientE);
    LIB_FUNCTION(libSceCommonDialog, "uoUpLGNkygk", sceCommonDialogInitialize);
    LIB_FUNCTION(libSceCommonDialog, "BQ3tey0JmQM", sceCommonDialogIsUsed);
    LIB_FUNCTION(libSceCommonDialog, "D-V35OhFeIM", Func_0FF577E4E8457883);
    LIB_FUNCTION(libSceCommonDialog, "QXFsLON5QWw", Func_41716C2CE379416C);
    LIB_FUNCTION(libSceCommonDialog, "SDpCfY9uB0g", Func_483A427D8F6E0748);
    LIB_FUNCTION(libSceCommonDialog, "aUS4PgJye98", Func_6944B83E02727BDF);
    LIB_FUNCTION(libSceCommonDialog, "afLdI6i0lQw", Func_69F2DD23A8B4950C);
    LIB_FUNCTION(libSceCommonDialog, "mVRnPerBcK0", Func_9954673DEAC170AD);
    LIB_FUNCTION(libSceCommonDialog, "p9TTq4bLdFU", Func_A7D4D3AB86CB7455);
    LIB_FUNCTION(libSceCommonDialog, "reTFEla4NQw", Func_ADE4C51256B8350C);
    LIB_FUNCTION(libSceCommonDialog, "txNJzxX6yrA", Func_B71349CF15FACAB0);
    LIB_FUNCTION(libSceCommonDialog, "yxjgDvqUbGQ", Func_CB18E00EFA946C64);
    LIB_FUNCTION(libSceCommonDialog, "8q7icGBWIrA", Func_F2AEE270605622B0);
};

} // namespace Libraries::CommonDialog
