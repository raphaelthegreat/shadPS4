// SPDX-FileCopyrightText: Copyright 2024 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include "common/elf_info.h"
#include "common/logging/log.h"
#include "core/libraries/error_codes.h"
#include "core/libraries/hmd/hmd.h"
#include "core/libraries/hmd/hmd_error.h"
#include "core/libraries/kernel/process.h"
#include "core/libraries/libs.h"

namespace Libraries::Hmd {

static bool g_library_initialized = false;
static s32 g_firmware_version = 0;
static s32 g_internal_handle = 0;
static Libraries::UserService::OrbisUserServiceUserId g_user_id = -1;

s32 PS4_SYSV_ABI sceHmdInitialize(const OrbisHmdInitializeParam* param) {
    if (g_library_initialized) {
        return ORBIS_HMD_ERROR_ALREADY_INITIALIZED;
    }
    if (param == nullptr) {
        return ORBIS_HMD_ERROR_PARAMETER_NULL;
    }
    LOG_WARNING(Lib_Hmd, "PSVR headsets are not supported yet");
    if (param->reserved0 != nullptr) {
        sceHmdDistortionInitialize(param->reserved0);
    }
    g_library_initialized = true;
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInitialize315(const OrbisHmdInitializeParam* param) {
    if (g_library_initialized) {
        return ORBIS_HMD_ERROR_ALREADY_INITIALIZED;
    }
    if (param == nullptr) {
        return ORBIS_HMD_ERROR_PARAMETER_NULL;
    }
    LOG_WARNING(Lib_Hmd, "PSVR headsets are not supported yet");
    g_library_initialized = true;
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdOpen(Libraries::UserService::OrbisUserServiceUserId user_id, s32 type,
                            s32 index, OrbisHmdOpenParam* param) {
    LOG_DEBUG(Lib_Hmd, "called");
    if (!g_library_initialized) {
        return ORBIS_HMD_ERROR_NOT_INITIALIZED;
    }
    if (type != 0 || index != 0 || param != nullptr) {
        return ORBIS_HMD_ERROR_PARAMETER_INVALID;
    }
    if (g_internal_handle != 0) {
        return ORBIS_HMD_ERROR_ALREADY_OPENED;
    }
    if (user_id == Libraries::UserService::ORBIS_USER_SERVICE_USER_ID_INVALID ||
        user_id == Libraries::UserService::ORBIS_USER_SERVICE_USER_ID_SYSTEM) {
        return ORBIS_HMD_ERROR_PARAMETER_INVALID;
    }

    // Return positive value representing handle.
    // Internal libSceVrTracker logic requires this handle to be different from other devices.
    g_user_id = user_id;
    g_internal_handle = 0xf000000;
    return g_internal_handle;
}

s32 PS4_SYSV_ABI sceHmdGet2DEyeOffset(s32 handle, OrbisHmdEyeOffset* left_offset,
                                      OrbisHmdEyeOffset* right_offset) {
    LOG_DEBUG(Lib_Hmd, "called");
    if (!g_library_initialized) {
        return ORBIS_HMD_ERROR_NOT_INITIALIZED;
    }
    if (handle != g_internal_handle) {
        return ORBIS_HMD_ERROR_HANDLE_INVALID;
    }
    if (g_firmware_version >= Common::ElfInfo::FW_450) {
        // Due to some faulty in-library checks, a missing headset results in this error
        // instead of the expected ORBIS_HMD_ERROR_DEVICE_DISCONNECTED error.
        return ORBIS_HMD_ERROR_HANDLE_INVALID;
    }
    if (left_offset == nullptr || right_offset == nullptr) {
        return ORBIS_HMD_ERROR_PARAMETER_NULL;
    }

    // Return default values
    left_offset->offset_x = -0.0315;
    left_offset->offset_y = 0;
    left_offset->offset_z = 0;
    right_offset->offset_x = 0.0315;
    right_offset->offset_y = 0;
    right_offset->offset_z = 0;

    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdGetAssyError(void* data) {
    LOG_DEBUG(Lib_Hmd, "called");
    if (data == nullptr) {
        return ORBIS_HMD_ERROR_PARAMETER_NULL;
    }
    if (!g_library_initialized) {
        return ORBIS_HMD_ERROR_NOT_INITIALIZED;
    }

    return ORBIS_HMD_ERROR_DEVICE_DISCONNECTED;
}

s32 PS4_SYSV_ABI sceHmdGetDeviceInformation(OrbisHmdDeviceInformation* info) {
    LOG_DEBUG(Lib_Hmd, "called");
    if (info == nullptr) {
        return ORBIS_HMD_ERROR_PARAMETER_NULL;
    }
    if (!g_library_initialized) {
        return ORBIS_HMD_ERROR_NOT_INITIALIZED;
    }

    memset(info, 0, sizeof(OrbisHmdDeviceInformation));
    info->status = OrbisHmdDeviceStatus::ORBIS_HMD_DEVICE_STATUS_NOT_DETECTED;
    info->user_id = g_user_id;
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdGetDeviceInformationByHandle(s32 handle, OrbisHmdDeviceInformation* info) {
    LOG_DEBUG(Lib_Hmd, "called");
    if (handle != g_internal_handle) {
        return ORBIS_HMD_ERROR_HANDLE_INVALID;
    }
    if (g_firmware_version >= Common::ElfInfo::FW_450) {
        // Due to some faulty in-library checks, a missing headset results in this error
        // instead of the expected ORBIS_HMD_ERROR_DEVICE_DISCONNECTED error.
        return ORBIS_HMD_ERROR_HANDLE_INVALID;
    }
    if (info == nullptr) {
        return ORBIS_HMD_ERROR_PARAMETER_NULL;
    }
    if (!g_library_initialized) {
        return ORBIS_HMD_ERROR_NOT_INITIALIZED;
    }

    memset(info, 0, sizeof(OrbisHmdDeviceInformation));
    info->status = OrbisHmdDeviceStatus::ORBIS_HMD_DEVICE_STATUS_NOT_DETECTED;
    info->user_id = g_user_id;
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdGetFieldOfView(s32 handle, OrbisHmdFieldOfView* field_of_view) {
    LOG_DEBUG(Lib_Hmd, "called");
    if (field_of_view == nullptr) {
        return ORBIS_HMD_ERROR_PARAMETER_NULL;
    }
    if (handle != g_internal_handle) {
        return ORBIS_HMD_ERROR_HANDLE_INVALID;
    }
    if (g_firmware_version >= Common::ElfInfo::FW_450) {
        // Due to some faulty in-library checks, a missing headset results in this error
        // instead of the expected ORBIS_HMD_ERROR_DEVICE_DISCONNECTED error.
        return ORBIS_HMD_ERROR_HANDLE_INVALID;
    }
    if (!g_library_initialized) {
        return ORBIS_HMD_ERROR_NOT_INITIALIZED;
    }

    // These values are a hardcoded return when a headset is connected.
    // Leaving this here for future developers.
    // field_of_view->tan_out = 1.20743;
    // field_of_view->tan_in = 1.181346;
    // field_of_view->tan_top = 1.262872;
    // field_of_view->tan_bottom = 1.262872;

    // Fails internally due to some internal library checks that break without a connected headset.
    return ORBIS_HMD_ERROR_HANDLE_INVALID;
}

s32 PS4_SYSV_ABI sceHmdGetInertialSensorData(s32 handle, void* data, s32 unk) {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    if (!g_library_initialized) {
        return ORBIS_HMD_ERROR_NOT_INITIALIZED;
    }
    if (handle != g_internal_handle) {
        return ORBIS_HMD_ERROR_HANDLE_INVALID;
    }
    if (g_firmware_version >= Common::ElfInfo::FW_450) {
        // Due to some faulty in-library checks, a missing headset results in this error
        // instead of the expected ORBIS_HMD_ERROR_DEVICE_DISCONNECTED error.
        return ORBIS_HMD_ERROR_HANDLE_INVALID;
    }

    return ORBIS_HMD_ERROR_DEVICE_DISCONNECTED;
}

s32 PS4_SYSV_ABI sceHmdClose(s32 handle) {
    LOG_DEBUG(Lib_Hmd, "called");
    if (!g_library_initialized) {
        return ORBIS_HMD_ERROR_NOT_INITIALIZED;
    }
    if (handle != g_internal_handle) {
        return ORBIS_HMD_ERROR_HANDLE_INVALID;
    }

    g_internal_handle = 0;
    g_user_id = -1;
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdTerminate() {
    LOG_DEBUG(Lib_Hmd, "called");
    if (!g_library_initialized) {
        return ORBIS_HMD_ERROR_NOT_INITIALIZED;
    }
    sceHmdDistortionTerminate();
    g_library_initialized = false;
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternal3dAudioClose() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternal3dAudioOpen() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternal3dAudioSendData() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalAnotherScreenClose() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalAnotherScreenGetAudioStatus() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalAnotherScreenGetFadeState() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalAnotherScreenGetVideoStatus() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalAnotherScreenOpen() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalAnotherScreenSendAudio() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalAnotherScreenSendVideo() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalAnotherScreenSetFadeAndSwitch() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalBindDeviceWithUserId() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalCheckDeviceModelMk3() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalCheckS3dPassModeAvailable() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalCrashReportCancel() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalCrashReportClose() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalCrashReportOpen() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalCrashReportReadData() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalCrashReportReadDataSize() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalCreateSharedMemory() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalDfuCheckAfterPvt() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalDfuCheckPartialUpdateAvailable() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalDfuClose() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalDfuGetStatus() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalDfuOpen() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalDfuReset() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalDfuSend() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalDfuSendSize() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalDfuSetMode() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalDfuStart() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalEventInitialize() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalGetBrightness() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalGetCrashDumpInfo() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalGetDebugMode() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalGetDebugSocialScreenMode() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalGetDebugTextMode() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalGetDefaultLedData() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalGetDemoMode() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalGetDeviceInformation() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalGetDeviceInformationByHandle() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalGetDeviceStatus(OrbisHmdDeviceStatus* status) {
    LOG_DEBUG(Lib_Hmd, "called");
    if (status == nullptr) {
        return ORBIS_HMD_ERROR_PARAMETER_NULL;
    }
    // Internal function fails with error DEVICE_DISCONNECTED
    *status = OrbisHmdDeviceStatus::ORBIS_HMD_DEVICE_STATUS_NOT_DETECTED;
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalGetEyeStatus() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalGetHmuOpticalParam() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalGetHmuPowerStatusForDebug() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalGetHmuSerialNumber() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalGetIPD() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalGetIpdSettingEnableForSystemService() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalGetPuBuildNumber() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalGetPuPositionParam() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalGetPuRevision() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalGetPUSerialNumber() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalGetPUVersion() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalGetRequiredPUPVersion() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalGetStatusReport() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalGetTv4kCapability() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalGetVirtualDisplayDepth() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalGetVirtualDisplayHeight() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalGetVirtualDisplaySize() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalGetVr2dData() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalIsCommonDlgMiniAppVr2d() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalIsCommonDlgVr2d() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalIsGameVr2d() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalIsMiniAppVr2d() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalMapSharedMemory() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalMirroringModeSetAspect() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalMirroringModeSetAspectDebug() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalMmapGetCount() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalMmapGetModeId() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalMmapGetSensorCalibrationData() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalMmapIsConnect() {
    LOG_DEBUG(Lib_Hmd, "called");
    // Returns 0 when device is disconnected.
    return 0;
}

s32 PS4_SYSV_ABI sceHmdInternalPushVr2dData() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalRegisterEventCallback() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalResetInertialSensor() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalResetLedForVrTracker() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalResetLedForVsh() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalSeparateModeClose() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalSeparateModeGetAudioStatus() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalSeparateModeGetVideoStatus() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalSeparateModeOpen() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalSeparateModeSendAudio() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalSeparateModeSendVideo() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalSetBrightness() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalSetCrashReportCommand() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalSetDebugGpo() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalSetDebugMode() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalSetDebugSocialScreenMode() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalSetDebugTextMode() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalSetDefaultLedData() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalSetDemoMode() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalSetDeviceConnection() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalSetForcedCrash() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalSetHmuPowerControl() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalSetHmuPowerControlForDebug() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalSetIPD() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalSetIpdSettingEnableForSystemService() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalSetLedOn() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalSetM2LedBrightness() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalSetM2LedOn() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalSetPortConnection() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalSetPortStatus() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalSetS3dPassMode() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalSetSidetone() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalSetUserType() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalSetVirtualDisplayDepth() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalSetVirtualDisplayHeight() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalSetVirtualDisplaySize() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalSetVRMode() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalSocialScreenGetFadeState() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalSocialScreenSetFadeAndSwitch() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHmdInternalSocialScreenSetOutput() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI Func_202D0D1A687FCD2F() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI Func_358DBF818A3D8A12() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI Func_5CCBADA76FE8F40E() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI Func_63D403167DC08CF0() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI Func_69383B2B4E3AEABF(s32 handle, void* data, s32 unk) {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    if (!g_library_initialized) {
        return ORBIS_HMD_ERROR_NOT_INITIALIZED;
    }
    if (handle != g_internal_handle) {
        return ORBIS_HMD_ERROR_HANDLE_INVALID;
    }
    if (g_firmware_version >= Common::ElfInfo::FW_450) {
        // Due to some faulty in-library checks, a missing headset results in this error
        // instead of the expected ORBIS_HMD_ERROR_DEVICE_DISCONNECTED error.
        return ORBIS_HMD_ERROR_HANDLE_INVALID;
    }

    return ORBIS_HMD_ERROR_DEVICE_DISCONNECTED;
}

s32 PS4_SYSV_ABI Func_791560C32F4F6D68() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI Func_7C955961EA85B6D3() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI Func_9952277839236BA7() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI Func_9A276E739E54EEAF() {
    // Stubbed on real hardware.
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI Func_9E501994E289CBE7() {
    // Stubbed on real hardware.
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI Func_A31F4DA8B3BD2E12() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI Func_A92D7C23AC364993() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI Func_ADCCC25CB876FDBE() {
    // Stubbed on real hardware.
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI Func_B16652641FE69F0E() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI Func_FC193BD653F2AF2E() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI Func_FF2E0E53015FE231() {
    LOG_ERROR(Lib_Hmd, "(STUBBED) called");
    return ORBIS_OK;
}

void RegisterLib(HleModuleDefinition& module) {
    auto& libSceHmd = module.AddLibrary("libSceHmd", 1, "libSceHmd");
    Libraries::Kernel::sceKernelGetCompiledSdkVersion(&g_firmware_version);
    LIB_FUNCTION(libSceHmd, "6biw1XHTSqQ", sceHmdClose);
    LIB_FUNCTION(libSceHmd, "BWY-qKM5hxE", sceHmdGet2DEyeOffset);
    LIB_FUNCTION(libSceHmd, "Yx+CuF11D3Q", sceHmdGetAssyError);
    LIB_FUNCTION(libSceHmd, "thDt9upZlp8", sceHmdGetDeviceInformation);
    LIB_FUNCTION(libSceHmd, "1pxQfif1rkE", sceHmdGetDeviceInformationByHandle);
    LIB_FUNCTION(libSceHmd, "NPQwYFqi0bs", sceHmdGetFieldOfView);
    LIB_FUNCTION(libSceHmd, "rU3HK9Q0r8o", sceHmdGetInertialSensorData);
    LIB_FUNCTION(libSceHmd, "K4KnH0QkT2c", sceHmdInitialize);
    LIB_FUNCTION(libSceHmd, "s-J66ar9g50", sceHmdInitialize315);
    LIB_FUNCTION(libSceHmd, "riPQfAdebHk", sceHmdInternal3dAudioClose);
    LIB_FUNCTION(libSceHmd, "wHnZU1qtiqw", sceHmdInternal3dAudioOpen);
    LIB_FUNCTION(libSceHmd, "NuEjeN8WCBA", sceHmdInternal3dAudioSendData);
    LIB_FUNCTION(libSceHmd, "QasPTUPWVZE", sceHmdInternalAnotherScreenClose);
    LIB_FUNCTION(libSceHmd, "Wr5KVtyVDG0", sceHmdInternalAnotherScreenGetAudioStatus);
    LIB_FUNCTION(libSceHmd, "whRxl6Hhrzg", sceHmdInternalAnotherScreenGetFadeState);
    LIB_FUNCTION(libSceHmd, "w8BEUsIYn8w", sceHmdInternalAnotherScreenGetVideoStatus);
    LIB_FUNCTION(libSceHmd, "0cQDAbkOt2A", sceHmdInternalAnotherScreenOpen);
    LIB_FUNCTION(libSceHmd, "Asczi8gw1NM", sceHmdInternalAnotherScreenSendAudio);
    LIB_FUNCTION(libSceHmd, "6+v7m1vwE+0", sceHmdInternalAnotherScreenSendVideo);
    LIB_FUNCTION(libSceHmd, "E0BLvy57IiQ", sceHmdInternalAnotherScreenSetFadeAndSwitch);
    LIB_FUNCTION(libSceHmd, "UTqrWB+1+SU", sceHmdInternalBindDeviceWithUserId);
    LIB_FUNCTION(libSceHmd, "ego1YdqNGpI", sceHmdInternalCheckDeviceModelMk3);
    LIB_FUNCTION(libSceHmd, "WR7XsLdjcqQ", sceHmdInternalCheckS3dPassModeAvailable);
    LIB_FUNCTION(libSceHmd, "eMI1Hq+NEwY", sceHmdInternalCrashReportCancel);
    LIB_FUNCTION(libSceHmd, "dI3StPLQlMM", sceHmdInternalCrashReportClose);
    LIB_FUNCTION(libSceHmd, "lqPT-Bf1s4I", sceHmdInternalCrashReportOpen);
    LIB_FUNCTION(libSceHmd, "QxhJs6zHUmU", sceHmdInternalCrashReportReadData);
    LIB_FUNCTION(libSceHmd, "A2jWOLPzHHE", sceHmdInternalCrashReportReadDataSize);
    LIB_FUNCTION(libSceHmd, "E9scVxt0DNg", sceHmdInternalCreateSharedMemory);
    LIB_FUNCTION(libSceHmd, "6RclvsKxr3I", sceHmdInternalDfuCheckAfterPvt);
    LIB_FUNCTION(libSceHmd, "cE99PJR6b8w", sceHmdInternalDfuCheckPartialUpdateAvailable);
    LIB_FUNCTION(libSceHmd, "SuE90Qscg0s", sceHmdInternalDfuClose);
    LIB_FUNCTION(libSceHmd, "5f-6lp7L5cY", sceHmdInternalDfuGetStatus);
    LIB_FUNCTION(libSceHmd, "dv2RqD7ZBd4", sceHmdInternalDfuOpen);
    LIB_FUNCTION(libSceHmd, "pN0HjRU86Jo", sceHmdInternalDfuReset);
    LIB_FUNCTION(libSceHmd, "mdc++HCXSsQ", sceHmdInternalDfuSend);
    LIB_FUNCTION(libSceHmd, "gjyqnphjGZE", sceHmdInternalDfuSendSize);
    LIB_FUNCTION(libSceHmd, "bl4MkWNLxKs", sceHmdInternalDfuSetMode);
    LIB_FUNCTION(libSceHmd, "a1LmvXhZ6TM", sceHmdInternalDfuStart);
    LIB_FUNCTION(libSceHmd, "+UzzSnc0z9A", sceHmdInternalEventInitialize);
    LIB_FUNCTION(libSceHmd, "uQc9P8Hrr6U", sceHmdInternalGetBrightness);
    LIB_FUNCTION(libSceHmd, "nK1g+MwMV10", sceHmdInternalGetCrashDumpInfo);
    LIB_FUNCTION(libSceHmd, "L5WZgOTw41Y", sceHmdInternalGetDebugMode);
    LIB_FUNCTION(libSceHmd, "3w8SkMfCHY0", sceHmdInternalGetDebugSocialScreenMode);
    LIB_FUNCTION(libSceHmd, "1Xmb76MHXug", sceHmdInternalGetDebugTextMode);
    LIB_FUNCTION(libSceHmd, "S0ITgPRkfUg", sceHmdInternalGetDefaultLedData);
    LIB_FUNCTION(libSceHmd, "mxjolbeBa78", sceHmdInternalGetDemoMode);
    LIB_FUNCTION(libSceHmd, "RFIi20Wp9j0", sceHmdInternalGetDeviceInformation);
    LIB_FUNCTION(libSceHmd, "P04LQJQZ43Y", sceHmdInternalGetDeviceInformationByHandle);
    LIB_FUNCTION(libSceHmd, "PPCqsD8B5uM", sceHmdInternalGetDeviceStatus);
    LIB_FUNCTION(libSceHmd, "-u82z1UhOq4", sceHmdInternalGetEyeStatus);
    LIB_FUNCTION(libSceHmd, "iINSFzCIaB8", sceHmdInternalGetHmuOpticalParam);
    LIB_FUNCTION(libSceHmd, "Csuvq2MMXHU", sceHmdInternalGetHmuPowerStatusForDebug);
    LIB_FUNCTION(libSceHmd, "UhFPniZvm8U", sceHmdInternalGetHmuSerialNumber);
    LIB_FUNCTION(libSceHmd, "aTg7K0466r8", Func_69383B2B4E3AEABF);
    LIB_FUNCTION(libSceHmd, "9exeDpk7JU8", sceHmdInternalGetIPD);
    LIB_FUNCTION(libSceHmd, "yNtYRsxZ6-A", sceHmdInternalGetIpdSettingEnableForSystemService);
    LIB_FUNCTION(libSceHmd, "EKn+IFVsz0M", sceHmdInternalGetPuBuildNumber);
    LIB_FUNCTION(libSceHmd, "AxQ6HtktYfQ", sceHmdInternalGetPuPositionParam);
    LIB_FUNCTION(libSceHmd, "ynKv9QCSbto", sceHmdInternalGetPuRevision);
    LIB_FUNCTION(libSceHmd, "3jcyx7XOm7A", sceHmdInternalGetPUSerialNumber);
    LIB_FUNCTION(libSceHmd, "+PDyXnclP5w", sceHmdInternalGetPUVersion);
    LIB_FUNCTION(libSceHmd, "67q17ERGBuw", sceHmdInternalGetRequiredPUPVersion);
    LIB_FUNCTION(libSceHmd, "uGyN1CkvwYU", sceHmdInternalGetStatusReport);
    LIB_FUNCTION(libSceHmd, "p9lSvZujLuo", sceHmdInternalGetTv4kCapability);
    LIB_FUNCTION(libSceHmd, "-Z+-9u98m9o", sceHmdInternalGetVirtualDisplayDepth);
    LIB_FUNCTION(libSceHmd, "df+b0FQnnVQ", sceHmdInternalGetVirtualDisplayHeight);
    LIB_FUNCTION(libSceHmd, "i6yROd9ygJs", sceHmdInternalGetVirtualDisplaySize);
    LIB_FUNCTION(libSceHmd, "Aajiktl6JXU", sceHmdInternalGetVr2dData);
    LIB_FUNCTION(libSceHmd, "GwFVF2KkIT4", sceHmdInternalIsCommonDlgMiniAppVr2d);
    LIB_FUNCTION(libSceHmd, "LWQpWHOSUvk", sceHmdInternalIsCommonDlgVr2d);
    LIB_FUNCTION(libSceHmd, "YiIVBPLxmfE", sceHmdInternalIsGameVr2d);
    LIB_FUNCTION(libSceHmd, "LMlWs+oKHTg", sceHmdInternalIsMiniAppVr2d);
    LIB_FUNCTION(libSceHmd, "nBv4CKUGX0Y", sceHmdInternalMapSharedMemory);
    LIB_FUNCTION(libSceHmd, "4hTD8I3CyAk", sceHmdInternalMirroringModeSetAspect);
    LIB_FUNCTION(libSceHmd, "EJwPtSSZykY", sceHmdInternalMirroringModeSetAspectDebug);
    LIB_FUNCTION(libSceHmd, "r7f7M5q3snU", sceHmdInternalMmapGetCount);
    LIB_FUNCTION(libSceHmd, "gCjTEtEsOOw", sceHmdInternalMmapGetModeId);
    LIB_FUNCTION(libSceHmd, "HAr740Mt9Hs", sceHmdInternalMmapGetSensorCalibrationData);
    LIB_FUNCTION(libSceHmd, "1PNiQR-7L6k", sceHmdInternalMmapIsConnect);
    LIB_FUNCTION(libSceHmd, "9-jaAXUNG-A", sceHmdInternalPushVr2dData);
    LIB_FUNCTION(libSceHmd, "1gkbLH5+kxU", sceHmdInternalRegisterEventCallback);
    LIB_FUNCTION(libSceHmd, "6kHBllapJas", sceHmdInternalResetInertialSensor);
    LIB_FUNCTION(libSceHmd, "k1W6RPkd0mc", sceHmdInternalResetLedForVrTracker);
    LIB_FUNCTION(libSceHmd, "dp1wu22jSGc", sceHmdInternalResetLedForVsh);
    LIB_FUNCTION(libSceHmd, "d2TeoKeqM5U", sceHmdInternalSeparateModeClose);
    LIB_FUNCTION(libSceHmd, "WxsnAsjPF7Q", sceHmdInternalSeparateModeGetAudioStatus);
    LIB_FUNCTION(libSceHmd, "eOOeG9SpEuc", sceHmdInternalSeparateModeGetVideoStatus);
    LIB_FUNCTION(libSceHmd, "gA4Xnn+NSGk", sceHmdInternalSeparateModeOpen);
    LIB_FUNCTION(libSceHmd, "stQ7AsondmE", sceHmdInternalSeparateModeSendAudio);
    LIB_FUNCTION(libSceHmd, "jfnS-OoDayM", sceHmdInternalSeparateModeSendVideo);
    LIB_FUNCTION(libSceHmd, "roHN4ml+tB8", sceHmdInternalSetBrightness);
    LIB_FUNCTION(libSceHmd, "0z2qLqedQH0", sceHmdInternalSetCrashReportCommand);
    LIB_FUNCTION(libSceHmd, "xhx5rVZEpnw", sceHmdInternalSetDebugGpo);
    LIB_FUNCTION(libSceHmd, "e7laRxRGCHc", sceHmdInternalSetDebugMode);
    LIB_FUNCTION(libSceHmd, "CRyJ7Q-ap3g", sceHmdInternalSetDebugSocialScreenMode);
    LIB_FUNCTION(libSceHmd, "dG4XPW4juU4", sceHmdInternalSetDebugTextMode);
    LIB_FUNCTION(libSceHmd, "rAXmGoO-VmE", sceHmdInternalSetDefaultLedData);
    LIB_FUNCTION(libSceHmd, "lu9I7jnUvWQ", sceHmdInternalSetDemoMode);
    LIB_FUNCTION(libSceHmd, "hyATMTuQSoQ", sceHmdInternalSetDeviceConnection);
    LIB_FUNCTION(libSceHmd, "c4mSi64bXUw", sceHmdInternalSetForcedCrash);
    LIB_FUNCTION(libSceHmd, "U9kPT4g1mFE", sceHmdInternalSetHmuPowerControl);
    LIB_FUNCTION(libSceHmd, "dX-MVpXIPwQ", sceHmdInternalSetHmuPowerControlForDebug);
    LIB_FUNCTION(libSceHmd, "4KIjvAf8PCA", sceHmdInternalSetIPD);
    LIB_FUNCTION(libSceHmd, "NbxTfUKO184", sceHmdInternalSetIpdSettingEnableForSystemService);
    LIB_FUNCTION(libSceHmd, "NnRKjf+hxW4", sceHmdInternalSetLedOn);
    LIB_FUNCTION(libSceHmd, "4AP0X9qGhqw", sceHmdInternalSetM2LedBrightness);
    LIB_FUNCTION(libSceHmd, "Mzzz2HPWM+8", sceHmdInternalSetM2LedOn);
    LIB_FUNCTION(libSceHmd, "LkBkse9Pit0", sceHmdInternalSetPortConnection);
    LIB_FUNCTION(libSceHmd, "v243mvYg0Y0", sceHmdInternalSetPortStatus);
    LIB_FUNCTION(libSceHmd, "EwXvkZpo9Go", sceHmdInternalSetS3dPassMode);
    LIB_FUNCTION(libSceHmd, "g3DKNOy1tYw", sceHmdInternalSetSidetone);
    LIB_FUNCTION(libSceHmd, "mjMsl838XM8", sceHmdInternalSetUserType);
    LIB_FUNCTION(libSceHmd, "8IS0KLkDNQY", sceHmdInternalSetVirtualDisplayDepth);
    LIB_FUNCTION(libSceHmd, "afhK5KcJOJY", sceHmdInternalSetVirtualDisplayHeight);
    LIB_FUNCTION(libSceHmd, "+zPvzIiB+BU", sceHmdInternalSetVirtualDisplaySize);
    LIB_FUNCTION(libSceHmd, "9z8Lc64NF1c", sceHmdInternalSetVRMode);
    LIB_FUNCTION(libSceHmd, "s5EqYh5kbwM", sceHmdInternalSocialScreenGetFadeState);
    LIB_FUNCTION(libSceHmd, "a1LMFZtK9b0", sceHmdInternalSocialScreenSetFadeAndSwitch);
    LIB_FUNCTION(libSceHmd, "-6FjKlMA+Yc", sceHmdInternalSocialScreenSetOutput);
    LIB_FUNCTION(libSceHmd, "d2g5Ij7EUzo", sceHmdOpen);
    LIB_FUNCTION(libSceHmd, "z-RMILqP6tE", sceHmdTerminate);
    LIB_FUNCTION(libSceHmd, "IC0NGmh-zS8", Func_202D0D1A687FCD2F);
    LIB_FUNCTION(libSceHmd, "NY2-gYo9ihI", Func_358DBF818A3D8A12);
    LIB_FUNCTION(libSceHmd, "XMutp2-o9A4", Func_5CCBADA76FE8F40E);
    LIB_FUNCTION(libSceHmd, "Y9QDFn3AjPA", Func_63D403167DC08CF0);
    LIB_FUNCTION(libSceHmd, "eRVgwy9PbWg", Func_791560C32F4F6D68);
    LIB_FUNCTION(libSceHmd, "fJVZYeqFttM", Func_7C955961EA85B6D3);
    LIB_FUNCTION(libSceHmd, "mVIneDkja6c", Func_9952277839236BA7);
    LIB_FUNCTION(libSceHmd, "miduc55U7q8", Func_9A276E739E54EEAF);
    LIB_FUNCTION(libSceHmd, "nlAZlOKJy+c", Func_9E501994E289CBE7);
    LIB_FUNCTION(libSceHmd, "ox9NqLO9LhI", Func_A31F4DA8B3BD2E12);
    LIB_FUNCTION(libSceHmd, "qS18I6w2SZM", Func_A92D7C23AC364993);
    LIB_FUNCTION(libSceHmd, "rczCXLh2-b4", Func_ADCCC25CB876FDBE);
    LIB_FUNCTION(libSceHmd, "sWZSZB-mnw4", Func_B16652641FE69F0E);
    LIB_FUNCTION(libSceHmd, "-Bk71lPyry4", Func_FC193BD653F2AF2E);
    LIB_FUNCTION(libSceHmd, "-y4OUwFf4jE", Func_FF2E0E53015FE231);

    RegisterDistortion(module);
    RegisterReprojection(module);
};

} // namespace Libraries::Hmd