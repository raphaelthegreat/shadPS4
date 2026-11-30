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
    module.AddExports(
        "libSceHmdDistortion", 1, "libSceHmd",
        Hle::Export::Func<&sceHmdDistortionGet2dVrCommand, "gEokC+OGI8g">,
        Hle::Export::Func<&sceHmdDistortionGetCompoundEyeCorrectionCommand, "ER2ar8yUmbk">,
        Hle::Export::Func<&sceHmdDistortionGetCorrectionCommand, "HT8qWOTOGmo">,
        Hle::Export::Func<&sceHmdDistortionGetWideNearCorrectionCommand, "Vkkhy8RFIuk">,
        Hle::Export::Func<&sceHmdDistortionGetWorkMemoryAlign, "1cS7W5J-v3k">,
        Hle::Export::Func<&sceHmdDistortionGetWorkMemorySize, "36xDKk+Hw7o">,
        Hle::Export::Func<&sceHmdDistortionInitialize, "ao8NZ+FRYJE">,
        Hle::Export::Func<&sceHmdDistortionSetOutputMinColor, "8A4T5ahi790">,
        Hle::Export::Func<&Func_B26430EA74FC3DC0, "smQw6nT8PcA">);

    module.AddExports(
        "libSceHmd", 1, "libSceHmd",
        Hle::Export::Func<&sceHmdDistortionGet2dVrCommand, "za4xJfzCBcM">,
        Hle::Export::Func<&sceHmdDistortionGetCorrectionCommand, "grCYks4m8Jw">,
        Hle::Export::Func<&sceHmdDistortionGetWideNearCorrectionCommand, "goi5ASvH-V8">,
        Hle::Export::Func<&sceHmdDistortionGetWorkMemoryAlign, "8Ick-e6cDVY">,
        Hle::Export::Func<&sceHmdDistortionGetWorkMemorySize, "D5JfdpJKvXk">,
        Hle::Export::Func<&sceHmdGetDistortionParams, "mP2ZcYmDg-o">,
        Hle::Export::Func<&Func_B614F290B67FB59B, "thTykLZ-tZs">);
}
} // namespace Libraries::Hmd