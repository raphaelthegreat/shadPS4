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
    module.AddExports("libSceScreenShot", 1, "libSceScreenShot",
                      Hle::Export::Func<&_Z5dummyv, "AS45QoYHjc4">,
                      Hle::Export::Func<&sceScreenShotCapture, "JuMLLmmvRgk">,
                      Hle::Export::Func<&sceScreenShotDisable, "tIYf0W5VTi8">,
                      Hle::Export::Func<&sceScreenShotDisableNotification, "ysfza71rm9M">,
                      Hle::Export::Func<&sceScreenShotEnable, "2xxUtuC-RzE">,
                      Hle::Export::Func<&sceScreenShotEnableNotification, "BDUaqlVdSAY">,
                      Hle::Export::Func<&sceScreenShotGetAppInfo, "hNmK4SdhPT0">,
                      Hle::Export::Func<&sceScreenShotGetDrcParam, "VlAQIgXa2R0">,
                      Hle::Export::Func<&sceScreenShotIsDisabled, "-SV-oTNGFQk">,
                      Hle::Export::Func<&sceScreenShotIsVshScreenCaptureDisabled, "ICNJ-1POs84">,
                      Hle::Export::Func<&sceScreenShotSetOverlayImage, "ahHhOf+QNkQ">,
                      Hle::Export::Func<&sceScreenShotSetOverlayImageWithOrigin, "73WQ4Jj0nJI">,
                      Hle::Export::Func<&sceScreenShotSetParam, "G7KlmIYFIZc">);

    module.AddExports("libSceScreenShotDrc", 1, "libSceScreenShot",
                      Hle::Export::Func<&sceScreenShotSetDrcParam, "itlWFWV3Tzc">);
};

} // namespace Libraries::ScreenShot