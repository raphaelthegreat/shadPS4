// SPDX-FileCopyrightText: Copyright 2024 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include "common/logging/log.h"
#include "core/libraries/error_codes.h"
#include "core/libraries/hmd/hmd.h"
#include "core/libraries/hmd/hmd_error.h"
#include "core/libraries/libs.h"

namespace Libraries::Hmd {

static bool g_library_initialized = false;

s32 PS4_SYSV_ABI sceHmdDistortionInitialize(void* reserved) {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    g_library_initialized = true;
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdDistortionGet2dVrCommand() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdDistortionGetCompoundEyeCorrectionCommand() {
    // Stubbed on real hardware.
    return ORBIS_HMD_ERROR_PARAMETER_INVALID;
}

s32 PS4_SYSV_ABI sceHmdDistortionGetCorrectionCommand() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdDistortionGetWideNearCorrectionCommand() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdDistortionGetWorkMemoryAlign() {
    return 0x400;
}

s32 PS4_SYSV_ABI sceHmdDistortionGetWorkMemorySize() {
    return 0x20000;
}

s32 PS4_SYSV_ABI sceHmdDistortionSetOutputMinColor() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI Func_B26430EA74FC3DC0() {
    // Stubbed on real hardware.
    return ORBIS_HMD_ERROR_PARAMETER_INVALID;
}

s32 PS4_SYSV_ABI sceHmdGetDistortionParams() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdDistortionTerminate() {
    // Internal (non-exported) library function for terminating the distortion sub-library.
    if (!g_library_initialized) {
        return ORBIS_HMD_ERROR_NOT_INITIALIZED;
    }
    g_library_initialized = false;
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI Func_B614F290B67FB59B() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

void RegisterDistortion(HleModuleDefinition& module) {
    auto& libSceHmdDistortion = module.AddLibrary("libSceHmdDistortion", 1, "libSceHmd");
    auto& libSceHmd = module.AddLibrary("libSceHmd", 1, "libSceHmd");
    LIB_FUNCTION(libSceHmdDistortion, "gEokC+OGI8g", sceHmdDistortionGet2dVrCommand);
    LIB_FUNCTION(libSceHmd, "za4xJfzCBcM", sceHmdDistortionGet2dVrCommand);
    LIB_FUNCTION(libSceHmdDistortion, "ER2ar8yUmbk", sceHmdDistortionGetCompoundEyeCorrectionCommand);
    LIB_FUNCTION(libSceHmdDistortion, "HT8qWOTOGmo", sceHmdDistortionGetCorrectionCommand);
    LIB_FUNCTION(libSceHmd, "grCYks4m8Jw", sceHmdDistortionGetCorrectionCommand);
    LIB_FUNCTION(libSceHmdDistortion, "Vkkhy8RFIuk", sceHmdDistortionGetWideNearCorrectionCommand);
    LIB_FUNCTION(libSceHmd, "goi5ASvH-V8", sceHmdDistortionGetWideNearCorrectionCommand);
    LIB_FUNCTION(libSceHmdDistortion, "1cS7W5J-v3k", sceHmdDistortionGetWorkMemoryAlign);
    LIB_FUNCTION(libSceHmd, "8Ick-e6cDVY", sceHmdDistortionGetWorkMemoryAlign);
    LIB_FUNCTION(libSceHmdDistortion, "36xDKk+Hw7o", sceHmdDistortionGetWorkMemorySize);
    LIB_FUNCTION(libSceHmd, "D5JfdpJKvXk", sceHmdDistortionGetWorkMemorySize);
    LIB_FUNCTION(libSceHmdDistortion, "ao8NZ+FRYJE", sceHmdDistortionInitialize);
    LIB_FUNCTION(libSceHmdDistortion, "8A4T5ahi790", sceHmdDistortionSetOutputMinColor);
    LIB_FUNCTION(libSceHmd, "mP2ZcYmDg-o", sceHmdGetDistortionParams);
    LIB_FUNCTION(libSceHmdDistortion, "smQw6nT8PcA", Func_B26430EA74FC3DC0);
    LIB_FUNCTION(libSceHmd, "thTykLZ-tZs", Func_B614F290B67FB59B);
}
} // namespace Libraries::Hmd