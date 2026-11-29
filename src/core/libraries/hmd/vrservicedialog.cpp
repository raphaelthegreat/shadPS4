// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include "common/logging/log.h"
#include "core/libraries/error_codes.h"
#include "core/libraries/hmd/vrservicedialog.h"
#include "core/libraries/libs.h"

namespace Libraries::VrServiceDialog {

s32 PS4_SYSV_ABI sceVrServiceDialogClose() {
    LOG_ERROR(Lib_VrServiceDialog, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceVrServiceDialogGetResult() {
    LOG_ERROR(Lib_VrServiceDialog, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceVrServiceDialogGetStatus() {
    LOG_ERROR(Lib_VrServiceDialog, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceVrServiceDialogInitialize() {
    LOG_ERROR(Lib_VrServiceDialog, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceVrServiceDialogOpen() {
    LOG_ERROR(Lib_VrServiceDialog, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceVrServiceDialogTerminate() {
    LOG_ERROR(Lib_VrServiceDialog, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceVrServiceDialogUpdateStatus() {
    LOG_ERROR(Lib_VrServiceDialog, "(STUBBED) called");
    return 3; // finished
}

void RegisterLib(HleModuleDefinition& module) {
    auto& libSceVrServiceDialog = module.AddLibrary("libSceVrServiceDialog", 1, "libSceVrServiceDialog");
    LIB_FUNCTION(libSceVrServiceDialog, "hBH2ABP7IeY", sceVrServiceDialogClose);
    LIB_FUNCTION(libSceVrServiceDialog, "cYnBkgm8I0c", sceVrServiceDialogGetResult);
    LIB_FUNCTION(libSceVrServiceDialog, "kUavKmsczkY", sceVrServiceDialogGetStatus);
    LIB_FUNCTION(libSceVrServiceDialog, "hYFXG8FWThI", sceVrServiceDialogInitialize);
    LIB_FUNCTION(libSceVrServiceDialog, "60-cjn5Dn0Q", sceVrServiceDialogOpen);
    LIB_FUNCTION(libSceVrServiceDialog, "M4xKWUytNMo", sceVrServiceDialogTerminate);
    LIB_FUNCTION(libSceVrServiceDialog, "RmRtBJpoHlA", sceVrServiceDialogUpdateStatus);
};

} // namespace Libraries::VrServiceDialog