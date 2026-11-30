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
    g_firmware_version = Core::GetGuestCompiledSdkVersion();
    module.AddExports(
        "libSceHmd", 1, "libSceHmd", Hle::Export::Func<&sceHmdClose, "6biw1XHTSqQ">,
        Hle::Export::Func<&sceHmdGet2DEyeOffset, "BWY-qKM5hxE">,
        Hle::Export::Func<&sceHmdGetAssyError, "Yx+CuF11D3Q">,
        Hle::Export::Func<&sceHmdGetDeviceInformation, "thDt9upZlp8">,
        Hle::Export::Func<&sceHmdGetDeviceInformationByHandle, "1pxQfif1rkE">,
        Hle::Export::Func<&sceHmdGetFieldOfView, "NPQwYFqi0bs">,
        Hle::Export::Func<&sceHmdGetInertialSensorData, "rU3HK9Q0r8o">,
        Hle::Export::Func<&sceHmdInitialize, "K4KnH0QkT2c">,
        Hle::Export::Func<&sceHmdInitialize315, "s-J66ar9g50">,
        Hle::Export::Func<&sceHmdInternal3dAudioClose, "riPQfAdebHk">,
        Hle::Export::Func<&sceHmdInternal3dAudioOpen, "wHnZU1qtiqw">,
        Hle::Export::Func<&sceHmdInternal3dAudioSendData, "NuEjeN8WCBA">,
        Hle::Export::Func<&sceHmdInternalAnotherScreenClose, "QasPTUPWVZE">,
        Hle::Export::Func<&sceHmdInternalAnotherScreenGetAudioStatus, "Wr5KVtyVDG0">,
        Hle::Export::Func<&sceHmdInternalAnotherScreenGetFadeState, "whRxl6Hhrzg">,
        Hle::Export::Func<&sceHmdInternalAnotherScreenGetVideoStatus, "w8BEUsIYn8w">,
        Hle::Export::Func<&sceHmdInternalAnotherScreenOpen, "0cQDAbkOt2A">,
        Hle::Export::Func<&sceHmdInternalAnotherScreenSendAudio, "Asczi8gw1NM">,
        Hle::Export::Func<&sceHmdInternalAnotherScreenSendVideo, "6+v7m1vwE+0">,
        Hle::Export::Func<&sceHmdInternalAnotherScreenSetFadeAndSwitch, "E0BLvy57IiQ">,
        Hle::Export::Func<&sceHmdInternalBindDeviceWithUserId, "UTqrWB+1+SU">,
        Hle::Export::Func<&sceHmdInternalCheckDeviceModelMk3, "ego1YdqNGpI">,
        Hle::Export::Func<&sceHmdInternalCheckS3dPassModeAvailable, "WR7XsLdjcqQ">,
        Hle::Export::Func<&sceHmdInternalCrashReportCancel, "eMI1Hq+NEwY">,
        Hle::Export::Func<&sceHmdInternalCrashReportClose, "dI3StPLQlMM">,
        Hle::Export::Func<&sceHmdInternalCrashReportOpen, "lqPT-Bf1s4I">,
        Hle::Export::Func<&sceHmdInternalCrashReportReadData, "QxhJs6zHUmU">,
        Hle::Export::Func<&sceHmdInternalCrashReportReadDataSize, "A2jWOLPzHHE">,
        Hle::Export::Func<&sceHmdInternalCreateSharedMemory, "E9scVxt0DNg">,
        Hle::Export::Func<&sceHmdInternalDfuCheckAfterPvt, "6RclvsKxr3I">,
        Hle::Export::Func<&sceHmdInternalDfuCheckPartialUpdateAvailable, "cE99PJR6b8w">,
        Hle::Export::Func<&sceHmdInternalDfuClose, "SuE90Qscg0s">,
        Hle::Export::Func<&sceHmdInternalDfuGetStatus, "5f-6lp7L5cY">,
        Hle::Export::Func<&sceHmdInternalDfuOpen, "dv2RqD7ZBd4">,
        Hle::Export::Func<&sceHmdInternalDfuReset, "pN0HjRU86Jo">,
        Hle::Export::Func<&sceHmdInternalDfuSend, "mdc++HCXSsQ">,
        Hle::Export::Func<&sceHmdInternalDfuSendSize, "gjyqnphjGZE">,
        Hle::Export::Func<&sceHmdInternalDfuSetMode, "bl4MkWNLxKs">,
        Hle::Export::Func<&sceHmdInternalDfuStart, "a1LmvXhZ6TM">,
        Hle::Export::Func<&sceHmdInternalEventInitialize, "+UzzSnc0z9A">,
        Hle::Export::Func<&sceHmdInternalGetBrightness, "uQc9P8Hrr6U">,
        Hle::Export::Func<&sceHmdInternalGetCrashDumpInfo, "nK1g+MwMV10">,
        Hle::Export::Func<&sceHmdInternalGetDebugMode, "L5WZgOTw41Y">,
        Hle::Export::Func<&sceHmdInternalGetDebugSocialScreenMode, "3w8SkMfCHY0">,
        Hle::Export::Func<&sceHmdInternalGetDebugTextMode, "1Xmb76MHXug">,
        Hle::Export::Func<&sceHmdInternalGetDefaultLedData, "S0ITgPRkfUg">,
        Hle::Export::Func<&sceHmdInternalGetDemoMode, "mxjolbeBa78">,
        Hle::Export::Func<&sceHmdInternalGetDeviceInformation, "RFIi20Wp9j0">,
        Hle::Export::Func<&sceHmdInternalGetDeviceInformationByHandle, "P04LQJQZ43Y">,
        Hle::Export::Func<&sceHmdInternalGetDeviceStatus, "PPCqsD8B5uM">,
        Hle::Export::Func<&sceHmdInternalGetEyeStatus, "-u82z1UhOq4">,
        Hle::Export::Func<&sceHmdInternalGetHmuOpticalParam, "iINSFzCIaB8">,
        Hle::Export::Func<&sceHmdInternalGetHmuPowerStatusForDebug, "Csuvq2MMXHU">,
        Hle::Export::Func<&sceHmdInternalGetHmuSerialNumber, "UhFPniZvm8U">,
        Hle::Export::Func<&Func_69383B2B4E3AEABF, "aTg7K0466r8">,
        Hle::Export::Func<&sceHmdInternalGetIPD, "9exeDpk7JU8">,
        Hle::Export::Func<&sceHmdInternalGetIpdSettingEnableForSystemService, "yNtYRsxZ6-A">,
        Hle::Export::Func<&sceHmdInternalGetPuBuildNumber, "EKn+IFVsz0M">,
        Hle::Export::Func<&sceHmdInternalGetPuPositionParam, "AxQ6HtktYfQ">,
        Hle::Export::Func<&sceHmdInternalGetPuRevision, "ynKv9QCSbto">,
        Hle::Export::Func<&sceHmdInternalGetPUSerialNumber, "3jcyx7XOm7A">,
        Hle::Export::Func<&sceHmdInternalGetPUVersion, "+PDyXnclP5w">,
        Hle::Export::Func<&sceHmdInternalGetRequiredPUPVersion, "67q17ERGBuw">,
        Hle::Export::Func<&sceHmdInternalGetStatusReport, "uGyN1CkvwYU">);

    module.AddExports(
        "libSceHmd", 1, "libSceHmd",
        Hle::Export::Func<&sceHmdInternalGetTv4kCapability, "p9lSvZujLuo">,
        Hle::Export::Func<&sceHmdInternalGetVirtualDisplayDepth, "-Z+-9u98m9o">,
        Hle::Export::Func<&sceHmdInternalGetVirtualDisplayHeight, "df+b0FQnnVQ">,
        Hle::Export::Func<&sceHmdInternalGetVirtualDisplaySize, "i6yROd9ygJs">,
        Hle::Export::Func<&sceHmdInternalGetVr2dData, "Aajiktl6JXU">,
        Hle::Export::Func<&sceHmdInternalIsCommonDlgMiniAppVr2d, "GwFVF2KkIT4">,
        Hle::Export::Func<&sceHmdInternalIsCommonDlgVr2d, "LWQpWHOSUvk">,
        Hle::Export::Func<&sceHmdInternalIsGameVr2d, "YiIVBPLxmfE">,
        Hle::Export::Func<&sceHmdInternalIsMiniAppVr2d, "LMlWs+oKHTg">,
        Hle::Export::Func<&sceHmdInternalMapSharedMemory, "nBv4CKUGX0Y">,
        Hle::Export::Func<&sceHmdInternalMirroringModeSetAspect, "4hTD8I3CyAk">,
        Hle::Export::Func<&sceHmdInternalMirroringModeSetAspectDebug, "EJwPtSSZykY">,
        Hle::Export::Func<&sceHmdInternalMmapGetCount, "r7f7M5q3snU">,
        Hle::Export::Func<&sceHmdInternalMmapGetModeId, "gCjTEtEsOOw">,
        Hle::Export::Func<&sceHmdInternalMmapGetSensorCalibrationData, "HAr740Mt9Hs">,
        Hle::Export::Func<&sceHmdInternalMmapIsConnect, "1PNiQR-7L6k">,
        Hle::Export::Func<&sceHmdInternalPushVr2dData, "9-jaAXUNG-A">,
        Hle::Export::Func<&sceHmdInternalRegisterEventCallback, "1gkbLH5+kxU">,
        Hle::Export::Func<&sceHmdInternalResetInertialSensor, "6kHBllapJas">,
        Hle::Export::Func<&sceHmdInternalResetLedForVrTracker, "k1W6RPkd0mc">,
        Hle::Export::Func<&sceHmdInternalResetLedForVsh, "dp1wu22jSGc">,
        Hle::Export::Func<&sceHmdInternalSeparateModeClose, "d2TeoKeqM5U">,
        Hle::Export::Func<&sceHmdInternalSeparateModeGetAudioStatus, "WxsnAsjPF7Q">,
        Hle::Export::Func<&sceHmdInternalSeparateModeGetVideoStatus, "eOOeG9SpEuc">,
        Hle::Export::Func<&sceHmdInternalSeparateModeOpen, "gA4Xnn+NSGk">,
        Hle::Export::Func<&sceHmdInternalSeparateModeSendAudio, "stQ7AsondmE">,
        Hle::Export::Func<&sceHmdInternalSeparateModeSendVideo, "jfnS-OoDayM">,
        Hle::Export::Func<&sceHmdInternalSetBrightness, "roHN4ml+tB8">,
        Hle::Export::Func<&sceHmdInternalSetCrashReportCommand, "0z2qLqedQH0">,
        Hle::Export::Func<&sceHmdInternalSetDebugGpo, "xhx5rVZEpnw">,
        Hle::Export::Func<&sceHmdInternalSetDebugMode, "e7laRxRGCHc">,
        Hle::Export::Func<&sceHmdInternalSetDebugSocialScreenMode, "CRyJ7Q-ap3g">,
        Hle::Export::Func<&sceHmdInternalSetDebugTextMode, "dG4XPW4juU4">,
        Hle::Export::Func<&sceHmdInternalSetDefaultLedData, "rAXmGoO-VmE">,
        Hle::Export::Func<&sceHmdInternalSetDemoMode, "lu9I7jnUvWQ">,
        Hle::Export::Func<&sceHmdInternalSetDeviceConnection, "hyATMTuQSoQ">,
        Hle::Export::Func<&sceHmdInternalSetForcedCrash, "c4mSi64bXUw">,
        Hle::Export::Func<&sceHmdInternalSetHmuPowerControl, "U9kPT4g1mFE">,
        Hle::Export::Func<&sceHmdInternalSetHmuPowerControlForDebug, "dX-MVpXIPwQ">,
        Hle::Export::Func<&sceHmdInternalSetIPD, "4KIjvAf8PCA">,
        Hle::Export::Func<&sceHmdInternalSetIpdSettingEnableForSystemService, "NbxTfUKO184">,
        Hle::Export::Func<&sceHmdInternalSetLedOn, "NnRKjf+hxW4">,
        Hle::Export::Func<&sceHmdInternalSetM2LedBrightness, "4AP0X9qGhqw">,
        Hle::Export::Func<&sceHmdInternalSetM2LedOn, "Mzzz2HPWM+8">,
        Hle::Export::Func<&sceHmdInternalSetPortConnection, "LkBkse9Pit0">,
        Hle::Export::Func<&sceHmdInternalSetPortStatus, "v243mvYg0Y0">,
        Hle::Export::Func<&sceHmdInternalSetS3dPassMode, "EwXvkZpo9Go">,
        Hle::Export::Func<&sceHmdInternalSetSidetone, "g3DKNOy1tYw">,
        Hle::Export::Func<&sceHmdInternalSetUserType, "mjMsl838XM8">,
        Hle::Export::Func<&sceHmdInternalSetVirtualDisplayDepth, "8IS0KLkDNQY">,
        Hle::Export::Func<&sceHmdInternalSetVirtualDisplayHeight, "afhK5KcJOJY">,
        Hle::Export::Func<&sceHmdInternalSetVirtualDisplaySize, "+zPvzIiB+BU">,
        Hle::Export::Func<&sceHmdInternalSetVRMode, "9z8Lc64NF1c">,
        Hle::Export::Func<&sceHmdInternalSocialScreenGetFadeState, "s5EqYh5kbwM">,
        Hle::Export::Func<&sceHmdInternalSocialScreenSetFadeAndSwitch, "a1LMFZtK9b0">,
        Hle::Export::Func<&sceHmdInternalSocialScreenSetOutput, "-6FjKlMA+Yc">,
        Hle::Export::Func<&sceHmdOpen, "d2g5Ij7EUzo">,
        Hle::Export::Func<&sceHmdTerminate, "z-RMILqP6tE">,
        Hle::Export::Func<&Func_202D0D1A687FCD2F, "IC0NGmh-zS8">,
        Hle::Export::Func<&Func_358DBF818A3D8A12, "NY2-gYo9ihI">,
        Hle::Export::Func<&Func_5CCBADA76FE8F40E, "XMutp2-o9A4">,
        Hle::Export::Func<&Func_63D403167DC08CF0, "Y9QDFn3AjPA">,
        Hle::Export::Func<&Func_791560C32F4F6D68, "eRVgwy9PbWg">,
        Hle::Export::Func<&Func_7C955961EA85B6D3, "fJVZYeqFttM">);

    module.AddExports("libSceHmd", 1, "libSceHmd",
                      Hle::Export::Func<&Func_9952277839236BA7, "mVIneDkja6c">,
                      Hle::Export::Func<&Func_9A276E739E54EEAF, "miduc55U7q8">,
                      Hle::Export::Func<&Func_9E501994E289CBE7, "nlAZlOKJy+c">,
                      Hle::Export::Func<&Func_A31F4DA8B3BD2E12, "ox9NqLO9LhI">,
                      Hle::Export::Func<&Func_A92D7C23AC364993, "qS18I6w2SZM">,
                      Hle::Export::Func<&Func_ADCCC25CB876FDBE, "rczCXLh2-b4">,
                      Hle::Export::Func<&Func_B16652641FE69F0E, "sWZSZB-mnw4">,
                      Hle::Export::Func<&Func_FC193BD653F2AF2E, "-Bk71lPyry4">,
                      Hle::Export::Func<&Func_FF2E0E53015FE231, "-y4OUwFf4jE">);

    RegisterDistortion(module);
    RegisterReprojection(module);
};

} // namespace Libraries::Hmd