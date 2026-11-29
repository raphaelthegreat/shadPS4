// SPDX-FileCopyrightText: Copyright 2025 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include "common/assert.h"
#include "common/logging/log.h"
#include "core/libraries/error_codes.h"
#include "core/libraries/hmd/hmd_setup_dialog.h"
#include "core/libraries/libs.h"

namespace Libraries::HmdSetupDialog {

s32 PS4_SYSV_ABI sceHmdSetupDialogInitialize() {
    LOG_ERROR(Lib_HmdSetupDialog, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdSetupDialogClose() {
    LOG_ERROR(Lib_HmdSetupDialog, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdSetupDialogOpen(const OrbisHmdSetupDialogParam* param) {
    LOG_ERROR(Lib_HmdSetupDialog, "(STUBBED) called");
    // On real hardware, a dialog would show up telling the user to connect a PSVR headset.
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdSetupDialogGetResult(OrbisHmdSetupDialogResult* result) {
    LOG_ERROR(Lib_HmdSetupDialog, "(STUBBED) called");
    // Simulates behavior of user pressing circle to cancel the dialog.
    // Result::OK would mean a headset was connected.
    result->result = Libraries::CommonDialog::Result::USER_CANCELED;
    return ORBIS_OK;
}

Libraries::CommonDialog::Status PS4_SYSV_ABI sceHmdSetupDialogUpdateStatus() {
    LOG_ERROR(Lib_HmdSetupDialog, "(STUBBED) called");
    return Libraries::CommonDialog::Status::FINISHED;
}

Libraries::CommonDialog::Status PS4_SYSV_ABI sceHmdSetupDialogGetStatus() {
    LOG_ERROR(Lib_HmdSetupDialog, "(STUBBED) called");
    return Libraries::CommonDialog::Status::FINISHED;
}

s32 PS4_SYSV_ABI sceHmdSetupDialogTerminate() {
    LOG_ERROR(Lib_HmdSetupDialog, "(STUBBED) called");
    return ORBIS_OK;
}

void RegisterLib(HleModuleDefinition& module) {
    auto& libSceHmdSetupDialog = module.AddLibrary("libSceHmdSetupDialog", 1, "libSceHmdSetupDialog");
    LIB_FUNCTION(libSceHmdSetupDialog, "nmHzU4Gh0xs", sceHmdSetupDialogClose);
    LIB_FUNCTION(libSceHmdSetupDialog, "6lVRHMV5LY0", sceHmdSetupDialogGetResult);
    LIB_FUNCTION(libSceHmdSetupDialog, "J9eBpW1udl4", sceHmdSetupDialogGetStatus);
    LIB_FUNCTION(libSceHmdSetupDialog, "NB1Y2kA2jCY", sceHmdSetupDialogInitialize);
    LIB_FUNCTION(libSceHmdSetupDialog, "NNgiV4T+akU", sceHmdSetupDialogOpen);
    LIB_FUNCTION(libSceHmdSetupDialog, "+z4OJmFreZc", sceHmdSetupDialogTerminate);
    LIB_FUNCTION(libSceHmdSetupDialog, "Ud7j3+RDIBg", sceHmdSetupDialogUpdateStatus);
};

} // namespace Libraries::HmdSetupDialog