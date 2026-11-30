// SPDX-FileCopyrightText: Copyright 2024 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include "common/logging/log.h"
#include "core/libraries/error_codes.h"
#include "core/libraries/hmd/hmd.h"
#include "core/libraries/hmd/hmd_error.h"
#include "core/libraries/libs.h"

namespace Libraries::Hmd {

s32 PS4_SYSV_ABI sceHmdReprojectionStartMultilayer() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdReprojectionAddDisplayBuffer() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdReprojectionClearUserEventEnd() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdReprojectionClearUserEventStart() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdReprojectionDebugGetLastInfo() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdReprojectionDebugGetLastInfoMultilayer() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdReprojectionFinalize() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdReprojectionFinalizeCapture() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdReprojectionInitialize() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdReprojectionInitializeCapture() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdReprojectionQueryGarlicBuffAlign() {
    return 0x100;
}

s32 PS4_SYSV_ABI sceHmdReprojectionQueryGarlicBuffSize() {
    return 0x100000;
}

s32 PS4_SYSV_ABI sceHmdReprojectionQueryOnionBuffAlign() {
    return 0x100;
}

s32 PS4_SYSV_ABI sceHmdReprojectionQueryOnionBuffSize() {
    return 0x810;
}

s32 PS4_SYSV_ABI sceHmdReprojectionSetCallback() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdReprojectionSetDisplayBuffers() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdReprojectionSetOutputMinColor() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdReprojectionSetUserEventEnd() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdReprojectionSetUserEventStart() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdReprojectionStart() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdReprojectionStart2dVr() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdReprojectionStartCapture() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdReprojectionStartLiveCapture() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdReprojectionStartMultilayer2() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdReprojectionStartWideNear() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdReprojectionStartWideNearWithOverlay() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdReprojectionStartWithOverlay() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdReprojectionStop() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdReprojectionStopCapture() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdReprojectionStopLiveCapture() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdReprojectionUnsetCallback() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdReprojectionUnsetDisplayBuffers() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI Func_A31A0320D80EAD99() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI Func_B9A6FA0735EC7E49() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

void RegisterReprojection(HleModuleDefinition& module) {
    module.AddExports("libsceHmdReprojectionMultilayer", 1, "libSceHmd",
                      Hle::Export::Func<&sceHmdReprojectionStartMultilayer, "8gH1aLgty5I">);

    module.AddExports(
        "libSceHmd", 1, "libSceHmd",
        Hle::Export::Func<&sceHmdReprojectionAddDisplayBuffer, "NTIbBpSH9ik">,
        Hle::Export::Func<&sceHmdReprojectionClearUserEventEnd, "94+Ggm38KCg">,
        Hle::Export::Func<&sceHmdReprojectionClearUserEventStart, "mdyFbaJj66M">,
        Hle::Export::Func<&sceHmdReprojectionDebugGetLastInfo, "MdV0akauNow">,
        Hle::Export::Func<&sceHmdReprojectionDebugGetLastInfoMultilayer, "ymiwVjPB5+k">,
        Hle::Export::Func<&sceHmdReprojectionFinalize, "ZrV5YIqD09I">,
        Hle::Export::Func<&sceHmdReprojectionFinalizeCapture, "utHD2Ab-Ixo">,
        Hle::Export::Func<&sceHmdReprojectionInitialize, "OuygGEWkins">,
        Hle::Export::Func<&sceHmdReprojectionInitializeCapture, "BTrQnC6fcAk">,
        Hle::Export::Func<&sceHmdReprojectionQueryGarlicBuffAlign, "TkcANcGM0s8">,
        Hle::Export::Func<&sceHmdReprojectionQueryGarlicBuffSize, "z0KtN1vqF2E">,
        Hle::Export::Func<&sceHmdReprojectionQueryOnionBuffAlign, "IWybWbR-xvA">,
        Hle::Export::Func<&sceHmdReprojectionQueryOnionBuffSize, "kLUAkN6a1e8">,
        Hle::Export::Func<&sceHmdReprojectionSetCallback, "6CRWGc-evO4">,
        Hle::Export::Func<&sceHmdReprojectionSetDisplayBuffers, "E+dPfjeQLHI">,
        Hle::Export::Func<&sceHmdReprojectionSetOutputMinColor, "LjdLRysHU6Y">,
        Hle::Export::Func<&sceHmdReprojectionSetUserEventEnd, "knyIhlkpLgE">,
        Hle::Export::Func<&sceHmdReprojectionSetUserEventStart, "7as0CjXW1B8">,
        Hle::Export::Func<&sceHmdReprojectionStart, "dntZTJ7meIU">,
        Hle::Export::Func<&sceHmdReprojectionStart2dVr, "q3e8+nEguyE">,
        Hle::Export::Func<&sceHmdReprojectionStartCapture, "RrvyU1pjb9A">,
        Hle::Export::Func<&sceHmdReprojectionStartLiveCapture, "XZ5QUzb4ae0">,
        Hle::Export::Func<&sceHmdReprojectionStartMultilayer, "8gH1aLgty5I">,
        Hle::Export::Func<&sceHmdReprojectionStartMultilayer2, "gqAG7JYeE7A">,
        Hle::Export::Func<&sceHmdReprojectionStartWideNear, "3JyuejcNhC0">,
        Hle::Export::Func<&sceHmdReprojectionStartWideNearWithOverlay, "mKa8scOc4-k">,
        Hle::Export::Func<&sceHmdReprojectionStartWithOverlay, "kcldQ7zLYQQ">,
        Hle::Export::Func<&sceHmdReprojectionStop, "vzMEkwBQciM">,
        Hle::Export::Func<&sceHmdReprojectionStopCapture, "F7Sndm5teWw">,
        Hle::Export::Func<&sceHmdReprojectionStopLiveCapture, "PAa6cUL5bR4">,
        Hle::Export::Func<&sceHmdReprojectionUnsetCallback, "0wnZViigP9o">,
        Hle::Export::Func<&sceHmdReprojectionUnsetDisplayBuffers, "iGNNpDDjcwo">,
        Hle::Export::Func<&Func_A31A0320D80EAD99, "oxoDINgOrZk">,
        Hle::Export::Func<&Func_B9A6FA0735EC7E49, "uab6BzXsfkk">);
}
} // namespace Libraries::Hmd