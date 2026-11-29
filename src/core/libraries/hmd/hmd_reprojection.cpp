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
    auto& libsceHmdReprojectionMultilayer = module.AddLibrary("libsceHmdReprojectionMultilayer", 1, "libSceHmd");
    auto& libSceHmd = module.AddLibrary("libSceHmd", 1, "libSceHmd");
    LIB_FUNCTION(libsceHmdReprojectionMultilayer, "8gH1aLgty5I", sceHmdReprojectionStartMultilayer);
    LIB_FUNCTION(libSceHmd, "NTIbBpSH9ik", sceHmdReprojectionAddDisplayBuffer);
    LIB_FUNCTION(libSceHmd, "94+Ggm38KCg", sceHmdReprojectionClearUserEventEnd);
    LIB_FUNCTION(libSceHmd, "mdyFbaJj66M", sceHmdReprojectionClearUserEventStart);
    LIB_FUNCTION(libSceHmd, "MdV0akauNow", sceHmdReprojectionDebugGetLastInfo);
    LIB_FUNCTION(libSceHmd, "ymiwVjPB5+k", sceHmdReprojectionDebugGetLastInfoMultilayer);
    LIB_FUNCTION(libSceHmd, "ZrV5YIqD09I", sceHmdReprojectionFinalize);
    LIB_FUNCTION(libSceHmd, "utHD2Ab-Ixo", sceHmdReprojectionFinalizeCapture);
    LIB_FUNCTION(libSceHmd, "OuygGEWkins", sceHmdReprojectionInitialize);
    LIB_FUNCTION(libSceHmd, "BTrQnC6fcAk", sceHmdReprojectionInitializeCapture);
    LIB_FUNCTION(libSceHmd, "TkcANcGM0s8", sceHmdReprojectionQueryGarlicBuffAlign);
    LIB_FUNCTION(libSceHmd, "z0KtN1vqF2E", sceHmdReprojectionQueryGarlicBuffSize);
    LIB_FUNCTION(libSceHmd, "IWybWbR-xvA", sceHmdReprojectionQueryOnionBuffAlign);
    LIB_FUNCTION(libSceHmd, "kLUAkN6a1e8", sceHmdReprojectionQueryOnionBuffSize);
    LIB_FUNCTION(libSceHmd, "6CRWGc-evO4", sceHmdReprojectionSetCallback);
    LIB_FUNCTION(libSceHmd, "E+dPfjeQLHI", sceHmdReprojectionSetDisplayBuffers);
    LIB_FUNCTION(libSceHmd, "LjdLRysHU6Y", sceHmdReprojectionSetOutputMinColor);
    LIB_FUNCTION(libSceHmd, "knyIhlkpLgE", sceHmdReprojectionSetUserEventEnd);
    LIB_FUNCTION(libSceHmd, "7as0CjXW1B8", sceHmdReprojectionSetUserEventStart);
    LIB_FUNCTION(libSceHmd, "dntZTJ7meIU", sceHmdReprojectionStart);
    LIB_FUNCTION(libSceHmd, "q3e8+nEguyE", sceHmdReprojectionStart2dVr);
    LIB_FUNCTION(libSceHmd, "RrvyU1pjb9A", sceHmdReprojectionStartCapture);
    LIB_FUNCTION(libSceHmd, "XZ5QUzb4ae0", sceHmdReprojectionStartLiveCapture);
    LIB_FUNCTION(libSceHmd, "8gH1aLgty5I", sceHmdReprojectionStartMultilayer);
    LIB_FUNCTION(libSceHmd, "gqAG7JYeE7A", sceHmdReprojectionStartMultilayer2);
    LIB_FUNCTION(libSceHmd, "3JyuejcNhC0", sceHmdReprojectionStartWideNear);
    LIB_FUNCTION(libSceHmd, "mKa8scOc4-k", sceHmdReprojectionStartWideNearWithOverlay);
    LIB_FUNCTION(libSceHmd, "kcldQ7zLYQQ", sceHmdReprojectionStartWithOverlay);
    LIB_FUNCTION(libSceHmd, "vzMEkwBQciM", sceHmdReprojectionStop);
    LIB_FUNCTION(libSceHmd, "F7Sndm5teWw", sceHmdReprojectionStopCapture);
    LIB_FUNCTION(libSceHmd, "PAa6cUL5bR4", sceHmdReprojectionStopLiveCapture);
    LIB_FUNCTION(libSceHmd, "0wnZViigP9o", sceHmdReprojectionUnsetCallback);
    LIB_FUNCTION(libSceHmd, "iGNNpDDjcwo", sceHmdReprojectionUnsetDisplayBuffers);
    LIB_FUNCTION(libSceHmd, "oxoDINgOrZk", Func_A31A0320D80EAD99);
    LIB_FUNCTION(libSceHmd, "uab6BzXsfkk", Func_B9A6FA0735EC7E49);
}
} // namespace Libraries::Hmd