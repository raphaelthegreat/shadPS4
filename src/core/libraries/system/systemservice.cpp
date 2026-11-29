// SPDX-FileCopyrightText: Copyright 2024-2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include <cstdlib>
#include "common/elf_info.h"
#include "common/singleton.h"
#include "core/emulator_settings.h"
#include "core/file_sys/fs.h"
#include "core/libraries/kernel/process.h"
#include "core/libraries/libs.h"
#include "core/libraries/music/music_player_service.h"
#include "core/libraries/system/systemservice.h"
#include "core/libraries/system/systemservice_error.h"
#include "emulator.h"

namespace Libraries::SystemService {

bool g_splash_status{true};
std::queue<OrbisSystemServiceEvent> g_event_queue;
std::mutex g_event_queue_mutex;
s32 g_sdk_version{};

struct ActivationSession {
    s32 handle{};
    OrbisSystemServiceActivationType type{};
    OrbisSystemServiceActivationStatus status{OrbisSystemServiceActivationStatus::None};
};

std::mutex g_activation_mutex;
std::unordered_map<s32, ActivationSession> g_activation_sessions;
s32 g_next_activation_handle{1};

bool g_hevc_activated{true};
bool g_hevc_soft_activated{true};
bool g_mpeg2_activated{true};

static const char* ActivationTypeName(OrbisSystemServiceActivationType type) {
    switch (type) {
    case OrbisSystemServiceActivationType::Mpeg2:
        return "MPEG-2";
    case OrbisSystemServiceActivationType::Hevc:
        return "HEVC";
    case OrbisSystemServiceActivationType::HevcSoft:
        return "HEVC (Software)";
    default:
        return "Unknown";
    }
}

static bool GetCodecActivated(OrbisSystemServiceActivationType type) {
    switch (type) {
    case OrbisSystemServiceActivationType::Mpeg2:
        return g_mpeg2_activated;
    case OrbisSystemServiceActivationType::Hevc:
        return g_hevc_activated;
    case OrbisSystemServiceActivationType::HevcSoft:
        return g_hevc_soft_activated;
    default:
        return true;
    }
}

static void SetCodecActivated(OrbisSystemServiceActivationType type, bool activated) {
    switch (type) {
    case OrbisSystemServiceActivationType::Mpeg2:
        g_mpeg2_activated = activated;
        break;
    case OrbisSystemServiceActivationType::Hevc:
        g_hevc_activated = activated;
        break;
    case OrbisSystemServiceActivationType::HevcSoft:
        g_hevc_soft_activated = activated;
        break;
    default:
        break;
    }
}

bool IsSplashVisible() {
    return EmulatorSettings.IsShowSplash() && g_splash_status;
}

int PS4_SYSV_ABI sceAppMessagingClearEventFlag() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceAppMessagingReceiveMsg() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceAppMessagingSendMsg() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceAppMessagingSendMsgToShellCore() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceAppMessagingSendMsgToShellUI() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceAppMessagingSetEventFlag() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceAppMessagingTryGetEventFlag() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceAppMessagingTryReceiveMsg() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI Func_C8E899ABEF7F64C4() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI Func_F74BA759B9C8D2A1() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceLncUtilAcquireCpuBudgetOfExtraAudioDevices() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceLncUtilAcquireCpuBudgetOfImeForBigApp() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceLncUtilAcquireCpuBudgetOfInGameStore() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceLncUtilActivateCdlg() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceLncUtilAddLocalProcess() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceLncUtilBlockAppSuspend() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceLncUtilBlockingGetEventForDaemon() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceLncUtilContinueApp() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceLncUtilCrashSyscore() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceLncUtilDeactivateCdlg() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceLncUtilDeclareReadyForSuspend() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceLncUtilDisableSuspendNotification() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceLncUtilEnableSuspendNotification() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceLncUtilFinishSpecialResume() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceLncUtilForceKillApp() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceLncUtilForceKillLocalProcess() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceLncUtilGetApp0DirPath() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceLncUtilGetAppCategory() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceLncUtilGetAppFocusedAppStatus() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceLncUtilGetAppId() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceLncUtilGetAppIdOfBigApp() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceLncUtilGetAppIdOfMiniApp() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceLncUtilGetAppLaunchedUser() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceLncUtilGetAppStatus() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceLncUtilGetAppStatusListForShellUIReboot() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceLncUtilGetAppTitleId() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceLncUtilGetAppType() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceLncUtilGetCdlgExec() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceLncUtilGetCoredumpState() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceLncUtilGetDbgExecutablePath() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceLncUtilGetEventForDaemon() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceLncUtilGetEventForShellUI() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceLncUtilGetGpuCrashFullDumpAppStatus() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceLncUtilGetLocalProcessStatusList() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceLncUtilGetParentSocket() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceLncUtilGetResultKillApp() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceLncUtilGetResultLaunchAppByTitleId() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceLncUtilInitialize() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceLncUtilIsActiveCdlg() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceLncUtilIsAppLaunched() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceLncUtilIsAppSuspended() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceLncUtilIsCpuBudgetOfExtraAudioDevicesAvailable() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceLncUtilIsPs2Emu() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceLncUtilIsShellUiFgAndGameBgCpuMode() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceLncUtilKickCoredumpOnlyProcMem() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceLncUtilKillApp() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceLncUtilKillAppWithReason() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceLncUtilKillLocalProcess() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceLncUtilLaunchApp() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceLncUtilLoadExec() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceLncUtilNotifyCoredumpRequestEnd() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceLncUtilNotifyCoredumpRequestProgress() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceLncUtilNotifyVshReady() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceLncUtilRaiseException() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceLncUtilRaiseExceptionLocalProcess() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceLncUtilRegisterCdlgSharedMemoryName() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceLncUtilRegisterDaemon() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceLncUtilRegisterShellUI() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceLncUtilReleaseCpuBudgetOfExtraAudioDevices() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceLncUtilReleaseCpuBudgetOfImeForBigApp() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceLncUtilReleaseCpuBudgetOfInGameStore() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceLncUtilResumeApp() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceLncUtilResumeLocalProcess() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceLncUtilSetAppFocus() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceLncUtilSetCdlgExec() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceLncUtilSetControllerFocus() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceLncUtilSetControllerFocusPermission() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceLncUtilStartKillApp() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceLncUtilStartLaunchAppByTitleId() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceLncUtilSuspendApp() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceLncUtilSuspendBackgroundApp() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceLncUtilSuspendLocalProcess() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceLncUtilSystemSuspend() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceLncUtilTerminate() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceLncUtilTryBlockAppSuspend() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceLncUtilUnblockAppSuspend() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceLncUtilUnregisterCdlgSharedMemoryName() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceLncUtilUnregisterDaemon() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceLncUtilUnregisterShellUI() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceActivateHevcSoft() {
    return sceShellCoreUtilActivateRecordActivation(OrbisSystemServiceActivationType::HevcSoft);
}

int PS4_SYSV_ABI sceSystemServiceActivateHevcSoftAbort(int handle) {
    if (handle <= 0) {
        return ORBIS_SYSTEM_SERVICE_ERROR_PARAMETER;
    }
    return sceShellCoreUtilActivateAbort(handle);
}

int PS4_SYSV_ABI sceSystemServiceActivateHevcSoftGetStatus(int handle, int* status, int* result) {
    if (handle <= 0 || !status || !result) {
        return ORBIS_SYSTEM_SERVICE_ERROR_PARAMETER;
    }
    return sceShellCoreUtilActivateGetStatus(handle, status, result);
}

int PS4_SYSV_ABI sceSystemServiceActivateHevcSoftInit(int* handle) {
    if (!handle) {
        return ORBIS_SYSTEM_SERVICE_ERROR_PARAMETER;
    }
    return sceShellCoreUtilActivateInit(OrbisSystemServiceActivationType::HevcSoft, handle);
}

int PS4_SYSV_ABI sceSystemServiceActivateHevcSoftIsActivated(bool* is_activated) {
    if (!is_activated) {
        return ORBIS_SYSTEM_SERVICE_ERROR_PARAMETER;
    }
    return sceShellCoreUtilActivateIsActivated(OrbisSystemServiceActivationType::HevcSoft,
                                               is_activated);
}

int PS4_SYSV_ABI sceSystemServiceActivateHevcSoftStart(int handle) {
    if (handle <= 0) {
        return ORBIS_SYSTEM_SERVICE_ERROR_PARAMETER;
    }
    return sceShellCoreUtilActivateStartAsync(handle);
}

int PS4_SYSV_ABI sceSystemServiceActivateHevcSoftTerm(int handle) {
    if (handle <= 0) {
        return ORBIS_SYSTEM_SERVICE_ERROR_PARAMETER;
    }
    return sceShellCoreUtilActivateTerm(handle);
}

int PS4_SYSV_ABI sceShellCoreUtilAccessibilityZoomLock() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilAccessibilityZoomUnlock() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilAcquireBgmCpuBudget() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilAcquireRemotePlayCpuBudget() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilAcquireSharePlayCpuBudget() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilActivateAbort(int handle) {
    if (handle <= 0) {
        LOG_ERROR(Lib_SystemService, "invalid handle {}", handle);
        return ORBIS_SYSTEM_SERVICE_ERROR_PARAMETER;
    }
    std::scoped_lock lock{g_activation_mutex};
    auto it = g_activation_sessions.find(handle);
    if (it == g_activation_sessions.end()) {
        LOG_ERROR(Lib_SystemService, "invalid handle {}", handle);
        return ORBIS_SYSTEM_SERVICE_ERROR_PARAMETER;
    }
    it->second.status = OrbisSystemServiceActivationStatus::Failed;
    LOG_DEBUG(Lib_SystemService, "Activation Abort: handle {}", handle);
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilActivateGetStatus(int handle, int* status, int* result) {
    if (handle <= 0 || !status || !result) {
        LOG_ERROR(Lib_SystemService, "invalid parameters");
        return ORBIS_SYSTEM_SERVICE_ERROR_PARAMETER;
    }
    std::scoped_lock lock{g_activation_mutex};
    auto it = g_activation_sessions.find(handle);
    if (it == g_activation_sessions.end()) {
        LOG_ERROR(Lib_SystemService, "invalid handle {}", handle);
        return ORBIS_SYSTEM_SERVICE_ERROR_PARAMETER;
    }
    *status = static_cast<int>(it->second.status);
    *result = ORBIS_OK;
    LOG_TRACE(Lib_SystemService, "Activation GetStatus: handle {}, status {}", handle, *status);
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilActivateInit(OrbisSystemServiceActivationType type, int* handle) {
    if (!handle) {
        LOG_ERROR(Lib_SystemService, "handle pointer is null");
        return ORBIS_SYSTEM_SERVICE_ERROR_PARAMETER;
    }
    std::scoped_lock lock{g_activation_mutex};
    const s32 new_handle = g_next_activation_handle++;
    g_activation_sessions[new_handle] = ActivationSession{
        .handle = new_handle,
        .type = type,
        .status = OrbisSystemServiceActivationStatus::Processing,
    };
    *handle = new_handle;
    LOG_DEBUG(Lib_SystemService, "Activation Init: codec {}, handle {}", ActivationTypeName(type),
              new_handle);
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilActivateIsActivated(OrbisSystemServiceActivationType type,
                                                     bool* is_activated) {
    if (!is_activated) {
        LOG_ERROR(Lib_SystemService, "is_activated pointer is null");
        return ORBIS_SYSTEM_SERVICE_ERROR_PARAMETER;
    }
    std::scoped_lock lock{g_activation_mutex};
    *is_activated = GetCodecActivated(type);
    LOG_TRACE(Lib_SystemService, "Activation IsActivated: codec {}, is_activated {}",
              ActivationTypeName(type), *is_activated);
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilActivateRecordActivation(OrbisSystemServiceActivationType type) {
    LOG_INFO(Lib_SystemService, "Codec {} recorded as activated", ActivationTypeName(type));
    std::scoped_lock lock{g_activation_mutex};
    SetCodecActivated(type, true);
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilActivateStart(int handle) {
    if (handle <= 0) {
        LOG_ERROR(Lib_SystemService, "invalid handle {}", handle);
        return ORBIS_SYSTEM_SERVICE_ERROR_PARAMETER;
    }
    std::scoped_lock lock{g_activation_mutex};
    auto it = g_activation_sessions.find(handle);
    if (it == g_activation_sessions.end()) {
        LOG_ERROR(Lib_SystemService, "invalid handle {}", handle);
        return ORBIS_SYSTEM_SERVICE_ERROR_PARAMETER;
    }
    it->second.status = OrbisSystemServiceActivationStatus::Activated;
    SetCodecActivated(it->second.type, true);
    LOG_INFO(Lib_SystemService, "Codec {} activated (handle {})",
             ActivationTypeName(it->second.type), handle);
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilActivateStartAsync(int handle) {
    return sceShellCoreUtilActivateStart(handle);
}

int PS4_SYSV_ABI sceShellCoreUtilActivateTerm(int handle) {
    if (handle <= 0) {
        LOG_ERROR(Lib_SystemService, "invalid handle {}", handle);
        return ORBIS_SYSTEM_SERVICE_ERROR_PARAMETER;
    }
    std::scoped_lock lock{g_activation_mutex};
    auto it = g_activation_sessions.find(handle);
    if (it == g_activation_sessions.end()) {
        LOG_ERROR(Lib_SystemService, "invalid handle {}", handle);
        return ORBIS_SYSTEM_SERVICE_ERROR_PARAMETER;
    }
    g_activation_sessions.erase(it);
    LOG_DEBUG(Lib_SystemService, "Activation Term: handle {}", handle);
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilChangeRunLevel() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilChangeToStaffModeForIDU() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilCheckerAbort() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilCleanupCrashReport() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilClearAppData() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilClearPsnAccountInfo() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilCrashReportRequestCancel() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilDeclareBeginOfExternalStorageAppMove() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilDeclareEndOfExternalStorageAppMove() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilDeleteDiscInstalledTitleWorkaroundFile() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilDeleteDownloadedHidConfigFile() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilDeleteDownloadedNetEvConfigFile() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilDeleteDownloadedTitleWorkaroundFile() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilDeleteSmrHddDummyData() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilDoFsck() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilDownloadHidConfigFileFromServer() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilDownloadNetEvConfigFileFromServer() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilDownloadTitleWorkaroundFileFromServer() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilEnterPowerLockSection() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilExecuteCrashReport() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilExfatFormatExternalHdd() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilExitMiniApp() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilExitMiniAppWithValue() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilFillUpSpaceOnSmrHdd() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilFormatExternalHdd() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilFormatHddForRestore() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilFreeUpSpaceOnSmrHdd() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilGetAppData() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilGetAppEnableTTS() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilGetAppEnterButtonAssign() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilGetAppLaunchedParamInt() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilGetAppLaunchedParamIntByBudgetType() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilGetAppLaunchedParamString() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilGetAppLaunchedParamStringByBudgetType() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilGetAppLaunchTypeInfo() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilGetAutoPowerDownRemainingSeconds() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilGetBasicProductShape() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilGetCheckerString() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilGetCheckerStringEx() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilGetCloudClientStatus() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilGetCrashReportCoreFileSetSize() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilGetCrashReportFilterInfoStart() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilGetCrashReportInfoForBoot() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilGetCrashReportInfoForBootStart() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilGetCrashReportInfoStart() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreutilGetCrashReportProcessInformation() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilGetCrashReportResult() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilGetCrashReportStatus() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilGetCrashReportUploadStatus() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilGetDeviceIndexBehavior() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilGetDeviceIndexBehaviorWithTimeout() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilGetEffectiveTotalSizeOfUserPartition() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilGetFreeSizeOfAvContentsTmp() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilGetFreeSizeOfUserPartition() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilGetFsckProgress() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilGetGameLiveStreamingStatus() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilGetGnmCompositorOnScreenProfilerFlag() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilGetGpuLoadEmulationMode() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilGetGpuLoadEmulationModeByAppId() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilGetHidConfigFileInfoString() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilGetHidConfigFileString() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilGetHidConfigName() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilGetHidConfigNum() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilGetIDUMode() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilGetImposeMenuFlagForPs2Emu() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilGetManifestFileStatus() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilGetNeedSizeOfAppContent() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilGetNetEvConfigFileInfoString() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilGetOptimizationStatus() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilGetOutOfVrPlayZoneWarning() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilGetPapcGamePcl() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilGetPbtcUserInfoList() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilGetPlatformPrivacyDefinitionEventData() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilGetPlatformPrivacySetting() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilGetProgressOfFormatExternalHdd() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilGetProgressOfFsck() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilGetPsnAccountInfo() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilGetPsStoreIconLayout() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilGetPsStoreIconState() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilGetRegion() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilGetRemotePlayStatus() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilGetRunLevel() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilGetSharePlayStatus() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilGetShellUIVMStats() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilGetSmrHddInfoString() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilGetSocialScreenStatus() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilGetSplashScreenState() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilGetSupportSiteURL() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilGetSuspendConfirmationDialogFlag() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilGetSystemBGState() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilGetSystemBGWaveColor() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilGetSystemBGWaveState() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilGetTitleWorkaroundFileInfoString() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilGetTitleWorkaroundFileString() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilGetUIStatus() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilGetUserFocus() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilGetUserIdOfMorpheusUser() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilGetVersionNumberOfCameraCalibrationData() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilGoBackToKratosCurrentSessionGame() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilHideBlocksFromUser() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilIncrementVersionNumberOfCameraCalibrationData() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilIsAccessibilityZoomLocked() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilIsBgmCpuBudgetAcquired() {
    LOG_DEBUG(Lib_SystemService, "called");
    return 1;
}

int PS4_SYSV_ABI sceShellCoreUtilIsBgmCpuBudgetAvailable() {
    LOG_DEBUG(Lib_SystemService, "called");
    return 1;
}

int PS4_SYSV_ABI sceShellCoreUtilIsBgmPlaying() {
    LOG_DEBUG(Lib_SystemService, "called");
    return Libraries::MusicPlayerService::IsBgmPlaying() ? 1 : 0;
}

int PS4_SYSV_ABI sceShellCoreUtilIsExternalStorageAppMoveInProgress() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilIsEyeToEyeDistanceAdjusted() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilIsGameLiveStreamingOnAir() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilIsImposeScreenOverlaid() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilIsInSystemSuspendBlackList() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilIsInternalKratosUser() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilIsKilledOrSuspendedByLogout() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilIsNeededCrashReport() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilIsPowerSaveAlertRequested() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilIsRemotePlayCpuBudgetAcquired() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilIsScreenSaverOn() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilIsSharePlayCpuBudgetAcquired() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilIsShowCrashReport() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilIsTemperatureDanger() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilIsTitleWorkaroundEnabled() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilIsUsbMassStorageMounted() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilLaunchByUri() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilLeavePowerLockSection() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilLog() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilMakeManifestFile() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilMountAppRight() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilMountDownloadDataForShellUI() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilMountHddForBackup() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilMountHddForRestore() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilNavigateToAnotherApp() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilNavigateToGoHome() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilNavigateToLaunchedApp() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilNotificationCancelForIDU() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilNotificationRequestedForIDU() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilNotifyBgmCoreTermination() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilNotifyFarsightUIDone() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilNotifyFsReadError() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilNotifyPsnAccountInfoReceived() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilNotifyYouTubeAccountLinkStatusChanged() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilPfAuthClientConsoleTokenClearCache() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilPostActivityForPsNow() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilPostErrorLog() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilPostLaunchConfirmResult() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilPostPsmEventToShellUI() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilPreNotifyOfGameLiveStreaming() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilPreNotifyOfRemotePlay() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilPreNotifyOfSharePlay() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilReleaseBgmCpuBudget() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilReleaseRemotePlayCpuBudget() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilReleaseSharePlayCpuBudget() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilReportSessionErrorToGaikaiController() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilReportUnexpectedFatalErrorToSystemTelemetry() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilRequestCameraCalibration() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilRequestEjectDevice() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilRequestRebootApp() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilRequestShutdown() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilResetAutoPowerDownTimer() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilResetBgdcConfig() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilSetAppData() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilSetBgmProhibition() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilSetDeviceIndexBehavior() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilSetGameLiveStreamingOnAirFlag() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilSetGameLiveStreamingStatus() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilSetGnmCompositorOnScreenProfilerFlag() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilSetGpuLoadEmulationMode() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilSetGpuLoadEmulationModeByAppId() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilSetIDUMode() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilSetImposeStatusFlag() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilSetPsStoreIconLayout() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilSetPsStoreIconState() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilSetRemotePlayStatus() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilSetSharePlayStatus() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilSetSkipUpdateCheck() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilSetSocialScreenStatus() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilSetSplashScreenState() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilSetSystemBGState() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilSetSystemBGWaveColor() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilSetSystemBGWaveState() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilSetUIStatus() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilSetUserFocus() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilShowCriticalErrorDialog() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilShowErrorDialog() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilShowErrorDialogWithFormatArgs() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilShowErrorDialogWithParam() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilShowPsUnderLockIndicator() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilSignalUserInput() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilStartOptimization() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilStartPsNowGame() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilStopOptimization() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilStopPsNowGame() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilTestBusTransferSpeed() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilTickHeartBeat() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilTriggerPapcRecalculation() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilTriggerPapcUpdate() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilTurnOffScreenSaver() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilUnmountAppRight() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilUnmountDownloadDataForShellUI() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilUnmountHddForBackup() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilUnmountHddForRestore() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceShellCoreUtilWriteSmrHddDummyData() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI Func_1E5CA5A71FA7F028() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI Func_6D43644F75C38346() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI Func_739FB849CB28F445() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI Func_B20628FF35C74111() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceAddLocalProcessForJvm() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceGetParentSocketForJvm() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceKillLocalProcessForJvm() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceAcquireFb0() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceAddLocalProcess() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceAddLocalProcessForPsmKit() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceChangeAcpClock() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceChangeCpuClock() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceChangeGpuClock() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceChangeMemoryClock() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceChangeMemoryClockToBaseMode() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceChangeMemoryClockToDefault() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceChangeMemoryClockToMultiMediaMode() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceChangeNumberOfGpuCu() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceChangeSamuClock() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceChangeUvdClock() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceChangeVceClock() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceDisableMusicPlayer() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceDisablePersonalEyeToEyeDistanceSetting() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceDisableSuspendConfirmationDialog() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceEnablePersonalEyeToEyeDistanceSetting() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceEnableSuspendConfirmationDialog() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceGetAppFocusedAppStatus() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceGetAppIdOfBigApp() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceGetAppIdOfMiniApp() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceGetAppStatus() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceGetAppType() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI
sceSystemServiceGetDisplaySafeAreaInfo(OrbisSystemServiceDisplaySafeAreaInfo* info) {
    LOG_DEBUG(Lib_SystemService, "called");
    if (info == nullptr) {
        LOG_ERROR(Lib_SystemService, "OrbisSystemServiceDisplaySafeAreaInfo is null");
        return ORBIS_SYSTEM_SERVICE_ERROR_PARAMETER;
    }
    info->ratio = 1.0f;
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceGetEventForDaemon() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceGetGpuLoadEmulationMode() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceGetHdrToneMapLuminance() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceGetLocalProcessStatusList() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceGetParentSocket() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceGetParentSocketForPsmKit() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceGetPSButtonEvent() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceGetRenderingMode() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceSystemServiceGetStatus(OrbisSystemServiceStatus* status) {
    LOG_TRACE(Lib_SystemService, "called");
    if (status == nullptr) {
        LOG_ERROR(Lib_SystemService, "OrbisSystemServiceStatus is null");
        return ORBIS_SYSTEM_SERVICE_ERROR_PARAMETER;
    }

    std::lock_guard<std::mutex> lock(g_event_queue_mutex);
    status->event_num = static_cast<s32>(g_event_queue.size());
    status->is_system_ui_overlaid = false;
    status->is_in_background_execution = false;
    status->is_cpu_mode7_cpu_normal = true;
    status->is_game_live_streaming_on_air = false;
    status->is_out_of_vr_play_area = false;
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceGetTitleWorkaroundInfo() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceGetVersionNumberOfCameraCalibrationData() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceSystemServiceHideSplashScreen() {
    LOG_INFO(Lib_SystemService, "called");
    g_splash_status = false;
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceIsAppSuspended() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceIsBgmPlaying() {
    LOG_DEBUG(Lib_SystemService, "called");
    return Libraries::MusicPlayerService::IsBgmPlaying() ? 1 : 0;
}

int PS4_SYSV_ABI sceSystemServiceIsEyeToEyeDistanceAdjusted() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceIsScreenSaverOn() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceIsShellUiFgAndGameBgCpuMode() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceKillApp() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceKillLocalProcess() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceKillLocalProcessForPsmKit() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceLaunchApp() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceLaunchEventDetails() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceLaunchTournamentList() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceLaunchTournamentsTeamProfile() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceLaunchWebBrowser() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceLoadExec(const char* path, const char* argv[]) {
    LOG_DEBUG(Lib_SystemService, "called");
    auto emu = Common::Singleton<Core::Emulator>::Instance();
    auto mnt = Common::Singleton<Core::FileSys::MntPoints>::Instance();
    // Validate through the mount stack so archive-backed targets resolve.
    if (!mnt->Exists(std::string_view(path))) {
        LOG_INFO(Lib_SystemService, "Restart called with invalid file '{}', exiting.", path);
        std::quick_exit(0);
    }
    std::filesystem::path exec_path;
    if (auto handle = mnt->Open(std::string_view(path), /*writable=*/false)) {
        if (auto host = handle->GetHostPath(); host.has_value()) {
            exec_path = *host;
        } else {
            exec_path = std::filesystem::path(std::string_view(path));
        }
    } else {
        exec_path = mnt->GetHostPath(std::string_view(path));
    }
    std::vector<std::string> args;
    if (argv != nullptr) {
        for (const char** ptr = argv; *ptr != nullptr; ptr++) {
            args.push_back(std::string(*ptr));
        }
    }
    emu->Restart(exec_path, args);
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceNavigateToAnotherApp() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceNavigateToGoBack() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceNavigateToGoBackWithValue() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceNavigateToGoHome() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceSystemServiceParamGetInt(OrbisSystemServiceParamId param_id, int* value) {
    // TODO this probably should be stored in config for UI configuration
    LOG_DEBUG(Lib_SystemService, "called param_id {}", u32(param_id));
    if (value == nullptr) {
        LOG_ERROR(Lib_SystemService, "value is null");
        return ORBIS_SYSTEM_SERVICE_ERROR_PARAMETER;
    }
    switch (param_id) {
    case OrbisSystemServiceParamId::Lang: {
        s32 lang = EmulatorSettings.GetConsoleLanguage();
        if (lang == 0x15 && g_sdk_version < Common::ElfInfo::FW_200) {
            lang = 0x12;
        }
        if (lang == 0x16 && g_sdk_version < Common::ElfInfo::FW_250) {
            lang = 2;
        }
        if ((lang >= 0x17 && lang <= 0x1a) && g_sdk_version < Common::ElfInfo::FW_500) {
            lang = 0x12;
        }
        if ((lang >= 0x1b && lang <= 0x1d) && g_sdk_version < Common::ElfInfo::FW_500) {
            lang = 1;
        }
        if (lang == 0x1e && g_sdk_version < Common::ElfInfo::FW_1000) {
            lang = 0x12;
        }
        *value = lang;
        break;
    }
    case OrbisSystemServiceParamId::DateFormat:
        *value = u32(OrbisSystemParamDateFormat::FmtDDMMYYYY);
        break;
    case OrbisSystemServiceParamId::TimeFormat:
        *value = u32(OrbisSystemParamTimeFormat::Fmt24Hour);
        break;
    case OrbisSystemServiceParamId::TimeZone: {
#ifdef _WIN32
        _tzset();
        *value = -static_cast<int>(_timezone / 60);
#else
        time_t t = time(nullptr);
        struct tm tm_val;
        localtime_r(&t, &tm_val);
        long dst_sec = (tm_val.tm_isdst > 0) ? 3600 : 0;
        long standard_offset_sec = tm_val.tm_gmtoff - dst_sec;
        *value = static_cast<int>(standard_offset_sec / 60);
#endif
        break;
    }
    case OrbisSystemServiceParamId::Summertime: {
        time_t t = time(nullptr);
        struct tm tm_val;
#ifdef _WIN32
        localtime_s(&tm_val, &t);
#else
        localtime_r(&t, &tm_val);
#endif
        *value = (tm_val.tm_isdst > 0) ? 1 : 0;
        break;
    }
    case OrbisSystemServiceParamId::GameParentalLevel:
        *value = u32(OrbisSystemParamGameParentalLevel::Off);
        break;
    case OrbisSystemServiceParamId::EnterButtonAssign:
        *value = u32(EmulatorSettings.IsCircleEnter() ? OrbisSystemParamEnterButtonAssign::Circle
                                                      : OrbisSystemParamEnterButtonAssign::Cross);
        break;
    case OrbisSystemServiceParamId::ClosedCaptionDisplay:
    case OrbisSystemServiceParamId::ClosedCaptionEnabled:
    case OrbisSystemServiceParamId::ClosedCaptionTextSize:
    case OrbisSystemServiceParamId::ClosedCaptionFont:
    case OrbisSystemServiceParamId::ClosedCaptionTextColor:
    case OrbisSystemServiceParamId::ClosedCaptionTextOpacity:
    case OrbisSystemServiceParamId::ClosedCaptionEdgeType:
    case OrbisSystemServiceParamId::ClosedCaptionEdgeColor:
    case OrbisSystemServiceParamId::ClosedCaptionBackgroundColor:
    case OrbisSystemServiceParamId::ClosedCaptionBackgroundOpacity:
    case OrbisSystemServiceParamId::ClosedCaptionWindowColor:
    case OrbisSystemServiceParamId::ClosedCaptionWindowOpacity:
    case OrbisSystemServiceParamId::AccessibilityHighContrast:
    case OrbisSystemServiceParamId::AccessibilityInvertColors:
    case OrbisSystemServiceParamId::AccessibilityLargeText:
    case OrbisSystemServiceParamId::AccessibilityBoldText:
    case OrbisSystemServiceParamId::AccessibilityZoom:
    case OrbisSystemServiceParamId::CustomButtonAssignments:
        *value = 0;
        break;
    default:
        LOG_ERROR(Lib_SystemService, "param_id {} unsupported!", u32(param_id));
        *value = 0;
    }

    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceParamGetString() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServicePowerTick() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceRaiseExceptionLocalProcess() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceSystemServiceReceiveEvent(OrbisSystemServiceEvent* event) {
    LOG_TRACE(Lib_SystemService, "called");
    if (event == nullptr) {
        return ORBIS_SYSTEM_SERVICE_ERROR_PARAMETER;
    }

    std::lock_guard<std::mutex> lock(g_event_queue_mutex);
    if (g_event_queue.empty()) {
        return ORBIS_SYSTEM_SERVICE_ERROR_NO_EVENT;
    }

    *event = g_event_queue.front();
    g_event_queue.pop();
    LOG_DEBUG(Lib_SystemService, "delivered event type={:#x} ({} still queued)",
              static_cast<u32>(event->event_type), g_event_queue.size());
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceReenableMusicPlayer() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceRegisterDaemon() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceReleaseFb0() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceReportAbnormalTermination() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceRequestCameraCalibration() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceRequestToChangeRenderingMode() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceResumeLocalProcess() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceSetControllerFocusPermission() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceSetGpuLoadEmulationMode() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceSetOutOfVrPlayAreaFlag() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceSetOutOfVrPlayZoneWarning() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceShowControllerSettings() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceShowDisplaySafeAreaSettings() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceShowEyeToEyeDistanceSetting() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceSuspendBackgroundApp() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceSuspendLocalProcess() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceTickVideoPlayback() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceTurnOffScreenSaver() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI Func_9031A344CB540F1A() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI Func_A9D4CF2568EAB837() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceLaunchWebApp() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI Func_B8495C766861FDCF() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceGetDbgExecutablePath() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceActivateHevc() {
    return sceShellCoreUtilActivateRecordActivation(OrbisSystemServiceActivationType::Hevc);
}

int PS4_SYSV_ABI sceSystemServiceActivateHevcAbort(int handle) {
    if (handle <= 0) {
        return ORBIS_SYSTEM_SERVICE_ERROR_PARAMETER;
    }
    return sceShellCoreUtilActivateAbort(handle);
}

int PS4_SYSV_ABI sceSystemServiceActivateHevcGetStatus(int handle, int* status, int* result) {
    if (handle <= 0 || !status || !result) {
        return ORBIS_SYSTEM_SERVICE_ERROR_PARAMETER;
    }
    return sceShellCoreUtilActivateGetStatus(handle, status, result);
}

int PS4_SYSV_ABI sceSystemServiceActivateHevcInit(int* handle) {
    if (!handle) {
        return ORBIS_SYSTEM_SERVICE_ERROR_PARAMETER;
    }
    return sceShellCoreUtilActivateInit(OrbisSystemServiceActivationType::Hevc, handle);
}

int PS4_SYSV_ABI sceSystemServiceActivateHevcIsActivated(bool* is_activated) {
    if (!is_activated) {
        return ORBIS_SYSTEM_SERVICE_ERROR_PARAMETER;
    }
    return sceShellCoreUtilActivateIsActivated(OrbisSystemServiceActivationType::Hevc,
                                               is_activated);
}

int PS4_SYSV_ABI sceSystemServiceActivateHevcStart(int handle) {
    if (handle <= 0) {
        return ORBIS_SYSTEM_SERVICE_ERROR_PARAMETER;
    }
    return sceShellCoreUtilActivateStartAsync(handle);
}

int PS4_SYSV_ABI sceSystemServiceActivateHevcTerm(int handle) {
    if (handle <= 0) {
        return ORBIS_SYSTEM_SERVICE_ERROR_PARAMETER;
    }
    return sceShellCoreUtilActivateTerm(handle);
}

int PS4_SYSV_ABI sceSystemServiceActivateMpeg2Abort(int handle) {
    if (handle <= 0) {
        return ORBIS_SYSTEM_SERVICE_ERROR_PARAMETER;
    }
    return sceShellCoreUtilActivateAbort(handle);
}

int PS4_SYSV_ABI sceSystemServiceActivateMpeg2GetStatus(int handle, int* status, int* result) {
    if (handle <= 0 || !status || !result) {
        return ORBIS_SYSTEM_SERVICE_ERROR_PARAMETER;
    }
    return sceShellCoreUtilActivateGetStatus(handle, status, result);
}

int PS4_SYSV_ABI sceSystemServiceActivateMpeg2Init(int* handle) {
    if (!handle) {
        return ORBIS_SYSTEM_SERVICE_ERROR_PARAMETER;
    }
    return sceShellCoreUtilActivateInit(OrbisSystemServiceActivationType::Mpeg2, handle);
}

int PS4_SYSV_ABI sceSystemServiceActivateMpeg2IsActivated(bool* is_activated) {
    if (!is_activated) {
        return ORBIS_SYSTEM_SERVICE_ERROR_PARAMETER;
    }
    return sceShellCoreUtilActivateIsActivated(OrbisSystemServiceActivationType::Mpeg2,
                                               is_activated);
}

int PS4_SYSV_ABI sceSystemServiceActivateMpeg2Start(int handle) {
    if (handle <= 0) {
        return ORBIS_SYSTEM_SERVICE_ERROR_PARAMETER;
    }
    return sceShellCoreUtilActivateStartAsync(handle);
}

int PS4_SYSV_ABI sceSystemServiceActivateMpeg2Term(int handle) {
    if (handle <= 0) {
        return ORBIS_SYSTEM_SERVICE_ERROR_PARAMETER;
    }
    return sceShellCoreUtilActivateTerm(handle);
}

int PS4_SYSV_ABI sceSystemStateMgrCancelShutdownTimer() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemStateMgrEnterMediaPlaybackMode() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemStateMgrEnterStandby() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemStateMgrExtendShutdownTimer() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemStateMgrExtendShutdownTimerForPostAutoUpdateProcess() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemStateMgrGetCurrentState() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemStateMgrGetTriggerCode() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemStateMgrIsBdDriveReady() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemStateMgrIsGpuPerformanceNormal() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemStateMgrIsShellUIShutdownInProgress() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemStateMgrIsStandbyModeEnabled() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemStateMgrLeaveMediaPlaybackMode() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemStateMgrNotifySystemSuspendResumeProgress() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemStateMgrReboot() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemStateMgrSendCecOneTouchPlayCommand() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemStateMgrStartRebootTimer() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemStateMgrStartShutdownTimer() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemStateMgrStartStadbyTimer() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemStateMgrStartVshAutoUpdateTimer() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemStateMgrTickMusicPlayback() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemStateMgrTickPartyChat() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemStateMgrTurnOff() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemStateMgrVshAutoUpdate() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemStateMgrWaitVshAutoUpdateVerifyDone() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemStateMgrWakeUp() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI Func_89F262179C22B49E() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI Func_AC8A8FAB4A1696B8() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceInvokeAppLaunchLink() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceShowClosedCaptionAdvancedSettings() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceShowClosedCaptionSettings() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceSetPowerSaveLevel() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceInitializeForShellCore() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI Func_7C1183FC73629929() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceDisablePartyVoice() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceReenablePartyVoice() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceGetPlatformPrivacyDefinitionData() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceGetPlatformPrivacyDefinitionVersion() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceGetPlatformPrivacySetting() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceDeclareReadyForSuspend() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceDisableSuspendNotification() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceEnableSuspendNotification() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceRequestPowerOff() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceRequestReboot() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceAddLocalProcessForPs2Emu() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceGetParentSocketForPs2Emu() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceKillLocalProcessForPs2Emu() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceShowImposeMenuForPs2Emu() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceSaveVideoToken() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceLaunchStore() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceTelemetrySetData() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI Func_C67FC780F5B6F71E() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceLaunchUdsApp() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceLoadExecVideoServiceWebApp() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceDisableVoiceRecognition() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemServiceReenableVoiceRecognition() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI Func_6B1CDB955F0EBD65() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI Func_CB5E885E225F69F0() {
    LOG_ERROR(Lib_SystemService, "(STUBBED) called");
    return ORBIS_OK;
}

void PushSystemServiceEvent(const OrbisSystemServiceEvent& event) {
    std::lock_guard<std::mutex> lock(g_event_queue_mutex);
    g_event_queue.push(event);
}

void RegisterLib(HleModuleDefinition& module) {
    auto& libSceAppMessaging = module.AddLibrary("libSceAppMessaging", 1, "libSceSystemService");
    auto& libSceLncUtil = module.AddLibrary("libSceLncUtil", 1, "libSceSystemService");
    auto& libSceSystemServiceActivateHevcSoft = module.AddLibrary("libSceSystemServiceActivateHevcSoft", 1, "libSceSystemService");
    auto& libSceShellCoreUtil = module.AddLibrary("libSceShellCoreUtil", 1, "libSceSystemService");
    auto& libSceSystemService_jvm = module.AddLibrary("libSceSystemService_jvm", 1, "libSceSystemService");
    auto& libSceSystemService = module.AddLibrary("libSceSystemService", 1, "libSceSystemService");
    auto& libSceSystemServiceWebApp = module.AddLibrary("libSceSystemServiceWebApp", 1, "libSceSystemService");
    auto& libSceSystemServiceDbg = module.AddLibrary("libSceSystemServiceDbg", 1, "libSceSystemService");
    auto& libSceSystemServiceActivateHevc = module.AddLibrary("libSceSystemServiceActivateHevc", 1, "libSceSystemService");
    auto& libSceSystemServiceActivateMpeg2 = module.AddLibrary("libSceSystemServiceActivateMpeg2", 1, "libSceSystemService");
    auto& libSceSystemStateMgr = module.AddLibrary("libSceSystemStateMgr", 1, "libSceSystemService");
    auto& libSceSystemServiceAppLaunchLink = module.AddLibrary("libSceSystemServiceAppLaunchLink", 1, "libSceSystemService");
    auto& libSceSystemServiceClosedCaption = module.AddLibrary("libSceSystemServiceClosedCaption", 1, "libSceSystemService");
    auto& libSceSystemServiceEyeToEyeDistance = module.AddLibrary("libSceSystemServiceEyeToEyeDistance", 1, "libSceSystemService");
    auto& libSceSystemServicePowerSaveLevel = module.AddLibrary("libSceSystemServicePowerSaveLevel", 1, "libSceSystemService");
    auto& libSceSystemServiceForShellCoreOnly = module.AddLibrary("libSceSystemServiceForShellCoreOnly", 1, "libSceSystemService");
    auto& libSceSystemServicePadspkRouting = module.AddLibrary("libSceSystemServicePadspkRouting", 1, "libSceSystemService");
    auto& libSceSystemServicePartyVoice = module.AddLibrary("libSceSystemServicePartyVoice", 1, "libSceSystemService");
    auto& libSceSystemServicePlatformPrivacy = module.AddLibrary("libSceSystemServicePlatformPrivacy", 1, "libSceSystemService");
    auto& libSceSystemServiceSuspend = module.AddLibrary("libSceSystemServiceSuspend", 1, "libSceSystemService");
    auto& libSceSystemServicePowerControl = module.AddLibrary("libSceSystemServicePowerControl", 1, "libSceSystemService");
    auto& libSceSystemServicePs2Emu = module.AddLibrary("libSceSystemServicePs2Emu", 1, "libSceSystemService");
    auto& libSceSystemServiceVideoToken = module.AddLibrary("libSceSystemServiceVideoToken", 1, "libSceSystemService");
    auto& libSceSystemServicePsmKit = module.AddLibrary("libSceSystemServicePsmKit", 1, "libSceSystemService");
    auto& libSceSystemServiceStore = module.AddLibrary("libSceSystemServiceStore", 1, "libSceSystemService");
    auto& libSceSystemServiceTelemetry = module.AddLibrary("libSceSystemServiceTelemetry", 1, "libSceSystemService");
    auto& libSceSystemServiceTournamentMlg = module.AddLibrary("libSceSystemServiceTournamentMlg", 1, "libSceSystemService");
    auto& libSceSystemServiceUdsApp = module.AddLibrary("libSceSystemServiceUdsApp", 1, "libSceSystemService");
    auto& libSceSystemServiceVideoServiceWebApp = module.AddLibrary("libSceSystemServiceVideoServiceWebApp", 1, "libSceSystemService");
    auto& libSceSystemServiceVoiceRecognition = module.AddLibrary("libSceSystemServiceVoiceRecognition", 1, "libSceSystemService");
    auto& libSceSystemServiceWebBrowser = module.AddLibrary("libSceSystemServiceWebBrowser", 1, "libSceSystemService");
    auto& libSceSystemServiceYouTubeAccountLinkStatus = module.AddLibrary("libSceSystemServiceYouTubeAccountLinkStatus", 1, "libSceSystemService");
    ASSERT_MSG(Libraries::Kernel::sceKernelGetCompiledSdkVersion(&g_sdk_version) == 0,
               "Failed to retrieve SDK version");

    LIB_FUNCTION(libSceAppMessaging, "alZfRdr2RP8", sceAppMessagingClearEventFlag);
    LIB_FUNCTION(libSceAppMessaging, "jKgAUl6cLy0", sceAppMessagingReceiveMsg);
    LIB_FUNCTION(libSceAppMessaging, "+zuv20FsXrA", sceAppMessagingSendMsg);
    LIB_FUNCTION(libSceAppMessaging, "HIwEvx4kf6o", sceAppMessagingSendMsgToShellCore);
    LIB_FUNCTION(libSceAppMessaging, "5ygy1IPUh5c", sceAppMessagingSendMsgToShellUI);
    LIB_FUNCTION(libSceAppMessaging, "hdoMbMFIDdE", sceAppMessagingSetEventFlag);
    LIB_FUNCTION(libSceAppMessaging, "iKNXKsUtOjY", sceAppMessagingTryGetEventFlag);
    LIB_FUNCTION(libSceAppMessaging, "ZVRXXqj1n80", sceAppMessagingTryReceiveMsg);
    LIB_FUNCTION(libSceAppMessaging, "yOiZq+9-ZMQ", Func_C8E899ABEF7F64C4);
    LIB_FUNCTION(libSceAppMessaging, "90unWbnI0qE", Func_F74BA759B9C8D2A1);
    LIB_FUNCTION(libSceLncUtil, "V350H0h35IU", sceLncUtilAcquireCpuBudgetOfExtraAudioDevices);
    LIB_FUNCTION(libSceLncUtil, "GmKMHwvxLlo", sceLncUtilAcquireCpuBudgetOfImeForBigApp);
    LIB_FUNCTION(libSceLncUtil, "mC3BKJFlbNI", sceLncUtilAcquireCpuBudgetOfInGameStore);
    LIB_FUNCTION(libSceLncUtil, "4dWfNKOT1sg", sceLncUtilActivateCdlg);
    LIB_FUNCTION(libSceLncUtil, "j72lst7BFuc", sceLncUtilAddLocalProcess);
    LIB_FUNCTION(libSceLncUtil, "u1JVDP28ycg", sceLncUtilBlockAppSuspend);
    LIB_FUNCTION(libSceLncUtil, "MxXZ-poqGNs", sceLncUtilBlockingGetEventForDaemon);
    LIB_FUNCTION(libSceLncUtil, "93MnzhkAAgk", sceLncUtilContinueApp);
    LIB_FUNCTION(libSceLncUtil, "uaqZvga3Fkg", sceLncUtilCrashSyscore);
    LIB_FUNCTION(libSceLncUtil, "4oofFQudfx0", sceLncUtilDeactivateCdlg);
    LIB_FUNCTION(libSceLncUtil, "GHUqRrCB2hM", sceLncUtilDeclareReadyForSuspend);
    LIB_FUNCTION(libSceLncUtil, "GkcNZBoiDcs", sceLncUtilDisableSuspendNotification);
    LIB_FUNCTION(libSceLncUtil, "AGnsy1zV34o", sceLncUtilEnableSuspendNotification);
    LIB_FUNCTION(libSceLncUtil, "UukL0EXLQls", sceLncUtilFinishSpecialResume);
    LIB_FUNCTION(libSceLncUtil, "vquYrvImjPg", sceLncUtilForceKillApp);
    LIB_FUNCTION(libSceLncUtil, "NS-XWAN9uoc", sceLncUtilForceKillLocalProcess);
    LIB_FUNCTION(libSceLncUtil, "i-esdF3Kz-g", sceLncUtilGetApp0DirPath);
    LIB_FUNCTION(libSceLncUtil, "vbMEQcz6O8g", sceLncUtilGetAppCategory);
    LIB_FUNCTION(libSceLncUtil, "i+1kluDITlQ", sceLncUtilGetAppFocusedAppStatus);
    LIB_FUNCTION(libSceLncUtil, "MVF+elex8Sw", sceLncUtilGetAppId);
    LIB_FUNCTION(libSceLncUtil, "Wu+zDz8VIFk", sceLncUtilGetAppIdOfBigApp);
    LIB_FUNCTION(libSceLncUtil, "ppWFdoDMMSs", sceLncUtilGetAppIdOfMiniApp);
    LIB_FUNCTION(libSceLncUtil, "oYQC9Quj6No", sceLncUtilGetAppLaunchedUser);
    LIB_FUNCTION(libSceLncUtil, "DxRki7T2E44", sceLncUtilGetAppStatus);
    LIB_FUNCTION(libSceLncUtil, "cyO5ShJxdnE", sceLncUtilGetAppStatusListForShellUIReboot);
    LIB_FUNCTION(libSceLncUtil, "g0wTG9KImzI", sceLncUtilGetAppTitleId);
    LIB_FUNCTION(libSceLncUtil, "1AQf7o8gpHc", sceLncUtilGetAppType);
    LIB_FUNCTION(libSceLncUtil, "7yXjWLWJFHU", sceLncUtilGetCdlgExec);
    LIB_FUNCTION(libSceLncUtil, "CgVdl9Sp1G0", sceLncUtilGetCoredumpState);
    LIB_FUNCTION(libSceLncUtil, "deCYc7iaC5Q", sceLncUtilGetDbgExecutablePath);
    LIB_FUNCTION(libSceLncUtil, "yUh0BIPbhVo", sceLncUtilGetEventForDaemon);
    LIB_FUNCTION(libSceLncUtil, "ZucoOmNsb7w", sceLncUtilGetEventForShellUI);
    LIB_FUNCTION(libSceLncUtil, "ojmvNKQZNUw", sceLncUtilGetGpuCrashFullDumpAppStatus);
    LIB_FUNCTION(libSceLncUtil, "wGobSSrBM4s", sceLncUtilGetLocalProcessStatusList);
    LIB_FUNCTION(libSceLncUtil, "HRXjUojlG70", sceLncUtilGetParentSocket);
    LIB_FUNCTION(libSceLncUtil, "kOd75qDlxBM", sceLncUtilGetResultKillApp);
    LIB_FUNCTION(libSceLncUtil, "LZs6hfPMnso", sceLncUtilGetResultLaunchAppByTitleId);
    LIB_FUNCTION(libSceLncUtil, "f-Q8Nd33FBc", sceLncUtilInitialize);
    LIB_FUNCTION(libSceLncUtil, "PyNH7p4LVw8", sceLncUtilIsActiveCdlg);
    LIB_FUNCTION(libSceLncUtil, "IGrJsPNL6n4", sceLncUtilIsAppLaunched);
    LIB_FUNCTION(libSceLncUtil, "teGoPWnEgd4", sceLncUtilIsAppSuspended);
    LIB_FUNCTION(libSceLncUtil, "iUsONHVCDbQ", sceLncUtilIsCpuBudgetOfExtraAudioDevicesAvailable);
    LIB_FUNCTION(libSceLncUtil, "i4tm7MB0ZK0", sceLncUtilIsPs2Emu);
    LIB_FUNCTION(libSceLncUtil, "Ry4u8KxkVY4", sceLncUtilIsShellUiFgAndGameBgCpuMode);
    LIB_FUNCTION(libSceLncUtil, "gNn+EZtm1i0", sceLncUtilKickCoredumpOnlyProcMem);
    LIB_FUNCTION(libSceLncUtil, "SZ2uH5Abws8", sceLncUtilKillApp);
    LIB_FUNCTION(libSceLncUtil, "RBlEzB--JeA", sceLncUtilKillAppWithReason);
    LIB_FUNCTION(libSceLncUtil, "IhlLdSAX+Jk", sceLncUtilKillLocalProcess);
    LIB_FUNCTION(libSceLncUtil, "+nRJUD-7qCk", sceLncUtilLaunchApp);
    LIB_FUNCTION(libSceLncUtil, "wwpRNgW81Cs", sceLncUtilLoadExec);
    LIB_FUNCTION(libSceLncUtil, "+8LJld9LIt4", sceLncUtilNotifyCoredumpRequestEnd);
    LIB_FUNCTION(libSceLncUtil, "HKZmLmGfkd4", sceLncUtilNotifyCoredumpRequestProgress);
    LIB_FUNCTION(libSceLncUtil, "-3moAnxKYkc", sceLncUtilNotifyVshReady);
    LIB_FUNCTION(libSceLncUtil, "P563r-eGAh4", sceLncUtilRaiseException);
    LIB_FUNCTION(libSceLncUtil, "CJ45DLRQOD8", sceLncUtilRaiseExceptionLocalProcess);
    LIB_FUNCTION(libSceLncUtil, "Qn5JIRI6ZNU", sceLncUtilRegisterCdlgSharedMemoryName);
    LIB_FUNCTION(libSceLncUtil, "V25-9U+YauY", sceLncUtilRegisterDaemon);
    LIB_FUNCTION(libSceLncUtil, "awS+eYVuXJA", sceLncUtilRegisterShellUI);
    LIB_FUNCTION(libSceLncUtil, "QvUYLdPhylQ", sceLncUtilReleaseCpuBudgetOfExtraAudioDevices);
    LIB_FUNCTION(libSceLncUtil, "1PQhPdyNCj8", sceLncUtilReleaseCpuBudgetOfImeForBigApp);
    LIB_FUNCTION(libSceLncUtil, "QsLhZ+8WvSM", sceLncUtilReleaseCpuBudgetOfInGameStore);
    LIB_FUNCTION(libSceLncUtil, "lD-k3hDhlqA", sceLncUtilResumeApp);
    LIB_FUNCTION(libSceLncUtil, "XaC9s-Nr2u4", sceLncUtilResumeLocalProcess);
    LIB_FUNCTION(libSceLncUtil, "v7DYuX0G5TQ", sceLncUtilSetAppFocus);
    LIB_FUNCTION(libSceLncUtil, "3mHuKF7fsd8", sceLncUtilSetCdlgExec);
    LIB_FUNCTION(libSceLncUtil, "X8gYbyLG1wk", sceLncUtilSetControllerFocus);
    LIB_FUNCTION(libSceLncUtil, "NJYAQeP3z7c", sceLncUtilSetControllerFocusPermission);
    LIB_FUNCTION(libSceLncUtil, "3+64z-ckBS8", sceLncUtilStartKillApp);
    LIB_FUNCTION(libSceLncUtil, "r07vD4SP2sc", sceLncUtilStartLaunchAppByTitleId);
    LIB_FUNCTION(libSceLncUtil, "Y8onQYjuvOU", sceLncUtilSuspendApp);
    LIB_FUNCTION(libSceLncUtil, "8vYXkdXmh-Q", sceLncUtilSuspendBackgroundApp);
    LIB_FUNCTION(libSceLncUtil, "rd+-SzL202E", sceLncUtilSuspendLocalProcess);
    LIB_FUNCTION(libSceLncUtil, "Kt1k5aBzrcE", sceLncUtilSystemSuspend);
    LIB_FUNCTION(libSceLncUtil, "cCod+B3EdhI", sceLncUtilTerminate);
    LIB_FUNCTION(libSceLncUtil, "msW-hp1U0zo", sceLncUtilTryBlockAppSuspend);
    LIB_FUNCTION(libSceLncUtil, "iRZduYIV1hs", sceLncUtilUnblockAppSuspend);
    LIB_FUNCTION(libSceLncUtil, "aVRNp1nOOKY", sceLncUtilUnregisterCdlgSharedMemoryName);
    LIB_FUNCTION(libSceLncUtil, "BnMaW5wfnlQ", sceLncUtilUnregisterDaemon);
    LIB_FUNCTION(libSceLncUtil, "cqui4JUJtbY", sceLncUtilUnregisterShellUI);
    LIB_FUNCTION(libSceSystemServiceActivateHevcSoft, "f-WtMqIKo20", sceSystemServiceActivateHevcSoft);
    LIB_FUNCTION(libSceSystemServiceActivateHevcSoft, "s6ucQ90BW3g", sceSystemServiceActivateHevcSoftAbort);
    LIB_FUNCTION(libSceSystemServiceActivateHevcSoft, "MyDvxh8+ckI", sceSystemServiceActivateHevcSoftGetStatus);
    LIB_FUNCTION(libSceSystemServiceActivateHevcSoft, "ytMU6x1nlmU", sceSystemServiceActivateHevcSoftInit);
    LIB_FUNCTION(libSceSystemServiceActivateHevcSoft, "djVe06YjzkI", sceSystemServiceActivateHevcSoftIsActivated);
    LIB_FUNCTION(libSceSystemServiceActivateHevcSoft, "PNO2xlDVdzg", sceSystemServiceActivateHevcSoftStart);
    LIB_FUNCTION(libSceSystemServiceActivateHevcSoft, "P-awBIrXrTQ", sceSystemServiceActivateHevcSoftTerm);
    LIB_FUNCTION(libSceShellCoreUtil, "5SfMtsW8h7A", sceShellCoreUtilAccessibilityZoomLock);
    LIB_FUNCTION(libSceShellCoreUtil, "Uku2JpZmoqc", sceShellCoreUtilAccessibilityZoomUnlock);
    LIB_FUNCTION(libSceShellCoreUtil, "qVBNhnqUz-4", sceShellCoreUtilAcquireBgmCpuBudget);
    LIB_FUNCTION(libSceShellCoreUtil, "TfVHoRVX2HM", sceShellCoreUtilAcquireRemotePlayCpuBudget);
    LIB_FUNCTION(libSceShellCoreUtil, "fBuukeGZ2FE", sceShellCoreUtilAcquireSharePlayCpuBudget);
    LIB_FUNCTION(libSceShellCoreUtil, "mpkohyVqCRM", sceShellCoreUtilActivateAbort);
    LIB_FUNCTION(libSceShellCoreUtil, "fkcM5YcqjV8", sceShellCoreUtilActivateGetStatus);
    LIB_FUNCTION(libSceShellCoreUtil, "x5hqKRKziYU", sceShellCoreUtilActivateInit);
    LIB_FUNCTION(libSceShellCoreUtil, "jktCMQNgyFc", sceShellCoreUtilActivateIsActivated);
    LIB_FUNCTION(libSceShellCoreUtil, "xIMClZZz50k", sceShellCoreUtilActivateRecordActivation);
    LIB_FUNCTION(libSceShellCoreUtil, "MRVnLsn-GRI", sceShellCoreUtilActivateStart);
    LIB_FUNCTION(libSceShellCoreUtil, "CZrOHqt6oCY", sceShellCoreUtilActivateStartAsync);
    LIB_FUNCTION(libSceShellCoreUtil, "ibXh+Mc4wbs", sceShellCoreUtilActivateTerm);
    LIB_FUNCTION(libSceShellCoreUtil, "wtNEh1E9ALA", sceShellCoreUtilChangeRunLevel);
    LIB_FUNCTION(libSceShellCoreUtil, "v81dfnaMfUY", sceShellCoreUtilChangeToStaffModeForIDU);
    LIB_FUNCTION(libSceShellCoreUtil, "9VDzY7m1NN8", sceShellCoreUtilCheckerAbort);
    LIB_FUNCTION(libSceShellCoreUtil, "AgYSGAQGtXs", sceShellCoreUtilCleanupCrashReport);
    LIB_FUNCTION(libSceShellCoreUtil, "l5bdg4tUTGc", sceShellCoreUtilClearAppData);
    LIB_FUNCTION(libSceShellCoreUtil, "RnY2HTwqz3A", sceShellCoreUtilClearPsnAccountInfo);
    LIB_FUNCTION(libSceShellCoreUtil, "SYSL4KtzcAU", sceShellCoreUtilCrashReportRequestCancel);
    LIB_FUNCTION(libSceShellCoreUtil, "KTCPKqvFTok", sceShellCoreUtilDeclareBeginOfExternalStorageAppMove);
    LIB_FUNCTION(libSceShellCoreUtil, "F20xA1NsG9s", sceShellCoreUtilDeclareEndOfExternalStorageAppMove);
    LIB_FUNCTION(libSceShellCoreUtil, "XlcBqhyaJyI", sceShellCoreUtilDeleteDiscInstalledTitleWorkaroundFile);
    LIB_FUNCTION(libSceShellCoreUtil, "yO7OIU45UnQ", sceShellCoreUtilDeleteDownloadedHidConfigFile);
    LIB_FUNCTION(libSceShellCoreUtil, "4SgLbJPUxNw", sceShellCoreUtilDeleteDownloadedNetEvConfigFile);
    LIB_FUNCTION(libSceShellCoreUtil, "ctTYL9lomv8", sceShellCoreUtilDeleteDownloadedTitleWorkaroundFile);
    LIB_FUNCTION(libSceShellCoreUtil, "gYXxtLzFU8Y", sceShellCoreUtilDeleteSmrHddDummyData);
    LIB_FUNCTION(libSceShellCoreUtil, "0QN4BUnzF14", sceShellCoreUtilDoFsck);
    LIB_FUNCTION(libSceShellCoreUtil, "WN1v3xYoGDw", sceShellCoreUtilDownloadHidConfigFileFromServer);
    LIB_FUNCTION(libSceShellCoreUtil, "A3wbbLmrQV4", sceShellCoreUtilDownloadNetEvConfigFileFromServer);
    LIB_FUNCTION(libSceShellCoreUtil, "5YNnX5Pfquo", sceShellCoreUtilDownloadTitleWorkaroundFileFromServer);
    LIB_FUNCTION(libSceShellCoreUtil, "9plZCCRm9x4", sceShellCoreUtilEnterPowerLockSection);
    LIB_FUNCTION(libSceShellCoreUtil, "SOmyRqRpKIM", sceShellCoreUtilExecuteCrashReport);
    LIB_FUNCTION(libSceShellCoreUtil, "+jVaKSG0nHk", sceShellCoreUtilExfatFormatExternalHdd);
    LIB_FUNCTION(libSceShellCoreUtil, "0g6-uh4JTP8", sceShellCoreUtilExitMiniApp);
    LIB_FUNCTION(libSceShellCoreUtil, "dtx5tcGFVII", sceShellCoreUtilExitMiniAppWithValue);
    LIB_FUNCTION(libSceShellCoreUtil, "F-g-G0oJegs", sceShellCoreUtilFillUpSpaceOnSmrHdd);
    LIB_FUNCTION(libSceShellCoreUtil, "UG9I-iHI-ME", sceShellCoreUtilFormatExternalHdd);
    LIB_FUNCTION(libSceShellCoreUtil, "LlFmfrkpjW0", sceShellCoreUtilFormatHddForRestore);
    LIB_FUNCTION(libSceShellCoreUtil, "FmjFl9Nvwcw", sceShellCoreUtilFreeUpSpaceOnSmrHdd);
    LIB_FUNCTION(libSceShellCoreUtil, "WISL-JH-6Ic", sceShellCoreUtilGetAppData);
    LIB_FUNCTION(libSceShellCoreUtil, "XGxXS135WR8", sceShellCoreUtilGetAppEnableTTS);
    LIB_FUNCTION(libSceShellCoreUtil, "V9b3HfN19vM", sceShellCoreUtilGetAppEnterButtonAssign);
    LIB_FUNCTION(libSceShellCoreUtil, "u474-bA7ul0", sceShellCoreUtilGetAppLaunchedParamInt);
    LIB_FUNCTION(libSceShellCoreUtil, "kyFOaxSaP0A", sceShellCoreUtilGetAppLaunchedParamIntByBudgetType);
    LIB_FUNCTION(libSceShellCoreUtil, "f5Z7FIeoHdw", sceShellCoreUtilGetAppLaunchedParamString);
    LIB_FUNCTION(libSceShellCoreUtil, "dZ3RfDzgmCY", sceShellCoreUtilGetAppLaunchedParamStringByBudgetType);
    LIB_FUNCTION(libSceShellCoreUtil, "ZIKGk+35UDU", sceShellCoreUtilGetAppLaunchTypeInfo);
    LIB_FUNCTION(libSceShellCoreUtil, "5gIVIzipgsw", sceShellCoreUtilGetAutoPowerDownRemainingSeconds);
    LIB_FUNCTION(libSceShellCoreUtil, "lAvSrKAjxCA", sceShellCoreUtilGetBasicProductShape);
    LIB_FUNCTION(libSceShellCoreUtil, "EwfSRaPlCE4", sceShellCoreUtilGetCheckerString);
    LIB_FUNCTION(libSceShellCoreUtil, "gAyT42nwElM", sceShellCoreUtilGetCheckerStringEx);
    LIB_FUNCTION(libSceShellCoreUtil, "Mg3P1Z4Xavs", sceShellCoreUtilGetCloudClientStatus);
    LIB_FUNCTION(libSceShellCoreUtil, "FcAheKO8u7c", sceShellCoreUtilGetCrashReportCoreFileSetSize);
    LIB_FUNCTION(libSceShellCoreUtil, "jCJ+gks483A", sceShellCoreUtilGetCrashReportFilterInfoStart);
    LIB_FUNCTION(libSceShellCoreUtil, "-ROAAenn4Xg", sceShellCoreUtilGetCrashReportInfoForBoot);
    LIB_FUNCTION(libSceShellCoreUtil, "V9LadIvu5Ko", sceShellCoreUtilGetCrashReportInfoForBootStart);
    LIB_FUNCTION(libSceShellCoreUtil, "J5OPALFNdFE", sceShellCoreUtilGetCrashReportInfoStart);
    LIB_FUNCTION(libSceShellCoreUtil, "368es-zmQuc", sceShellCoreutilGetCrashReportProcessInformation);
    LIB_FUNCTION(libSceShellCoreUtil, "NTttBlD2Xbk", sceShellCoreUtilGetCrashReportResult);
    LIB_FUNCTION(libSceShellCoreUtil, "4YQ-w9Xwn7s", sceShellCoreUtilGetCrashReportStatus);
    LIB_FUNCTION(libSceShellCoreUtil, "L6R0jU7yTTQ", sceShellCoreUtilGetCrashReportUploadStatus);
    LIB_FUNCTION(libSceShellCoreUtil, "oINHTqU1qvY", sceShellCoreUtilGetDeviceIndexBehavior);
    LIB_FUNCTION(libSceShellCoreUtil, "vPxKoc5MyxQ", sceShellCoreUtilGetDeviceIndexBehaviorWithTimeout);
    LIB_FUNCTION(libSceShellCoreUtil, "rkV5b-p490g", sceShellCoreUtilGetEffectiveTotalSizeOfUserPartition);
    LIB_FUNCTION(libSceShellCoreUtil, "guf+xcMoCas", sceShellCoreUtilGetFreeSizeOfAvContentsTmp);
    LIB_FUNCTION(libSceShellCoreUtil, "ZbY5LxmH6uA", sceShellCoreUtilGetFreeSizeOfUserPartition);
    LIB_FUNCTION(libSceShellCoreUtil, "1qbUFXlBXFw", sceShellCoreUtilGetFsckProgress);
    LIB_FUNCTION(libSceShellCoreUtil, "-g0pBZ2JdAc", sceShellCoreUtilGetGameLiveStreamingStatus);
    LIB_FUNCTION(libSceShellCoreUtil, "g8T4x0GD9Wo", sceShellCoreUtilGetGnmCompositorOnScreenProfilerFlag);
    LIB_FUNCTION(libSceShellCoreUtil, "beQ90Sx6c8g", sceShellCoreUtilGetGpuLoadEmulationMode);
    LIB_FUNCTION(libSceShellCoreUtil, "ns8HVzVqaNo", sceShellCoreUtilGetGpuLoadEmulationModeByAppId);
    LIB_FUNCTION(libSceShellCoreUtil, "kn3vBOTg-ok", sceShellCoreUtilGetHidConfigFileInfoString);
    LIB_FUNCTION(libSceShellCoreUtil, "97L0D3+iBDE", sceShellCoreUtilGetHidConfigFileString);
    LIB_FUNCTION(libSceShellCoreUtil, "NZWLG-imDlU", sceShellCoreUtilGetHidConfigName);
    LIB_FUNCTION(libSceShellCoreUtil, "RM1Xb5Hcq4w", sceShellCoreUtilGetHidConfigNum);
    LIB_FUNCTION(libSceShellCoreUtil, "93trbeNjx7c", sceShellCoreUtilGetIDUMode);
    LIB_FUNCTION(libSceShellCoreUtil, "Ac3I81u9ky4", sceShellCoreUtilGetImposeMenuFlagForPs2Emu);
    LIB_FUNCTION(libSceShellCoreUtil, "39lewWn5+G0", sceShellCoreUtilGetManifestFileStatus);
    LIB_FUNCTION(libSceShellCoreUtil, "kuErIHXWIpc", sceShellCoreUtilGetNeedSizeOfAppContent);
    LIB_FUNCTION(libSceShellCoreUtil, "wFvgq-KXT0Q", sceShellCoreUtilGetNetEvConfigFileInfoString);
    LIB_FUNCTION(libSceShellCoreUtil, "m5OsHQx9Ni4", sceShellCoreUtilGetOptimizationStatus);
    LIB_FUNCTION(libSceShellCoreUtil, "qEUJBsB7yMk", sceShellCoreUtilGetOutOfVrPlayZoneWarning);
    LIB_FUNCTION(libSceShellCoreUtil, "lgbdvT36kTE", sceShellCoreUtilGetPapcGamePcl);
    LIB_FUNCTION(libSceShellCoreUtil, "bTmtBchzFps", sceShellCoreUtilGetPbtcUserInfoList);
    LIB_FUNCTION(libSceShellCoreUtil, "lXlP+jhO8QI", sceShellCoreUtilGetPlatformPrivacyDefinitionEventData);
    LIB_FUNCTION(libSceShellCoreUtil, "CKTyfq2tb7k", sceShellCoreUtilGetPlatformPrivacySetting);
    LIB_FUNCTION(libSceShellCoreUtil, "VxWJ7DUrEIQ", sceShellCoreUtilGetProgressOfFormatExternalHdd);
    LIB_FUNCTION(libSceShellCoreUtil, "3M1tCF9VfoE", sceShellCoreUtilGetProgressOfFsck);
    LIB_FUNCTION(libSceShellCoreUtil, "x6STXhIEG0M", sceShellCoreUtilGetPsnAccountInfo);
    LIB_FUNCTION(libSceShellCoreUtil, "1G3xnMBZpYI", sceShellCoreUtilGetPsStoreIconLayout);
    LIB_FUNCTION(libSceShellCoreUtil, "zS6ZPLgQJcA", sceShellCoreUtilGetPsStoreIconState);
    LIB_FUNCTION(libSceShellCoreUtil, "9coQ7gTfwhA", sceShellCoreUtilGetRegion);
    LIB_FUNCTION(libSceShellCoreUtil, "ai7LcBcf6Rs", sceShellCoreUtilGetRemotePlayStatus);
    LIB_FUNCTION(libSceShellCoreUtil, "HeZzL2xbRJY", sceShellCoreUtilGetRunLevel);
    LIB_FUNCTION(libSceShellCoreUtil, "L5mESo+Iq+k", sceShellCoreUtilGetSharePlayStatus);
    LIB_FUNCTION(libSceShellCoreUtil, "hQClZK9mdkk", sceShellCoreUtilGetShellUIVMStats);
    LIB_FUNCTION(libSceShellCoreUtil, "fRurGDbUulc", sceShellCoreUtilGetSmrHddInfoString);
    LIB_FUNCTION(libSceShellCoreUtil, "nG+HNBwQ4sw", sceShellCoreUtilGetSocialScreenStatus);
    LIB_FUNCTION(libSceShellCoreUtil, "WH6O4hriE-0", sceShellCoreUtilGetSplashScreenState);
    LIB_FUNCTION(libSceShellCoreUtil, "PPQxiE4lbyY", sceShellCoreUtilGetSupportSiteURL);
    LIB_FUNCTION(libSceShellCoreUtil, "9i+R1rj6Trk", sceShellCoreUtilGetSuspendConfirmationDialogFlag);
    LIB_FUNCTION(libSceShellCoreUtil, "WKxOVIkISxA", sceShellCoreUtilGetSystemBGState);
    LIB_FUNCTION(libSceShellCoreUtil, "W5HtGRCZ1iE", sceShellCoreUtilGetSystemBGWaveColor);
    LIB_FUNCTION(libSceShellCoreUtil, "D-6S9JHI6A0", sceShellCoreUtilGetSystemBGWaveState);
    LIB_FUNCTION(libSceShellCoreUtil, "ZGbkd2hWhJU", sceShellCoreUtilGetTitleWorkaroundFileInfoString);
    LIB_FUNCTION(libSceShellCoreUtil, "vq8ubGb2XjQ", sceShellCoreUtilGetTitleWorkaroundFileString);
    LIB_FUNCTION(libSceShellCoreUtil, "fORZmlh1TQo", sceShellCoreUtilGetUIStatus);
    LIB_FUNCTION(libSceShellCoreUtil, "E4I7uCoWbkM", sceShellCoreUtilGetUserFocus);
    LIB_FUNCTION(libSceShellCoreUtil, "plK52OfeEIc", sceShellCoreUtilGetUserIdOfMorpheusUser);
    LIB_FUNCTION(libSceShellCoreUtil, "VbEHW7RrJ+w", sceShellCoreUtilGetVersionNumberOfCameraCalibrationData);
    LIB_FUNCTION(libSceShellCoreUtil, "0y01ndm0BA8", sceShellCoreUtilGoBackToKratosCurrentSessionGame);
    LIB_FUNCTION(libSceShellCoreUtil, "oh68H-4hEAE", sceShellCoreUtilHideBlocksFromUser);
    LIB_FUNCTION(libSceShellCoreUtil, "DviyPC-JJ1k", sceShellCoreUtilIncrementVersionNumberOfCameraCalibrationData);
    LIB_FUNCTION(libSceShellCoreUtil, "2b-b5AouLv4", sceShellCoreUtilIsAccessibilityZoomLocked);
    LIB_FUNCTION(libSceShellCoreUtil, "soq7GTbVMkw", sceShellCoreUtilIsBgmCpuBudgetAcquired);
    LIB_FUNCTION(libSceShellCoreUtil, "vYHJtZyhhEI", sceShellCoreUtilIsBgmCpuBudgetAvailable);
    LIB_FUNCTION(libSceShellCoreUtil, "-Lpr5gHkHkc", sceShellCoreUtilIsBgmPlaying);
    LIB_FUNCTION(libSceShellCoreUtil, "mpeGML7ulA8", sceShellCoreUtilIsExternalStorageAppMoveInProgress);
    LIB_FUNCTION(libSceShellCoreUtil, "PGsAGnnRstY", sceShellCoreUtilIsEyeToEyeDistanceAdjusted);
    LIB_FUNCTION(libSceShellCoreUtil, "KyQY2KfMxKw", sceShellCoreUtilIsGameLiveStreamingOnAir);
    LIB_FUNCTION(libSceShellCoreUtil, "izo3BrmWZDM", sceShellCoreUtilIsImposeScreenOverlaid);
    LIB_FUNCTION(libSceShellCoreUtil, "wCbG33VsbqQ", sceShellCoreUtilIsInSystemSuspendBlackList);
    LIB_FUNCTION(libSceShellCoreUtil, "mTZxVC3pebc", sceShellCoreUtilIsInternalKratosUser);
    LIB_FUNCTION(libSceShellCoreUtil, "44PCVgTBBCw", sceShellCoreUtilIsKilledOrSuspendedByLogout);
    LIB_FUNCTION(libSceShellCoreUtil, "KH0InA0uStg", sceShellCoreUtilIsNeededCrashReport);
    LIB_FUNCTION(libSceShellCoreUtil, "3JNHzrEDnrk", sceShellCoreUtilIsPowerSaveAlertRequested);
    LIB_FUNCTION(libSceShellCoreUtil, "CWcxjT6X+1c", sceShellCoreUtilIsRemotePlayCpuBudgetAcquired);
    LIB_FUNCTION(libSceShellCoreUtil, "WIEUJ61AwvU", sceShellCoreUtilIsScreenSaverOn);
    LIB_FUNCTION(libSceShellCoreUtil, "gWMlFq4N9Lw", sceShellCoreUtilIsSharePlayCpuBudgetAcquired);
    LIB_FUNCTION(libSceShellCoreUtil, "GEZ9sIz3wuM", sceShellCoreUtilIsShowCrashReport);
    LIB_FUNCTION(libSceShellCoreUtil, "vzWoetyaUuA", sceShellCoreUtilIsTemperatureDanger);
    LIB_FUNCTION(libSceShellCoreUtil, "4dsNPwVODKM", sceShellCoreUtilIsTitleWorkaroundEnabled);
    LIB_FUNCTION(libSceShellCoreUtil, "IHHSdVBTwBc", sceShellCoreUtilIsUsbMassStorageMounted);
    LIB_FUNCTION(libSceShellCoreUtil, "GYUk4t27Myw", sceShellCoreUtilLaunchByUri);
    LIB_FUNCTION(libSceShellCoreUtil, "nENvUAsAKdY", sceShellCoreUtilLeavePowerLockSection);
    LIB_FUNCTION(libSceShellCoreUtil, "2rOYe6lVCVQ", sceShellCoreUtilLog);
    LIB_FUNCTION(libSceShellCoreUtil, "-Sp1aaqI1SQ", sceShellCoreUtilMakeManifestFile);
    LIB_FUNCTION(libSceShellCoreUtil, "aCkM+OaGv3g", sceShellCoreUtilMountAppRight);
    LIB_FUNCTION(libSceShellCoreUtil, "juqlPZWkJGc", sceShellCoreUtilMountDownloadDataForShellUI);
    LIB_FUNCTION(libSceShellCoreUtil, "qNe8uNe3EpQ", sceShellCoreUtilMountHddForBackup);
    LIB_FUNCTION(libSceShellCoreUtil, "bRCLw49N4hE", sceShellCoreUtilMountHddForRestore);
    LIB_FUNCTION(libSceShellCoreUtil, "1e7CmFlJveU", sceShellCoreUtilNavigateToAnotherApp);
    LIB_FUNCTION(libSceShellCoreUtil, "n9xRQPtUP0g", sceShellCoreUtilNavigateToGoHome);
    LIB_FUNCTION(libSceShellCoreUtil, "Mi9-CweviUo", sceShellCoreUtilNavigateToLaunchedApp);
    LIB_FUNCTION(libSceShellCoreUtil, "V-5cjs+9kI0", sceShellCoreUtilNotificationCancelForIDU);
    LIB_FUNCTION(libSceShellCoreUtil, "VQRWOxYGays", sceShellCoreUtilNotificationRequestedForIDU);
    LIB_FUNCTION(libSceShellCoreUtil, "roUQwCYYegE", sceShellCoreUtilNotifyBgmCoreTermination);
    LIB_FUNCTION(libSceShellCoreUtil, "4CzZUVleMcE", sceShellCoreUtilNotifyFarsightUIDone);
    LIB_FUNCTION(libSceShellCoreUtil, "awBTm0vNaos", sceShellCoreUtilNotifyFsReadError);
    LIB_FUNCTION(libSceShellCoreUtil, "dk-PIxWMp8k", sceShellCoreUtilNotifyPsnAccountInfoReceived);
    LIB_FUNCTION(libSceShellCoreUtil, "IldAc7Eq5-c", sceShellCoreUtilNotifyYouTubeAccountLinkStatusChanged);
    LIB_FUNCTION(libSceShellCoreUtil, "Tgs5zOUfQSc", sceShellCoreUtilPfAuthClientConsoleTokenClearCache);
    LIB_FUNCTION(libSceShellCoreUtil, "pb2XPMV5beI", sceShellCoreUtilPostActivityForPsNow);
    LIB_FUNCTION(libSceShellCoreUtil, "-hrMXdpZuDU", sceShellCoreUtilPostErrorLog);
    LIB_FUNCTION(libSceShellCoreUtil, "fCeSFo0IM-w", sceShellCoreUtilPostLaunchConfirmResult);
    LIB_FUNCTION(libSceShellCoreUtil, "cZCJTMamDOE", sceShellCoreUtilPostPsmEventToShellUI);
    LIB_FUNCTION(libSceShellCoreUtil, "PGHjjtZxKvs", sceShellCoreUtilPreNotifyOfGameLiveStreaming);
    LIB_FUNCTION(libSceShellCoreUtil, "K-QFvDXYSbg", sceShellCoreUtilPreNotifyOfRemotePlay);
    LIB_FUNCTION(libSceShellCoreUtil, "HBA-tCWUXP8", sceShellCoreUtilPreNotifyOfSharePlay);
    LIB_FUNCTION(libSceShellCoreUtil, "EFhM9SF2aSQ", sceShellCoreUtilReleaseBgmCpuBudget);
    LIB_FUNCTION(libSceShellCoreUtil, "cfJZThTSxQ0", sceShellCoreUtilReleaseRemotePlayCpuBudget);
    LIB_FUNCTION(libSceShellCoreUtil, "jKnwOdgck5g", sceShellCoreUtilReleaseSharePlayCpuBudget);
    LIB_FUNCTION(libSceShellCoreUtil, "yO-ekZ5toaQ", sceShellCoreUtilReportSessionErrorToGaikaiController);
    LIB_FUNCTION(libSceShellCoreUtil, "lF96Sr8Jf0s", sceShellCoreUtilReportUnexpectedFatalErrorToSystemTelemetry);
    LIB_FUNCTION(libSceShellCoreUtil, "-yYPJb0ejO8", sceShellCoreUtilRequestCameraCalibration);
    LIB_FUNCTION(libSceShellCoreUtil, "8+CmlQdq7u8", sceShellCoreUtilRequestEjectDevice);
    LIB_FUNCTION(libSceShellCoreUtil, "+2paAsKqXOQ", sceShellCoreUtilRequestRebootApp);
    LIB_FUNCTION(libSceShellCoreUtil, "7JgSJnaByIs", sceShellCoreUtilRequestShutdown);
    LIB_FUNCTION(libSceShellCoreUtil, "IzQN+F5q3wg", sceShellCoreUtilResetAutoPowerDownTimer);
    LIB_FUNCTION(libSceShellCoreUtil, "7yUQmZWoqVg", sceShellCoreUtilResetBgdcConfig);
    LIB_FUNCTION(libSceShellCoreUtil, "xKSgaSVX1io", sceShellCoreUtilSetAppData);
    LIB_FUNCTION(libSceShellCoreUtil, "dS1+1D1LRHs", sceShellCoreUtilSetBgmProhibition);
    LIB_FUNCTION(libSceShellCoreUtil, "l96YlUEtMPk", sceShellCoreUtilSetDeviceIndexBehavior);
    LIB_FUNCTION(libSceShellCoreUtil, "bC8vo608P2E", sceShellCoreUtilSetGameLiveStreamingOnAirFlag);
    LIB_FUNCTION(libSceShellCoreUtil, "K33+EwitWlo", sceShellCoreUtilSetGameLiveStreamingStatus);
    LIB_FUNCTION(libSceShellCoreUtil, "m65uKv7IAkI", sceShellCoreUtilSetGnmCompositorOnScreenProfilerFlag);
    LIB_FUNCTION(libSceShellCoreUtil, "MeboioVomns", sceShellCoreUtilSetGpuLoadEmulationMode);
    LIB_FUNCTION(libSceShellCoreUtil, "zd4oVXWGD2Y", sceShellCoreUtilSetGpuLoadEmulationModeByAppId);
    LIB_FUNCTION(libSceShellCoreUtil, "4Pd0g-lGEM0", sceShellCoreUtilSetIDUMode);
    LIB_FUNCTION(libSceShellCoreUtil, "TJp3kdSGsIw", sceShellCoreUtilSetImposeStatusFlag);
    LIB_FUNCTION(libSceShellCoreUtil, "qtjjorW1V94", sceShellCoreUtilSetPsStoreIconLayout);
    LIB_FUNCTION(libSceShellCoreUtil, "g787tMBA1TE", sceShellCoreUtilSetPsStoreIconState);
    LIB_FUNCTION(libSceShellCoreUtil, "jqj5vbglbZU", sceShellCoreUtilSetRemotePlayStatus);
    LIB_FUNCTION(libSceShellCoreUtil, "l22TAIbbtFw", sceShellCoreUtilSetSharePlayStatus);
    LIB_FUNCTION(libSceShellCoreUtil, "IWSCO20RwIY", sceShellCoreUtilSetSkipUpdateCheck);
    LIB_FUNCTION(libSceShellCoreUtil, "nA5rRwLrgIU", sceShellCoreUtilSetSocialScreenStatus);
    LIB_FUNCTION(libSceShellCoreUtil, "2Pms7iCE-Fo", sceShellCoreUtilSetSplashScreenState);
    LIB_FUNCTION(libSceShellCoreUtil, "kfyuElAEnis", sceShellCoreUtilSetSystemBGState);
    LIB_FUNCTION(libSceShellCoreUtil, "Ujz25JX-jPM", sceShellCoreUtilSetSystemBGWaveColor);
    LIB_FUNCTION(libSceShellCoreUtil, "GB19cfR-Tis", sceShellCoreUtilSetSystemBGWaveState);
    LIB_FUNCTION(libSceShellCoreUtil, "atiUTsTFJ3k", sceShellCoreUtilSetUIStatus);
    LIB_FUNCTION(libSceShellCoreUtil, "-9djWj1NU4E", sceShellCoreUtilSetUserFocus);
    LIB_FUNCTION(libSceShellCoreUtil, "lW+8pdTQMmg", sceShellCoreUtilShowCriticalErrorDialog);
    LIB_FUNCTION(libSceShellCoreUtil, "0ptZiu0jBJs", sceShellCoreUtilShowErrorDialog);
    LIB_FUNCTION(libSceShellCoreUtil, "chZFHnGa9x4", sceShellCoreUtilShowErrorDialogWithFormatArgs);
    LIB_FUNCTION(libSceShellCoreUtil, "yxiUUPJoyYI", sceShellCoreUtilShowErrorDialogWithParam);
    LIB_FUNCTION(libSceShellCoreUtil, "GjOxjIVZA1Y", sceShellCoreUtilShowPsUnderLockIndicator);
    LIB_FUNCTION(libSceShellCoreUtil, "R013D1VIETQ", sceShellCoreUtilSignalUserInput);
    LIB_FUNCTION(libSceShellCoreUtil, "nu542EmGFD4", sceShellCoreUtilStartOptimization);
    LIB_FUNCTION(libSceShellCoreUtil, "HhBo--ix7Lg", sceShellCoreUtilStartPsNowGame);
    LIB_FUNCTION(libSceShellCoreUtil, "kozqEeuRwrk", sceShellCoreUtilStopOptimization);
    LIB_FUNCTION(libSceShellCoreUtil, "9dvVBukqOsw", sceShellCoreUtilStopPsNowGame);
    LIB_FUNCTION(libSceShellCoreUtil, "dbwyzALlKOQ", sceShellCoreUtilTestBusTransferSpeed);
    LIB_FUNCTION(libSceShellCoreUtil, "DWVv0MlE1sw", sceShellCoreUtilTickHeartBeat);
    LIB_FUNCTION(libSceShellCoreUtil, "VxRZE4CZQw8", sceShellCoreUtilTriggerPapcRecalculation);
    LIB_FUNCTION(libSceShellCoreUtil, "CSl1MAdUbYs", sceShellCoreUtilTriggerPapcUpdate);
    LIB_FUNCTION(libSceShellCoreUtil, "lcp9E77DAB4", sceShellCoreUtilTurnOffScreenSaver);
    LIB_FUNCTION(libSceShellCoreUtil, "T9xeifEUF3w", sceShellCoreUtilUnmountAppRight);
    LIB_FUNCTION(libSceShellCoreUtil, "qqL5VYwFLgo", sceShellCoreUtilUnmountDownloadDataForShellUI);
    LIB_FUNCTION(libSceShellCoreUtil, "YvCj4cb1-jU", sceShellCoreUtilUnmountHddForBackup);
    LIB_FUNCTION(libSceShellCoreUtil, "oeyHRt5PP+Q", sceShellCoreUtilUnmountHddForRestore);
    LIB_FUNCTION(libSceShellCoreUtil, "JTctYix8NXU", sceShellCoreUtilWriteSmrHddDummyData);
    LIB_FUNCTION(libSceShellCoreUtil, "Hlylpx+n8Cg", Func_1E5CA5A71FA7F028);
    LIB_FUNCTION(libSceShellCoreUtil, "bUNkT3XDg0Y", Func_6D43644F75C38346);
    LIB_FUNCTION(libSceShellCoreUtil, "c5+4Scso9EU", Func_739FB849CB28F445);
    LIB_FUNCTION(libSceShellCoreUtil, "sgYo-zXHQRE", Func_B20628FF35C74111);
    LIB_FUNCTION(libSceSystemService_jvm, "jPKapVQLX70", sceSystemServiceAddLocalProcessForJvm);
    LIB_FUNCTION(libSceSystemService_jvm, "zqjkZ5VKFSg", sceSystemServiceGetParentSocketForJvm);
    LIB_FUNCTION(libSceSystemService_jvm, "2TJ5KzC73gY", sceSystemServiceKillLocalProcessForJvm);
    LIB_FUNCTION(libSceSystemService, "0z7srulNt7U", sceSystemServiceAcquireFb0);
    LIB_FUNCTION(libSceSystemService, "0cl8SuwosPQ", sceSystemServiceAddLocalProcess);
    LIB_FUNCTION(libSceSystemService, "cltshBrDLC0", sceSystemServiceAddLocalProcessForPsmKit);
    LIB_FUNCTION(libSceSystemService, "FI+VqGdttvI", sceSystemServiceChangeAcpClock);
    LIB_FUNCTION(libSceSystemService, "ec72vt3WEQo", sceSystemServiceChangeCpuClock);
    LIB_FUNCTION(libSceSystemService, "Z5RgV4Chwxg", sceSystemServiceChangeGpuClock);
    LIB_FUNCTION(libSceSystemService, "LFo00RWzqRU", sceSystemServiceChangeMemoryClock);
    LIB_FUNCTION(libSceSystemService, "MyBXslDE+2o", sceSystemServiceChangeMemoryClockToBaseMode);
    LIB_FUNCTION(libSceSystemService, "qv+X8gozqF4", sceSystemServiceChangeMemoryClockToDefault);
    LIB_FUNCTION(libSceSystemService, "fOsE5pTieqY", sceSystemServiceChangeMemoryClockToMultiMediaMode);
    LIB_FUNCTION(libSceSystemService, "5MLppFJZyX4", sceSystemServiceChangeNumberOfGpuCu);
    LIB_FUNCTION(libSceSystemService, "lgTlIAEJ33M", sceSystemServiceChangeSamuClock);
    LIB_FUNCTION(libSceSystemService, "BQUi7AW+2tQ", sceSystemServiceChangeUvdClock);
    LIB_FUNCTION(libSceSystemService, "fzguXBQzNvI", sceSystemServiceChangeVceClock);
    LIB_FUNCTION(libSceSystemService, "x1UB9bwDSOw", sceSystemServiceDisableMusicPlayer);
    LIB_FUNCTION(libSceSystemService, "Mr1IgQaRff0", sceSystemServiceDisablePersonalEyeToEyeDistanceSetting);
    LIB_FUNCTION(libSceSystemService, "PQ+SjXAg3EM", sceSystemServiceDisableSuspendConfirmationDialog);
    LIB_FUNCTION(libSceSystemService, "O3irWUQ2s-g", sceSystemServiceEnablePersonalEyeToEyeDistanceSetting);
    LIB_FUNCTION(libSceSystemService, "Rn32O5PDlmo", sceSystemServiceEnableSuspendConfirmationDialog);
    LIB_FUNCTION(libSceSystemService, "xjE7xLfrLUk", sceSystemServiceGetAppFocusedAppStatus);
    LIB_FUNCTION(libSceSystemService, "f4oDTxAJCHE", sceSystemServiceGetAppIdOfBigApp);
    LIB_FUNCTION(libSceSystemService, "BBSmGrxok5o", sceSystemServiceGetAppIdOfMiniApp);
    LIB_FUNCTION(libSceSystemService, "t5ShV0jWEFE", sceSystemServiceGetAppStatus);
    LIB_FUNCTION(libSceSystemService, "YLbhAXS20C0", sceSystemServiceGetAppType);
    LIB_FUNCTION(libSceSystemService, "1n37q1Bvc5Y", sceSystemServiceGetDisplaySafeAreaInfo);
    LIB_FUNCTION(libSceSystemService, "JFg3az5ITN4", sceSystemServiceGetEventForDaemon);
    LIB_FUNCTION(libSceSystemService, "4imyVMxX5-8", sceSystemServiceGetGpuLoadEmulationMode);
    LIB_FUNCTION(libSceSystemService, "mPpPxv5CZt4", sceSystemServiceGetHdrToneMapLuminance);
    LIB_FUNCTION(libSceSystemService, "ZNIuJjqdtgI", sceSystemServiceGetLocalProcessStatusList);
    LIB_FUNCTION(libSceSystemService, "UMIlrOlGNQU", sceSystemServiceGetParentSocket);
    LIB_FUNCTION(libSceSystemService, "4ZYuSI8i2aM", sceSystemServiceGetParentSocketForPsmKit);
    LIB_FUNCTION(libSceSystemService, "gbUBqHCEgAI", sceSystemServiceGetPSButtonEvent);
    LIB_FUNCTION(libSceSystemService, "jA629PcMCKU", sceSystemServiceGetRenderingMode);
    LIB_FUNCTION(libSceSystemService, "rPo6tV8D9bM", sceSystemServiceGetStatus);
    LIB_FUNCTION(libSceSystemService, "VrvpoJEoSSU", sceSystemServiceGetTitleWorkaroundInfo);
    LIB_FUNCTION(libSceSystemService, "s4OcLqLsKn0", sceSystemServiceGetVersionNumberOfCameraCalibrationData);
    LIB_FUNCTION(libSceSystemService, "Vo5V8KAwCmk", sceSystemServiceHideSplashScreen);
    LIB_FUNCTION(libSceSystemService, "d-15YTCUMVU", sceSystemServiceIsAppSuspended);
    LIB_FUNCTION(libSceSystemService, "SYqaqLuQU6w", sceSystemServiceIsBgmPlaying);
    LIB_FUNCTION(libSceSystemService, "O4x1B7aXRYE", sceSystemServiceIsEyeToEyeDistanceAdjusted);
    LIB_FUNCTION(libSceSystemService, "bMDbofWFNfQ", sceSystemServiceIsScreenSaverOn);
    LIB_FUNCTION(libSceSystemService, "KQFyDkgAjVs", sceSystemServiceIsShellUiFgAndGameBgCpuMode);
    LIB_FUNCTION(libSceSystemService, "N4RkyJh7FtA", sceSystemServiceKillApp);
    LIB_FUNCTION(libSceSystemService, "6jpZY0WUwLM", sceSystemServiceKillLocalProcess);
    LIB_FUNCTION(libSceSystemService, "7cTc7seJLfQ", sceSystemServiceKillLocalProcessForPsmKit);
    LIB_FUNCTION(libSceSystemService, "l4FB3wNa-Ac", sceSystemServiceLaunchApp);
    LIB_FUNCTION(libSceSystemService, "wX9wVFaegaM", sceSystemServiceLaunchEventDetails);
    LIB_FUNCTION(libSceSystemService, "G5AwzWnHxks", sceSystemServiceLaunchTournamentList);
    LIB_FUNCTION(libSceSystemService, "wIc92b0x6hk", sceSystemServiceLaunchTournamentsTeamProfile);
    LIB_FUNCTION(libSceSystemService, "-+3hY+y8bNo", sceSystemServiceLaunchWebBrowser);
    LIB_FUNCTION(libSceSystemService, "JoBqSQt1yyA", sceSystemServiceLoadExec);
    LIB_FUNCTION(libSceSystemService, "9ScDVErRRgw", sceSystemServiceNavigateToAnotherApp);
    LIB_FUNCTION(libSceSystemService, "e4E3MIEAS2A", sceSystemServiceNavigateToGoBack);
    LIB_FUNCTION(libSceSystemService, "ZeubLhPDitw", sceSystemServiceNavigateToGoBackWithValue);
    LIB_FUNCTION(libSceSystemService, "x2-o9eBw3ZU", sceSystemServiceNavigateToGoHome);
    LIB_FUNCTION(libSceSystemService, "fZo48un7LK4", sceSystemServiceParamGetInt);
    LIB_FUNCTION(libSceSystemService, "SsC-m-S9JTA", sceSystemServiceParamGetString);
    LIB_FUNCTION(libSceSystemService, "XbbJC3E+L5M", sceSystemServicePowerTick);
    LIB_FUNCTION(libSceSystemService, "2xenlv7M-UU", sceSystemServiceRaiseExceptionLocalProcess);
    LIB_FUNCTION(libSceSystemService, "656LMQSrg6U", sceSystemServiceReceiveEvent);
    LIB_FUNCTION(libSceSystemService, "9kPCz7Or+1Y", sceSystemServiceReenableMusicPlayer);
    LIB_FUNCTION(libSceSystemService, "Pi3K47Xw0ss", sceSystemServiceRegisterDaemon);
    LIB_FUNCTION(libSceSystemService, "Oms065qIClY", sceSystemServiceReleaseFb0);
    LIB_FUNCTION(libSceSystemService, "3s8cHiCBKBE", sceSystemServiceReportAbnormalTermination);
    LIB_FUNCTION(libSceSystemService, "3ZFpzcRqYsk", sceSystemServiceRequestCameraCalibration);
    LIB_FUNCTION(libSceSystemService, "P71fvnHyFTQ", sceSystemServiceRequestToChangeRenderingMode);
    LIB_FUNCTION(libSceSystemService, "tMuzuZcUIcA", sceSystemServiceResumeLocalProcess);
    LIB_FUNCTION(libSceSystemService, "DNE77sfNw5Y", sceSystemServiceSetControllerFocusPermission);
    LIB_FUNCTION(libSceSystemService, "eLWnPuja+Y8", sceSystemServiceSetGpuLoadEmulationMode);
    LIB_FUNCTION(libSceSystemService, "Xn-eH9-Fu60", sceSystemServiceSetOutOfVrPlayAreaFlag);
    LIB_FUNCTION(libSceSystemService, "sgRPNJjrWjg", sceSystemServiceSetOutOfVrPlayZoneWarning);
    LIB_FUNCTION(libSceSystemService, "w9wlKcHrmm8", sceSystemServiceShowControllerSettings);
    LIB_FUNCTION(libSceSystemService, "tPfQU2pD4-M", sceSystemServiceShowDisplaySafeAreaSettings);
    LIB_FUNCTION(libSceSystemService, "f8eZvJ8hV6o", sceSystemServiceShowEyeToEyeDistanceSetting);
    LIB_FUNCTION(libSceSystemService, "vY1-RZtvvbk", sceSystemServiceSuspendBackgroundApp);
    LIB_FUNCTION(libSceSystemService, "kTiAx7e2zU4", sceSystemServiceSuspendLocalProcess);
    LIB_FUNCTION(libSceSystemService, "zlXqkzPY-ds", sceSystemServiceTickVideoPlayback);
    LIB_FUNCTION(libSceSystemService, "vOhqz-IMiW4", sceSystemServiceTurnOffScreenSaver);
    LIB_FUNCTION(libSceSystemService, "kDGjRMtUDxo", Func_9031A344CB540F1A);
    LIB_FUNCTION(libSceSystemService, "qdTPJWjquDc", Func_A9D4CF2568EAB837);
    LIB_FUNCTION(libSceSystemServiceWebApp, "f34qn7XA3QE", sceSystemServiceLaunchWebApp);
    LIB_FUNCTION(libSceSystemServiceWebApp, "uElcdmhh-c8", Func_B8495C766861FDCF);
    LIB_FUNCTION(libSceSystemServiceDbg, "0TDfP7R4fiQ", sceSystemServiceGetDbgExecutablePath);
    LIB_FUNCTION(libSceSystemServiceActivateHevc, "+2uXfrrQCyk", sceSystemServiceActivateHevc);
    LIB_FUNCTION(libSceSystemServiceActivateHevc, "VXA8STT529w", sceSystemServiceActivateHevcAbort);
    LIB_FUNCTION(libSceSystemServiceActivateHevc, "-9LzYPdangA", sceSystemServiceActivateHevcGetStatus);
    LIB_FUNCTION(libSceSystemServiceActivateHevc, "BgjPgbXKYjE", sceSystemServiceActivateHevcInit);
    LIB_FUNCTION(libSceSystemServiceActivateHevc, "2HHfdrT+rnQ", sceSystemServiceActivateHevcIsActivated);
    LIB_FUNCTION(libSceSystemServiceActivateHevc, "E9FdusyklCA", sceSystemServiceActivateHevcStart);
    LIB_FUNCTION(libSceSystemServiceActivateHevc, "tImUgGSSHpc", sceSystemServiceActivateHevcTerm);
    LIB_FUNCTION(libSceSystemServiceActivateMpeg2, "F-nn3DvNKww", sceSystemServiceActivateMpeg2Abort);
    LIB_FUNCTION(libSceSystemServiceActivateMpeg2, "W-U8F5o2SHg", sceSystemServiceActivateMpeg2GetStatus);
    LIB_FUNCTION(libSceSystemServiceActivateMpeg2, "PkRTWNBI4IQ", sceSystemServiceActivateMpeg2Init);
    LIB_FUNCTION(libSceSystemServiceActivateMpeg2, "aVZb961bWBU", sceSystemServiceActivateMpeg2IsActivated);
    LIB_FUNCTION(libSceSystemServiceActivateMpeg2, "-7zMNJ1Ap1c", sceSystemServiceActivateMpeg2Start);
    LIB_FUNCTION(libSceSystemServiceActivateMpeg2, "JjIspXDbL6o", sceSystemServiceActivateMpeg2Term);
    LIB_FUNCTION(libSceSystemStateMgr, "eBFzDYThras", sceSystemStateMgrCancelShutdownTimer);
    LIB_FUNCTION(libSceSystemStateMgr, "Ap5dJ0zHRVY", sceSystemStateMgrEnterMediaPlaybackMode);
    LIB_FUNCTION(libSceSystemStateMgr, "Laac0S4FuhE", sceSystemStateMgrEnterStandby);
    LIB_FUNCTION(libSceSystemStateMgr, "rSquvOtwQmk", sceSystemStateMgrExtendShutdownTimer);
    LIB_FUNCTION(libSceSystemStateMgr, "FzjISMWw5Xg", sceSystemStateMgrExtendShutdownTimerForPostAutoUpdateProcess);
    LIB_FUNCTION(libSceSystemStateMgr, "ze0ky5Q1yE8", sceSystemStateMgrGetCurrentState);
    LIB_FUNCTION(libSceSystemStateMgr, "wlxvESTUplk", sceSystemStateMgrGetTriggerCode);
    LIB_FUNCTION(libSceSystemStateMgr, "cmjuYpVujQs", sceSystemStateMgrIsBdDriveReady);
    LIB_FUNCTION(libSceSystemStateMgr, "texLPLDXDso", sceSystemStateMgrIsGpuPerformanceNormal);
    LIB_FUNCTION(libSceSystemStateMgr, "asLBe0esmIY", sceSystemStateMgrIsShellUIShutdownInProgress);
    LIB_FUNCTION(libSceSystemStateMgr, "j3IrOCL+DmM", sceSystemStateMgrIsStandbyModeEnabled);
    LIB_FUNCTION(libSceSystemStateMgr, "88y5DztlXBE", sceSystemStateMgrLeaveMediaPlaybackMode);
    LIB_FUNCTION(libSceSystemStateMgr, "H2f6ZwIqLJg", sceSystemStateMgrNotifySystemSuspendResumeProgress);
    LIB_FUNCTION(libSceSystemStateMgr, "uR1wFHXX1XQ", sceSystemStateMgrReboot);
    LIB_FUNCTION(libSceSystemStateMgr, "gPx1b36zyMY", sceSystemStateMgrSendCecOneTouchPlayCommand);
    LIB_FUNCTION(libSceSystemStateMgr, "PcJ5DLzZXSs", sceSystemStateMgrStartRebootTimer);
    LIB_FUNCTION(libSceSystemStateMgr, "7qf7mhzOQPo", sceSystemStateMgrStartShutdownTimer);
    LIB_FUNCTION(libSceSystemStateMgr, "ZwhQSHTqGpE", sceSystemStateMgrStartStadbyTimer);
    LIB_FUNCTION(libSceSystemStateMgr, "YWftBq50hcA", sceSystemStateMgrStartVshAutoUpdateTimer);
    LIB_FUNCTION(libSceSystemStateMgr, "ypl-BoZZKOM", sceSystemStateMgrTickMusicPlayback);
    LIB_FUNCTION(libSceSystemStateMgr, "GvqPsPX4EUI", sceSystemStateMgrTickPartyChat);
    LIB_FUNCTION(libSceSystemStateMgr, "gK3EX6ZKtKc", sceSystemStateMgrTurnOff);
    LIB_FUNCTION(libSceSystemStateMgr, "U1dZXAjkBVo", sceSystemStateMgrVshAutoUpdate);
    LIB_FUNCTION(libSceSystemStateMgr, "geg26leOsvw", sceSystemStateMgrWaitVshAutoUpdateVerifyDone);
    LIB_FUNCTION(libSceSystemStateMgr, "6gtqLPVTdJY", sceSystemStateMgrWakeUp);
    LIB_FUNCTION(libSceSystemStateMgr, "ifJiF5witJ4", Func_89F262179C22B49E);
    LIB_FUNCTION(libSceSystemStateMgr, "rIqPq0oWlrg", Func_AC8A8FAB4A1696B8);
    LIB_FUNCTION(libSceSystemServiceAppLaunchLink, "rTa0Vp-4nKA", sceSystemServiceInvokeAppLaunchLink);
    LIB_FUNCTION(libSceSystemServiceClosedCaption, "uhD7g7zXIQo", sceSystemServiceShowClosedCaptionAdvancedSettings);
    LIB_FUNCTION(libSceSystemServiceClosedCaption, "5W6LurzMZaY", sceSystemServiceShowClosedCaptionSettings);
    LIB_FUNCTION(libSceSystemServiceEyeToEyeDistance, "Mr1IgQaRff0", sceSystemServiceDisablePersonalEyeToEyeDistanceSetting);
    LIB_FUNCTION(libSceSystemServiceEyeToEyeDistance, "O3irWUQ2s-g", sceSystemServiceEnablePersonalEyeToEyeDistanceSetting);
    LIB_FUNCTION(libSceSystemServicePowerSaveLevel, "nT-7-iG55M8", sceSystemServiceSetPowerSaveLevel);
    LIB_FUNCTION(libSceSystemServiceForShellCoreOnly, "gD4wh2+nuuU", sceSystemServiceInitializeForShellCore);
    LIB_FUNCTION(libSceSystemServicePadspkRouting, "fBGD-HNimSk", Func_7C1183FC73629929);
    LIB_FUNCTION(libSceSystemServicePartyVoice, "45QrFvUkrjg", sceSystemServiceDisablePartyVoice);
    LIB_FUNCTION(libSceSystemServicePartyVoice, "hU3bSlF2OKs", sceSystemServiceReenablePartyVoice);
    LIB_FUNCTION(libSceSystemServicePlatformPrivacy, "5u2WeL-PR2w", sceSystemServiceGetPlatformPrivacyDefinitionData);
    LIB_FUNCTION(libSceSystemServicePlatformPrivacy, "t5K+IeMVD1Q", sceSystemServiceGetPlatformPrivacyDefinitionVersion);
    LIB_FUNCTION(libSceSystemServicePlatformPrivacy, "hvoLYhc4cq0", sceSystemServiceGetPlatformPrivacySetting);
    LIB_FUNCTION(libSceSystemServiceSuspend, "EqcPA3ugRP8", sceSystemServiceDeclareReadyForSuspend);
    LIB_FUNCTION(libSceSystemServiceSuspend, "Mi0qwCb+rvo", sceSystemServiceDisableSuspendNotification);
    LIB_FUNCTION(libSceSystemServiceSuspend, "a5Kjjq6HgcU", sceSystemServiceEnableSuspendNotification);
    LIB_FUNCTION(libSceSystemServicePowerControl, "d4imyunHryo", sceSystemServiceRequestPowerOff);
    LIB_FUNCTION(libSceSystemServicePowerControl, "oEJqGsNtFIw", sceSystemServiceRequestReboot);
    LIB_FUNCTION(libSceSystemServicePs2Emu, "tIdXUhSLyOU", sceSystemServiceAddLocalProcessForPs2Emu);
    LIB_FUNCTION(libSceSystemServicePs2Emu, "qhPJ1EfqLjQ", sceSystemServiceGetParentSocketForPs2Emu);
    LIB_FUNCTION(libSceSystemServicePs2Emu, "fKqJTnoZ8C8", sceSystemServiceKillLocalProcessForPs2Emu);
    LIB_FUNCTION(libSceSystemServicePs2Emu, "YtDk7X3FF08", sceSystemServiceShowImposeMenuForPs2Emu);
    LIB_FUNCTION(libSceSystemServiceVideoToken, "DILuzcvXjGQ", sceSystemServiceSaveVideoToken);
    LIB_FUNCTION(libSceSystemServicePsmKit, "cltshBrDLC0", sceSystemServiceAddLocalProcessForPsmKit);
    LIB_FUNCTION(libSceSystemServicePsmKit, "4ZYuSI8i2aM", sceSystemServiceGetParentSocketForPsmKit);
    LIB_FUNCTION(libSceSystemServicePsmKit, "7cTc7seJLfQ", sceSystemServiceKillLocalProcessForPsmKit);
    LIB_FUNCTION(libSceSystemServiceStore, "Zj5FGJQPFxs", sceSystemServiceLaunchStore);
    LIB_FUNCTION(libSceSystemServiceTelemetry, "3nn7rnOdt1g", sceSystemServiceTelemetrySetData);
    LIB_FUNCTION(libSceSystemServiceTournamentMlg, "G5AwzWnHxks", sceSystemServiceLaunchTournamentList);
    LIB_FUNCTION(libSceSystemServiceTournamentMlg, "xn-HgPW29x4", Func_C67FC780F5B6F71E);
    LIB_FUNCTION(libSceSystemServiceUdsApp, "YNoDjc1BPJI", sceSystemServiceLaunchUdsApp);
    LIB_FUNCTION(libSceSystemServiceVideoServiceWebApp, "AmTvo3RT5ss", sceSystemServiceLoadExecVideoServiceWebApp);
    LIB_FUNCTION(libSceSystemServiceVoiceRecognition, "d3OnoKtNjGg", sceSystemServiceDisableVoiceRecognition);
    LIB_FUNCTION(libSceSystemServiceVoiceRecognition, "c-aFKhn74h0", sceSystemServiceReenableVoiceRecognition);
    LIB_FUNCTION(libSceSystemServiceWebBrowser, "-+3hY+y8bNo", sceSystemServiceLaunchWebBrowser);
    LIB_FUNCTION(libSceSystemServiceYouTubeAccountLinkStatus, "axzblV8OvWU", Func_6B1CDB955F0EBD65);
    LIB_FUNCTION(libSceSystemServiceYouTubeAccountLinkStatus, "y16IXiJfafA", Func_CB5E885E225F69F0);
};

} // namespace Libraries::SystemService
