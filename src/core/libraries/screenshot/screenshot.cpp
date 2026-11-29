// SPDX-FileCopyrightText: Copyright 2024 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include "common/logging/log.h"
#include "core/libraries/error_codes.h"
#include "core/libraries/libs.h"
#include "screenshot.h"

namespace Libraries::ScreenShot {

int PS4_SYSV_ABI _Z5dummyv() {
    LOG_ERROR(Lib_Screenshot, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceScreenShotCapture() {
    LOG_ERROR(Lib_Screenshot, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceScreenShotDisable() {
    LOG_ERROR(Lib_Screenshot, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceScreenShotDisableNotification() {
    LOG_ERROR(Lib_Screenshot, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceScreenShotEnable() {
    LOG_ERROR(Lib_Screenshot, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceScreenShotEnableNotification() {
    LOG_ERROR(Lib_Screenshot, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceScreenShotGetAppInfo() {
    LOG_ERROR(Lib_Screenshot, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceScreenShotGetDrcParam() {
    LOG_ERROR(Lib_Screenshot, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceScreenShotIsDisabled() {
    LOG_ERROR(Lib_Screenshot, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceScreenShotIsVshScreenCaptureDisabled() {
    LOG_ERROR(Lib_Screenshot, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceScreenShotSetOverlayImage() {
    LOG_ERROR(Lib_Screenshot, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceScreenShotSetOverlayImageWithOrigin() {
    LOG_ERROR(Lib_Screenshot, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceScreenShotSetParam() {
    LOG_ERROR(Lib_Screenshot, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceScreenShotSetDrcParam() {
    LOG_ERROR(Lib_Screenshot, "(STUBBED) called");
    return ORBIS_OK;
}

void RegisterLib(HleModuleDefinition& module) {
    auto& libSceScreenShot = module.AddLibrary("libSceScreenShot", 1, "libSceScreenShot");
    auto& libSceScreenShotDrc = module.AddLibrary("libSceScreenShotDrc", 1, "libSceScreenShot");
    LIB_FUNCTION(libSceScreenShot, "AS45QoYHjc4", _Z5dummyv);
    LIB_FUNCTION(libSceScreenShot, "JuMLLmmvRgk", sceScreenShotCapture);
    LIB_FUNCTION(libSceScreenShot, "tIYf0W5VTi8", sceScreenShotDisable);
    LIB_FUNCTION(libSceScreenShot, "ysfza71rm9M", sceScreenShotDisableNotification);
    LIB_FUNCTION(libSceScreenShot, "2xxUtuC-RzE", sceScreenShotEnable);
    LIB_FUNCTION(libSceScreenShot, "BDUaqlVdSAY", sceScreenShotEnableNotification);
    LIB_FUNCTION(libSceScreenShot, "hNmK4SdhPT0", sceScreenShotGetAppInfo);
    LIB_FUNCTION(libSceScreenShot, "VlAQIgXa2R0", sceScreenShotGetDrcParam);
    LIB_FUNCTION(libSceScreenShot, "-SV-oTNGFQk", sceScreenShotIsDisabled);
    LIB_FUNCTION(libSceScreenShot, "ICNJ-1POs84", sceScreenShotIsVshScreenCaptureDisabled);
    LIB_FUNCTION(libSceScreenShot, "ahHhOf+QNkQ", sceScreenShotSetOverlayImage);
    LIB_FUNCTION(libSceScreenShot, "73WQ4Jj0nJI", sceScreenShotSetOverlayImageWithOrigin);
    LIB_FUNCTION(libSceScreenShot, "G7KlmIYFIZc", sceScreenShotSetParam);
    LIB_FUNCTION(libSceScreenShotDrc, "itlWFWV3Tzc", sceScreenShotSetDrcParam);
};

} // namespace Libraries::ScreenShot