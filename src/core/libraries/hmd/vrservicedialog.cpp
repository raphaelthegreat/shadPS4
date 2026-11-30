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
    module.AddExports("libSceVrServiceDialog", 1, "libSceVrServiceDialog",
                      Hle::Export::Func<&sceVrServiceDialogClose, "hBH2ABP7IeY">,
                      Hle::Export::Func<&sceVrServiceDialogGetResult, "cYnBkgm8I0c">,
                      Hle::Export::Func<&sceVrServiceDialogGetStatus, "kUavKmsczkY">,
                      Hle::Export::Func<&sceVrServiceDialogInitialize, "hYFXG8FWThI">,
                      Hle::Export::Func<&sceVrServiceDialogOpen, "60-cjn5Dn0Q">,
                      Hle::Export::Func<&sceVrServiceDialogTerminate, "M4xKWUytNMo">,
                      Hle::Export::Func<&sceVrServiceDialogUpdateStatus, "RmRtBJpoHlA">);
};

} // namespace Libraries::VrServiceDialog