// SPDX-FileCopyrightText: Copyright 2024-2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include "common/logging/log.h"
#include "core/libraries/error_codes.h"
#include "core/libraries/libs.h"
#include "core/libraries/web_browser_dialog/webbrowserdialog.h"
#include "magic_enum/magic_enum.hpp"

namespace Libraries::WebBrowserDialog {

static auto g_status = Libraries::CommonDialog::Status::NONE;

Libraries::CommonDialog::Error PS4_SYSV_ABI sceWebBrowserDialogClose() {
    LOG_ERROR(Lib_WebBrowserDialog, "(STUBBED) called");
    if (g_status != Libraries::CommonDialog::Status::RUNNING) {
        return Libraries::CommonDialog::Error::NOT_RUNNING;
    }
    LOG_INFO(Lib_NpProfileDialog, "TODO: close npprofile ui dialog"); // TODO close Ui dialog
    return Libraries::CommonDialog::Error::OK;
}

s32 PS4_SYSV_ABI sceWebBrowserDialogGetEvent() {
    LOG_ERROR(Lib_WebBrowserDialog, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceWebBrowserDialogGetResult() {
    LOG_ERROR(Lib_WebBrowserDialog, "(STUBBED) called");
    return ORBIS_OK;
}

Libraries::CommonDialog::Status PS4_SYSV_ABI sceWebBrowserDialogGetStatus() {
    LOG_TRACE(Lib_WebBrowserDialog, "called status={}", magic_enum::enum_name(g_status));
    return g_status;
}

Libraries::CommonDialog::Error PS4_SYSV_ABI sceWebBrowserDialogInitialize() {
    if (!CommonDialog::g_isInitialized) {
        return Libraries::CommonDialog::Error::NOT_SYSTEM_INITIALIZED;
    }
    if (g_status != Libraries::CommonDialog::Status::NONE) {
        LOG_ERROR(Lib_WebBrowserDialog, "already initialized");
        return Libraries::CommonDialog::Error::ALREADY_INITIALIZED;
    }
    if (CommonDialog::g_isUsed) {
        return Libraries::CommonDialog::Error::BUSY;
    }
    g_status = Libraries::CommonDialog::Status::INITIALIZED;
    CommonDialog::g_isUsed = true;
    return Libraries::CommonDialog::Error::OK;
}

s32 PS4_SYSV_ABI sceWebBrowserDialogNavigate() {
    LOG_ERROR(Lib_WebBrowserDialog, "(STUBBED) called");
    return ORBIS_OK;
}

Libraries::CommonDialog::Error PS4_SYSV_ABI sceWebBrowserDialogOpen() {
    if (g_status != Libraries::CommonDialog::Status::INITIALIZED &&
        g_status != Libraries::CommonDialog::Status::FINISHED) {
        LOG_INFO(Lib_WebBrowserDialog, "called without initialize");
        return Libraries::CommonDialog::Error::INVALID_STATE;
    }
    LOG_ERROR(Lib_WebBrowserDialog, "(STUBBED) called"); // TODO open ui dialog
    g_status = Libraries::CommonDialog::Status::RUNNING;
    return Libraries::CommonDialog::Error::OK;
}

s32 PS4_SYSV_ABI sceWebBrowserDialogOpenForPredeterminedContent() {
    LOG_ERROR(Lib_WebBrowserDialog, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceWebBrowserDialogResetCookie() {
    LOG_ERROR(Lib_WebBrowserDialog, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceWebBrowserDialogSetCookie() {
    LOG_ERROR(Lib_WebBrowserDialog, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceWebBrowserDialogSetZoom() {
    LOG_ERROR(Lib_WebBrowserDialog, "(STUBBED) called");
    return ORBIS_OK;
}

Libraries::CommonDialog::Error PS4_SYSV_ABI sceWebBrowserDialogTerminate() {
    if (g_status == Libraries::CommonDialog::Status::RUNNING) {
        sceWebBrowserDialogClose();
    }
    if (g_status == Libraries::CommonDialog::Status::NONE) {
        return Libraries::CommonDialog::Error::NOT_INITIALIZED;
    }
    g_status = Libraries::CommonDialog::Status::NONE;
    CommonDialog::g_isUsed = false;
    return Libraries::CommonDialog::Error::OK;
}

Libraries::CommonDialog::Status PS4_SYSV_ABI sceWebBrowserDialogUpdateStatus() {
    LOG_TRACE(Lib_WebBrowserDialog, "called status={}", magic_enum::enum_name(g_status));
    if (g_status == Libraries::CommonDialog::Status::RUNNING) {
        g_status = Libraries::CommonDialog::Status::FINISHED; // TODO removed it when implementing
                                                              // real dialog
    }
    return g_status;
}

s32 PS4_SYSV_ABI Func_F2BE042771625F8C() {
    LOG_ERROR(Lib_WebBrowserDialog, "(STUBBED) called");
    return ORBIS_OK;
}

void RegisterLib(HleModuleDefinition& module) {
    auto& libSceWebBrowserDialog = module.AddLibrary("libSceWebBrowserDialog", 1, "libSceWebBrowserDialog");
    auto& libSceWebBrowserDialogLimited = module.AddLibrary("libSceWebBrowserDialogLimited", 1, "libSceWebBrowserDialog");
    LIB_FUNCTION(libSceWebBrowserDialog, "PSK+Eik919Q", sceWebBrowserDialogClose);
    LIB_FUNCTION(libSceWebBrowserDialog, "Wit4LjeoeX4", sceWebBrowserDialogGetEvent);
    LIB_FUNCTION(libSceWebBrowserDialog, "vCaW0fgVQmc", sceWebBrowserDialogGetResult);
    LIB_FUNCTION(libSceWebBrowserDialog, "CFTG6a8TjOU", sceWebBrowserDialogGetStatus);
    LIB_FUNCTION(libSceWebBrowserDialog, "jqb7HntFQFc", sceWebBrowserDialogInitialize);
    LIB_FUNCTION(libSceWebBrowserDialog, "uYELOMVnmNQ", sceWebBrowserDialogNavigate);
    LIB_FUNCTION(libSceWebBrowserDialog, "FraP7debcdg", sceWebBrowserDialogOpen);
    LIB_FUNCTION(libSceWebBrowserDialog, "O7dIZQrwVFY", sceWebBrowserDialogOpenForPredeterminedContent);
    LIB_FUNCTION(libSceWebBrowserDialog, "Cya+jvTtPqg", sceWebBrowserDialogResetCookie);
    LIB_FUNCTION(libSceWebBrowserDialog, "TZnDVkP91Rg", sceWebBrowserDialogSetCookie);
    LIB_FUNCTION(libSceWebBrowserDialog, "RLhKBOoNyXY", sceWebBrowserDialogSetZoom);
    LIB_FUNCTION(libSceWebBrowserDialog, "ocHtyBwHfys", sceWebBrowserDialogTerminate);
    LIB_FUNCTION(libSceWebBrowserDialog, "h1dR-t5ISgg", sceWebBrowserDialogUpdateStatus);
    LIB_FUNCTION(libSceWebBrowserDialogLimited, "8r4EJ3FiX4w", Func_F2BE042771625F8C);
};

} // namespace Libraries::WebBrowserDialog