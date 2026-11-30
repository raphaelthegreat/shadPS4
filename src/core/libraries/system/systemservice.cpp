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
    g_sdk_version = Core::GetGuestCompiledSdkVersion();

    module.AddExports("libSceAppMessaging", 1, "libSceSystemService",
                      Hle::Export::Func<&sceAppMessagingClearEventFlag, "alZfRdr2RP8">,
                      Hle::Export::Func<&sceAppMessagingReceiveMsg, "jKgAUl6cLy0">,
                      Hle::Export::Func<&sceAppMessagingSendMsg, "+zuv20FsXrA">,
                      Hle::Export::Func<&sceAppMessagingSendMsgToShellCore, "HIwEvx4kf6o">,
                      Hle::Export::Func<&sceAppMessagingSendMsgToShellUI, "5ygy1IPUh5c">,
                      Hle::Export::Func<&sceAppMessagingSetEventFlag, "hdoMbMFIDdE">,
                      Hle::Export::Func<&sceAppMessagingTryGetEventFlag, "iKNXKsUtOjY">,
                      Hle::Export::Func<&sceAppMessagingTryReceiveMsg, "ZVRXXqj1n80">,
                      Hle::Export::Func<&Func_C8E899ABEF7F64C4, "yOiZq+9-ZMQ">,
                      Hle::Export::Func<&Func_F74BA759B9C8D2A1, "90unWbnI0qE">);

    module.AddExports(
        "libSceLncUtil", 1, "libSceSystemService",
        Hle::Export::Func<&sceLncUtilAcquireCpuBudgetOfExtraAudioDevices, "V350H0h35IU">,
        Hle::Export::Func<&sceLncUtilAcquireCpuBudgetOfImeForBigApp, "GmKMHwvxLlo">,
        Hle::Export::Func<&sceLncUtilAcquireCpuBudgetOfInGameStore, "mC3BKJFlbNI">,
        Hle::Export::Func<&sceLncUtilActivateCdlg, "4dWfNKOT1sg">,
        Hle::Export::Func<&sceLncUtilAddLocalProcess, "j72lst7BFuc">,
        Hle::Export::Func<&sceLncUtilBlockAppSuspend, "u1JVDP28ycg">,
        Hle::Export::Func<&sceLncUtilBlockingGetEventForDaemon, "MxXZ-poqGNs">,
        Hle::Export::Func<&sceLncUtilContinueApp, "93MnzhkAAgk">,
        Hle::Export::Func<&sceLncUtilCrashSyscore, "uaqZvga3Fkg">,
        Hle::Export::Func<&sceLncUtilDeactivateCdlg, "4oofFQudfx0">,
        Hle::Export::Func<&sceLncUtilDeclareReadyForSuspend, "GHUqRrCB2hM">,
        Hle::Export::Func<&sceLncUtilDisableSuspendNotification, "GkcNZBoiDcs">,
        Hle::Export::Func<&sceLncUtilEnableSuspendNotification, "AGnsy1zV34o">,
        Hle::Export::Func<&sceLncUtilFinishSpecialResume, "UukL0EXLQls">,
        Hle::Export::Func<&sceLncUtilForceKillApp, "vquYrvImjPg">,
        Hle::Export::Func<&sceLncUtilForceKillLocalProcess, "NS-XWAN9uoc">,
        Hle::Export::Func<&sceLncUtilGetApp0DirPath, "i-esdF3Kz-g">,
        Hle::Export::Func<&sceLncUtilGetAppCategory, "vbMEQcz6O8g">,
        Hle::Export::Func<&sceLncUtilGetAppFocusedAppStatus, "i+1kluDITlQ">,
        Hle::Export::Func<&sceLncUtilGetAppId, "MVF+elex8Sw">,
        Hle::Export::Func<&sceLncUtilGetAppIdOfBigApp, "Wu+zDz8VIFk">,
        Hle::Export::Func<&sceLncUtilGetAppIdOfMiniApp, "ppWFdoDMMSs">,
        Hle::Export::Func<&sceLncUtilGetAppLaunchedUser, "oYQC9Quj6No">,
        Hle::Export::Func<&sceLncUtilGetAppStatus, "DxRki7T2E44">,
        Hle::Export::Func<&sceLncUtilGetAppStatusListForShellUIReboot, "cyO5ShJxdnE">,
        Hle::Export::Func<&sceLncUtilGetAppTitleId, "g0wTG9KImzI">,
        Hle::Export::Func<&sceLncUtilGetAppType, "1AQf7o8gpHc">,
        Hle::Export::Func<&sceLncUtilGetCdlgExec, "7yXjWLWJFHU">,
        Hle::Export::Func<&sceLncUtilGetCoredumpState, "CgVdl9Sp1G0">,
        Hle::Export::Func<&sceLncUtilGetDbgExecutablePath, "deCYc7iaC5Q">,
        Hle::Export::Func<&sceLncUtilGetEventForDaemon, "yUh0BIPbhVo">,
        Hle::Export::Func<&sceLncUtilGetEventForShellUI, "ZucoOmNsb7w">,
        Hle::Export::Func<&sceLncUtilGetGpuCrashFullDumpAppStatus, "ojmvNKQZNUw">,
        Hle::Export::Func<&sceLncUtilGetLocalProcessStatusList, "wGobSSrBM4s">,
        Hle::Export::Func<&sceLncUtilGetParentSocket, "HRXjUojlG70">,
        Hle::Export::Func<&sceLncUtilGetResultKillApp, "kOd75qDlxBM">,
        Hle::Export::Func<&sceLncUtilGetResultLaunchAppByTitleId, "LZs6hfPMnso">,
        Hle::Export::Func<&sceLncUtilInitialize, "f-Q8Nd33FBc">,
        Hle::Export::Func<&sceLncUtilIsActiveCdlg, "PyNH7p4LVw8">,
        Hle::Export::Func<&sceLncUtilIsAppLaunched, "IGrJsPNL6n4">,
        Hle::Export::Func<&sceLncUtilIsAppSuspended, "teGoPWnEgd4">,
        Hle::Export::Func<&sceLncUtilIsCpuBudgetOfExtraAudioDevicesAvailable, "iUsONHVCDbQ">,
        Hle::Export::Func<&sceLncUtilIsPs2Emu, "i4tm7MB0ZK0">,
        Hle::Export::Func<&sceLncUtilIsShellUiFgAndGameBgCpuMode, "Ry4u8KxkVY4">,
        Hle::Export::Func<&sceLncUtilKickCoredumpOnlyProcMem, "gNn+EZtm1i0">,
        Hle::Export::Func<&sceLncUtilKillApp, "SZ2uH5Abws8">,
        Hle::Export::Func<&sceLncUtilKillAppWithReason, "RBlEzB--JeA">,
        Hle::Export::Func<&sceLncUtilKillLocalProcess, "IhlLdSAX+Jk">,
        Hle::Export::Func<&sceLncUtilLaunchApp, "+nRJUD-7qCk">,
        Hle::Export::Func<&sceLncUtilLoadExec, "wwpRNgW81Cs">,
        Hle::Export::Func<&sceLncUtilNotifyCoredumpRequestEnd, "+8LJld9LIt4">,
        Hle::Export::Func<&sceLncUtilNotifyCoredumpRequestProgress, "HKZmLmGfkd4">,
        Hle::Export::Func<&sceLncUtilNotifyVshReady, "-3moAnxKYkc">,
        Hle::Export::Func<&sceLncUtilRaiseException, "P563r-eGAh4">,
        Hle::Export::Func<&sceLncUtilRaiseExceptionLocalProcess, "CJ45DLRQOD8">,
        Hle::Export::Func<&sceLncUtilRegisterCdlgSharedMemoryName, "Qn5JIRI6ZNU">,
        Hle::Export::Func<&sceLncUtilRegisterDaemon, "V25-9U+YauY">,
        Hle::Export::Func<&sceLncUtilRegisterShellUI, "awS+eYVuXJA">,
        Hle::Export::Func<&sceLncUtilReleaseCpuBudgetOfExtraAudioDevices, "QvUYLdPhylQ">,
        Hle::Export::Func<&sceLncUtilReleaseCpuBudgetOfImeForBigApp, "1PQhPdyNCj8">,
        Hle::Export::Func<&sceLncUtilReleaseCpuBudgetOfInGameStore, "QsLhZ+8WvSM">,
        Hle::Export::Func<&sceLncUtilResumeApp, "lD-k3hDhlqA">,
        Hle::Export::Func<&sceLncUtilResumeLocalProcess, "XaC9s-Nr2u4">,
        Hle::Export::Func<&sceLncUtilSetAppFocus, "v7DYuX0G5TQ">);

    module.AddExports("libSceLncUtil", 1, "libSceSystemService",
                      Hle::Export::Func<&sceLncUtilSetCdlgExec, "3mHuKF7fsd8">,
                      Hle::Export::Func<&sceLncUtilSetControllerFocus, "X8gYbyLG1wk">,
                      Hle::Export::Func<&sceLncUtilSetControllerFocusPermission, "NJYAQeP3z7c">,
                      Hle::Export::Func<&sceLncUtilStartKillApp, "3+64z-ckBS8">,
                      Hle::Export::Func<&sceLncUtilStartLaunchAppByTitleId, "r07vD4SP2sc">,
                      Hle::Export::Func<&sceLncUtilSuspendApp, "Y8onQYjuvOU">,
                      Hle::Export::Func<&sceLncUtilSuspendBackgroundApp, "8vYXkdXmh-Q">,
                      Hle::Export::Func<&sceLncUtilSuspendLocalProcess, "rd+-SzL202E">,
                      Hle::Export::Func<&sceLncUtilSystemSuspend, "Kt1k5aBzrcE">,
                      Hle::Export::Func<&sceLncUtilTerminate, "cCod+B3EdhI">,
                      Hle::Export::Func<&sceLncUtilTryBlockAppSuspend, "msW-hp1U0zo">,
                      Hle::Export::Func<&sceLncUtilUnblockAppSuspend, "iRZduYIV1hs">,
                      Hle::Export::Func<&sceLncUtilUnregisterCdlgSharedMemoryName, "aVRNp1nOOKY">,
                      Hle::Export::Func<&sceLncUtilUnregisterDaemon, "BnMaW5wfnlQ">,
                      Hle::Export::Func<&sceLncUtilUnregisterShellUI, "cqui4JUJtbY">);

    module.AddExports(
        "libSceSystemServiceActivateHevcSoft", 1, "libSceSystemService",
        Hle::Export::Func<&sceSystemServiceActivateHevcSoft, "f-WtMqIKo20">,
        Hle::Export::Func<&sceSystemServiceActivateHevcSoftAbort, "s6ucQ90BW3g">,
        Hle::Export::Func<&sceSystemServiceActivateHevcSoftGetStatus, "MyDvxh8+ckI">,
        Hle::Export::Func<&sceSystemServiceActivateHevcSoftInit, "ytMU6x1nlmU">,
        Hle::Export::Func<&sceSystemServiceActivateHevcSoftIsActivated, "djVe06YjzkI">,
        Hle::Export::Func<&sceSystemServiceActivateHevcSoftStart, "PNO2xlDVdzg">,
        Hle::Export::Func<&sceSystemServiceActivateHevcSoftTerm, "P-awBIrXrTQ">);

    module.AddExports(
        "libSceShellCoreUtil", 1, "libSceSystemService",
        Hle::Export::Func<&sceShellCoreUtilAccessibilityZoomLock, "5SfMtsW8h7A">,
        Hle::Export::Func<&sceShellCoreUtilAccessibilityZoomUnlock, "Uku2JpZmoqc">,
        Hle::Export::Func<&sceShellCoreUtilAcquireBgmCpuBudget, "qVBNhnqUz-4">,
        Hle::Export::Func<&sceShellCoreUtilAcquireRemotePlayCpuBudget, "TfVHoRVX2HM">,
        Hle::Export::Func<&sceShellCoreUtilAcquireSharePlayCpuBudget, "fBuukeGZ2FE">,
        Hle::Export::Func<&sceShellCoreUtilActivateAbort, "mpkohyVqCRM">,
        Hle::Export::Func<&sceShellCoreUtilActivateGetStatus, "fkcM5YcqjV8">,
        Hle::Export::Func<&sceShellCoreUtilActivateInit, "x5hqKRKziYU">,
        Hle::Export::Func<&sceShellCoreUtilActivateIsActivated, "jktCMQNgyFc">,
        Hle::Export::Func<&sceShellCoreUtilActivateRecordActivation, "xIMClZZz50k">,
        Hle::Export::Func<&sceShellCoreUtilActivateStart, "MRVnLsn-GRI">,
        Hle::Export::Func<&sceShellCoreUtilActivateStartAsync, "CZrOHqt6oCY">,
        Hle::Export::Func<&sceShellCoreUtilActivateTerm, "ibXh+Mc4wbs">,
        Hle::Export::Func<&sceShellCoreUtilChangeRunLevel, "wtNEh1E9ALA">,
        Hle::Export::Func<&sceShellCoreUtilChangeToStaffModeForIDU, "v81dfnaMfUY">,
        Hle::Export::Func<&sceShellCoreUtilCheckerAbort, "9VDzY7m1NN8">,
        Hle::Export::Func<&sceShellCoreUtilCleanupCrashReport, "AgYSGAQGtXs">,
        Hle::Export::Func<&sceShellCoreUtilClearAppData, "l5bdg4tUTGc">,
        Hle::Export::Func<&sceShellCoreUtilClearPsnAccountInfo, "RnY2HTwqz3A">,
        Hle::Export::Func<&sceShellCoreUtilCrashReportRequestCancel, "SYSL4KtzcAU">,
        Hle::Export::Func<&sceShellCoreUtilDeclareBeginOfExternalStorageAppMove, "KTCPKqvFTok">,
        Hle::Export::Func<&sceShellCoreUtilDeclareEndOfExternalStorageAppMove, "F20xA1NsG9s">,
        Hle::Export::Func<&sceShellCoreUtilDeleteDiscInstalledTitleWorkaroundFile, "XlcBqhyaJyI">,
        Hle::Export::Func<&sceShellCoreUtilDeleteDownloadedHidConfigFile, "yO7OIU45UnQ">,
        Hle::Export::Func<&sceShellCoreUtilDeleteDownloadedNetEvConfigFile, "4SgLbJPUxNw">,
        Hle::Export::Func<&sceShellCoreUtilDeleteDownloadedTitleWorkaroundFile, "ctTYL9lomv8">,
        Hle::Export::Func<&sceShellCoreUtilDeleteSmrHddDummyData, "gYXxtLzFU8Y">,
        Hle::Export::Func<&sceShellCoreUtilDoFsck, "0QN4BUnzF14">,
        Hle::Export::Func<&sceShellCoreUtilDownloadHidConfigFileFromServer, "WN1v3xYoGDw">,
        Hle::Export::Func<&sceShellCoreUtilDownloadNetEvConfigFileFromServer, "A3wbbLmrQV4">,
        Hle::Export::Func<&sceShellCoreUtilDownloadTitleWorkaroundFileFromServer, "5YNnX5Pfquo">,
        Hle::Export::Func<&sceShellCoreUtilEnterPowerLockSection, "9plZCCRm9x4">,
        Hle::Export::Func<&sceShellCoreUtilExecuteCrashReport, "SOmyRqRpKIM">,
        Hle::Export::Func<&sceShellCoreUtilExfatFormatExternalHdd, "+jVaKSG0nHk">,
        Hle::Export::Func<&sceShellCoreUtilExitMiniApp, "0g6-uh4JTP8">,
        Hle::Export::Func<&sceShellCoreUtilExitMiniAppWithValue, "dtx5tcGFVII">,
        Hle::Export::Func<&sceShellCoreUtilFillUpSpaceOnSmrHdd, "F-g-G0oJegs">,
        Hle::Export::Func<&sceShellCoreUtilFormatExternalHdd, "UG9I-iHI-ME">,
        Hle::Export::Func<&sceShellCoreUtilFormatHddForRestore, "LlFmfrkpjW0">,
        Hle::Export::Func<&sceShellCoreUtilFreeUpSpaceOnSmrHdd, "FmjFl9Nvwcw">,
        Hle::Export::Func<&sceShellCoreUtilGetAppData, "WISL-JH-6Ic">,
        Hle::Export::Func<&sceShellCoreUtilGetAppEnableTTS, "XGxXS135WR8">,
        Hle::Export::Func<&sceShellCoreUtilGetAppEnterButtonAssign, "V9b3HfN19vM">,
        Hle::Export::Func<&sceShellCoreUtilGetAppLaunchedParamInt, "u474-bA7ul0">,
        Hle::Export::Func<&sceShellCoreUtilGetAppLaunchedParamIntByBudgetType, "kyFOaxSaP0A">,
        Hle::Export::Func<&sceShellCoreUtilGetAppLaunchedParamString, "f5Z7FIeoHdw">,
        Hle::Export::Func<&sceShellCoreUtilGetAppLaunchedParamStringByBudgetType, "dZ3RfDzgmCY">,
        Hle::Export::Func<&sceShellCoreUtilGetAppLaunchTypeInfo, "ZIKGk+35UDU">,
        Hle::Export::Func<&sceShellCoreUtilGetAutoPowerDownRemainingSeconds, "5gIVIzipgsw">,
        Hle::Export::Func<&sceShellCoreUtilGetBasicProductShape, "lAvSrKAjxCA">,
        Hle::Export::Func<&sceShellCoreUtilGetCheckerString, "EwfSRaPlCE4">,
        Hle::Export::Func<&sceShellCoreUtilGetCheckerStringEx, "gAyT42nwElM">,
        Hle::Export::Func<&sceShellCoreUtilGetCloudClientStatus, "Mg3P1Z4Xavs">,
        Hle::Export::Func<&sceShellCoreUtilGetCrashReportCoreFileSetSize, "FcAheKO8u7c">,
        Hle::Export::Func<&sceShellCoreUtilGetCrashReportFilterInfoStart, "jCJ+gks483A">,
        Hle::Export::Func<&sceShellCoreUtilGetCrashReportInfoForBoot, "-ROAAenn4Xg">,
        Hle::Export::Func<&sceShellCoreUtilGetCrashReportInfoForBootStart, "V9LadIvu5Ko">,
        Hle::Export::Func<&sceShellCoreUtilGetCrashReportInfoStart, "J5OPALFNdFE">,
        Hle::Export::Func<&sceShellCoreutilGetCrashReportProcessInformation, "368es-zmQuc">,
        Hle::Export::Func<&sceShellCoreUtilGetCrashReportResult, "NTttBlD2Xbk">,
        Hle::Export::Func<&sceShellCoreUtilGetCrashReportStatus, "4YQ-w9Xwn7s">,
        Hle::Export::Func<&sceShellCoreUtilGetCrashReportUploadStatus, "L6R0jU7yTTQ">,
        Hle::Export::Func<&sceShellCoreUtilGetDeviceIndexBehavior, "oINHTqU1qvY">,
        Hle::Export::Func<&sceShellCoreUtilGetDeviceIndexBehaviorWithTimeout, "vPxKoc5MyxQ">);

    module.AddExports(
        "libSceShellCoreUtil", 1, "libSceSystemService",
        Hle::Export::Func<&sceShellCoreUtilGetEffectiveTotalSizeOfUserPartition, "rkV5b-p490g">,
        Hle::Export::Func<&sceShellCoreUtilGetFreeSizeOfAvContentsTmp, "guf+xcMoCas">,
        Hle::Export::Func<&sceShellCoreUtilGetFreeSizeOfUserPartition, "ZbY5LxmH6uA">,
        Hle::Export::Func<&sceShellCoreUtilGetFsckProgress, "1qbUFXlBXFw">,
        Hle::Export::Func<&sceShellCoreUtilGetGameLiveStreamingStatus, "-g0pBZ2JdAc">,
        Hle::Export::Func<&sceShellCoreUtilGetGnmCompositorOnScreenProfilerFlag, "g8T4x0GD9Wo">,
        Hle::Export::Func<&sceShellCoreUtilGetGpuLoadEmulationMode, "beQ90Sx6c8g">,
        Hle::Export::Func<&sceShellCoreUtilGetGpuLoadEmulationModeByAppId, "ns8HVzVqaNo">,
        Hle::Export::Func<&sceShellCoreUtilGetHidConfigFileInfoString, "kn3vBOTg-ok">,
        Hle::Export::Func<&sceShellCoreUtilGetHidConfigFileString, "97L0D3+iBDE">,
        Hle::Export::Func<&sceShellCoreUtilGetHidConfigName, "NZWLG-imDlU">,
        Hle::Export::Func<&sceShellCoreUtilGetHidConfigNum, "RM1Xb5Hcq4w">,
        Hle::Export::Func<&sceShellCoreUtilGetIDUMode, "93trbeNjx7c">,
        Hle::Export::Func<&sceShellCoreUtilGetImposeMenuFlagForPs2Emu, "Ac3I81u9ky4">,
        Hle::Export::Func<&sceShellCoreUtilGetManifestFileStatus, "39lewWn5+G0">,
        Hle::Export::Func<&sceShellCoreUtilGetNeedSizeOfAppContent, "kuErIHXWIpc">,
        Hle::Export::Func<&sceShellCoreUtilGetNetEvConfigFileInfoString, "wFvgq-KXT0Q">,
        Hle::Export::Func<&sceShellCoreUtilGetOptimizationStatus, "m5OsHQx9Ni4">,
        Hle::Export::Func<&sceShellCoreUtilGetOutOfVrPlayZoneWarning, "qEUJBsB7yMk">,
        Hle::Export::Func<&sceShellCoreUtilGetPapcGamePcl, "lgbdvT36kTE">,
        Hle::Export::Func<&sceShellCoreUtilGetPbtcUserInfoList, "bTmtBchzFps">,
        Hle::Export::Func<&sceShellCoreUtilGetPlatformPrivacyDefinitionEventData, "lXlP+jhO8QI">,
        Hle::Export::Func<&sceShellCoreUtilGetPlatformPrivacySetting, "CKTyfq2tb7k">,
        Hle::Export::Func<&sceShellCoreUtilGetProgressOfFormatExternalHdd, "VxWJ7DUrEIQ">,
        Hle::Export::Func<&sceShellCoreUtilGetProgressOfFsck, "3M1tCF9VfoE">,
        Hle::Export::Func<&sceShellCoreUtilGetPsnAccountInfo, "x6STXhIEG0M">,
        Hle::Export::Func<&sceShellCoreUtilGetPsStoreIconLayout, "1G3xnMBZpYI">,
        Hle::Export::Func<&sceShellCoreUtilGetPsStoreIconState, "zS6ZPLgQJcA">,
        Hle::Export::Func<&sceShellCoreUtilGetRegion, "9coQ7gTfwhA">,
        Hle::Export::Func<&sceShellCoreUtilGetRemotePlayStatus, "ai7LcBcf6Rs">,
        Hle::Export::Func<&sceShellCoreUtilGetRunLevel, "HeZzL2xbRJY">,
        Hle::Export::Func<&sceShellCoreUtilGetSharePlayStatus, "L5mESo+Iq+k">,
        Hle::Export::Func<&sceShellCoreUtilGetShellUIVMStats, "hQClZK9mdkk">,
        Hle::Export::Func<&sceShellCoreUtilGetSmrHddInfoString, "fRurGDbUulc">,
        Hle::Export::Func<&sceShellCoreUtilGetSocialScreenStatus, "nG+HNBwQ4sw">,
        Hle::Export::Func<&sceShellCoreUtilGetSplashScreenState, "WH6O4hriE-0">,
        Hle::Export::Func<&sceShellCoreUtilGetSupportSiteURL, "PPQxiE4lbyY">,
        Hle::Export::Func<&sceShellCoreUtilGetSuspendConfirmationDialogFlag, "9i+R1rj6Trk">,
        Hle::Export::Func<&sceShellCoreUtilGetSystemBGState, "WKxOVIkISxA">,
        Hle::Export::Func<&sceShellCoreUtilGetSystemBGWaveColor, "W5HtGRCZ1iE">,
        Hle::Export::Func<&sceShellCoreUtilGetSystemBGWaveState, "D-6S9JHI6A0">,
        Hle::Export::Func<&sceShellCoreUtilGetTitleWorkaroundFileInfoString, "ZGbkd2hWhJU">,
        Hle::Export::Func<&sceShellCoreUtilGetTitleWorkaroundFileString, "vq8ubGb2XjQ">,
        Hle::Export::Func<&sceShellCoreUtilGetUIStatus, "fORZmlh1TQo">,
        Hle::Export::Func<&sceShellCoreUtilGetUserFocus, "E4I7uCoWbkM">,
        Hle::Export::Func<&sceShellCoreUtilGetUserIdOfMorpheusUser, "plK52OfeEIc">,
        Hle::Export::Func<&sceShellCoreUtilGetVersionNumberOfCameraCalibrationData, "VbEHW7RrJ+w">,
        Hle::Export::Func<&sceShellCoreUtilGoBackToKratosCurrentSessionGame, "0y01ndm0BA8">,
        Hle::Export::Func<&sceShellCoreUtilHideBlocksFromUser, "oh68H-4hEAE">,
        Hle::Export::Func<&sceShellCoreUtilIncrementVersionNumberOfCameraCalibrationData,
                          "DviyPC-JJ1k">,
        Hle::Export::Func<&sceShellCoreUtilIsAccessibilityZoomLocked, "2b-b5AouLv4">,
        Hle::Export::Func<&sceShellCoreUtilIsBgmCpuBudgetAcquired, "soq7GTbVMkw">,
        Hle::Export::Func<&sceShellCoreUtilIsBgmCpuBudgetAvailable, "vYHJtZyhhEI">,
        Hle::Export::Func<&sceShellCoreUtilIsBgmPlaying, "-Lpr5gHkHkc">,
        Hle::Export::Func<&sceShellCoreUtilIsExternalStorageAppMoveInProgress, "mpeGML7ulA8">,
        Hle::Export::Func<&sceShellCoreUtilIsEyeToEyeDistanceAdjusted, "PGsAGnnRstY">,
        Hle::Export::Func<&sceShellCoreUtilIsGameLiveStreamingOnAir, "KyQY2KfMxKw">,
        Hle::Export::Func<&sceShellCoreUtilIsImposeScreenOverlaid, "izo3BrmWZDM">,
        Hle::Export::Func<&sceShellCoreUtilIsInSystemSuspendBlackList, "wCbG33VsbqQ">,
        Hle::Export::Func<&sceShellCoreUtilIsInternalKratosUser, "mTZxVC3pebc">,
        Hle::Export::Func<&sceShellCoreUtilIsKilledOrSuspendedByLogout, "44PCVgTBBCw">,
        Hle::Export::Func<&sceShellCoreUtilIsNeededCrashReport, "KH0InA0uStg">,
        Hle::Export::Func<&sceShellCoreUtilIsPowerSaveAlertRequested, "3JNHzrEDnrk">,
        Hle::Export::Func<&sceShellCoreUtilIsRemotePlayCpuBudgetAcquired, "CWcxjT6X+1c">);

    module.AddExports(
        "libSceShellCoreUtil", 1, "libSceSystemService",
        Hle::Export::Func<&sceShellCoreUtilIsScreenSaverOn, "WIEUJ61AwvU">,
        Hle::Export::Func<&sceShellCoreUtilIsSharePlayCpuBudgetAcquired, "gWMlFq4N9Lw">,
        Hle::Export::Func<&sceShellCoreUtilIsShowCrashReport, "GEZ9sIz3wuM">,
        Hle::Export::Func<&sceShellCoreUtilIsTemperatureDanger, "vzWoetyaUuA">,
        Hle::Export::Func<&sceShellCoreUtilIsTitleWorkaroundEnabled, "4dsNPwVODKM">,
        Hle::Export::Func<&sceShellCoreUtilIsUsbMassStorageMounted, "IHHSdVBTwBc">,
        Hle::Export::Func<&sceShellCoreUtilLaunchByUri, "GYUk4t27Myw">,
        Hle::Export::Func<&sceShellCoreUtilLeavePowerLockSection, "nENvUAsAKdY">,
        Hle::Export::Func<&sceShellCoreUtilLog, "2rOYe6lVCVQ">,
        Hle::Export::Func<&sceShellCoreUtilMakeManifestFile, "-Sp1aaqI1SQ">,
        Hle::Export::Func<&sceShellCoreUtilMountAppRight, "aCkM+OaGv3g">,
        Hle::Export::Func<&sceShellCoreUtilMountDownloadDataForShellUI, "juqlPZWkJGc">,
        Hle::Export::Func<&sceShellCoreUtilMountHddForBackup, "qNe8uNe3EpQ">,
        Hle::Export::Func<&sceShellCoreUtilMountHddForRestore, "bRCLw49N4hE">,
        Hle::Export::Func<&sceShellCoreUtilNavigateToAnotherApp, "1e7CmFlJveU">,
        Hle::Export::Func<&sceShellCoreUtilNavigateToGoHome, "n9xRQPtUP0g">,
        Hle::Export::Func<&sceShellCoreUtilNavigateToLaunchedApp, "Mi9-CweviUo">,
        Hle::Export::Func<&sceShellCoreUtilNotificationCancelForIDU, "V-5cjs+9kI0">,
        Hle::Export::Func<&sceShellCoreUtilNotificationRequestedForIDU, "VQRWOxYGays">,
        Hle::Export::Func<&sceShellCoreUtilNotifyBgmCoreTermination, "roUQwCYYegE">,
        Hle::Export::Func<&sceShellCoreUtilNotifyFarsightUIDone, "4CzZUVleMcE">,
        Hle::Export::Func<&sceShellCoreUtilNotifyFsReadError, "awBTm0vNaos">,
        Hle::Export::Func<&sceShellCoreUtilNotifyPsnAccountInfoReceived, "dk-PIxWMp8k">,
        Hle::Export::Func<&sceShellCoreUtilNotifyYouTubeAccountLinkStatusChanged, "IldAc7Eq5-c">,
        Hle::Export::Func<&sceShellCoreUtilPfAuthClientConsoleTokenClearCache, "Tgs5zOUfQSc">,
        Hle::Export::Func<&sceShellCoreUtilPostActivityForPsNow, "pb2XPMV5beI">,
        Hle::Export::Func<&sceShellCoreUtilPostErrorLog, "-hrMXdpZuDU">,
        Hle::Export::Func<&sceShellCoreUtilPostLaunchConfirmResult, "fCeSFo0IM-w">,
        Hle::Export::Func<&sceShellCoreUtilPostPsmEventToShellUI, "cZCJTMamDOE">,
        Hle::Export::Func<&sceShellCoreUtilPreNotifyOfGameLiveStreaming, "PGHjjtZxKvs">,
        Hle::Export::Func<&sceShellCoreUtilPreNotifyOfRemotePlay, "K-QFvDXYSbg">,
        Hle::Export::Func<&sceShellCoreUtilPreNotifyOfSharePlay, "HBA-tCWUXP8">,
        Hle::Export::Func<&sceShellCoreUtilReleaseBgmCpuBudget, "EFhM9SF2aSQ">,
        Hle::Export::Func<&sceShellCoreUtilReleaseRemotePlayCpuBudget, "cfJZThTSxQ0">,
        Hle::Export::Func<&sceShellCoreUtilReleaseSharePlayCpuBudget, "jKnwOdgck5g">,
        Hle::Export::Func<&sceShellCoreUtilReportSessionErrorToGaikaiController, "yO-ekZ5toaQ">,
        Hle::Export::Func<&sceShellCoreUtilReportUnexpectedFatalErrorToSystemTelemetry,
                          "lF96Sr8Jf0s">,
        Hle::Export::Func<&sceShellCoreUtilRequestCameraCalibration, "-yYPJb0ejO8">,
        Hle::Export::Func<&sceShellCoreUtilRequestEjectDevice, "8+CmlQdq7u8">,
        Hle::Export::Func<&sceShellCoreUtilRequestRebootApp, "+2paAsKqXOQ">,
        Hle::Export::Func<&sceShellCoreUtilRequestShutdown, "7JgSJnaByIs">,
        Hle::Export::Func<&sceShellCoreUtilResetAutoPowerDownTimer, "IzQN+F5q3wg">,
        Hle::Export::Func<&sceShellCoreUtilResetBgdcConfig, "7yUQmZWoqVg">,
        Hle::Export::Func<&sceShellCoreUtilSetAppData, "xKSgaSVX1io">,
        Hle::Export::Func<&sceShellCoreUtilSetBgmProhibition, "dS1+1D1LRHs">,
        Hle::Export::Func<&sceShellCoreUtilSetDeviceIndexBehavior, "l96YlUEtMPk">,
        Hle::Export::Func<&sceShellCoreUtilSetGameLiveStreamingOnAirFlag, "bC8vo608P2E">,
        Hle::Export::Func<&sceShellCoreUtilSetGameLiveStreamingStatus, "K33+EwitWlo">,
        Hle::Export::Func<&sceShellCoreUtilSetGnmCompositorOnScreenProfilerFlag, "m65uKv7IAkI">,
        Hle::Export::Func<&sceShellCoreUtilSetGpuLoadEmulationMode, "MeboioVomns">,
        Hle::Export::Func<&sceShellCoreUtilSetGpuLoadEmulationModeByAppId, "zd4oVXWGD2Y">,
        Hle::Export::Func<&sceShellCoreUtilSetIDUMode, "4Pd0g-lGEM0">,
        Hle::Export::Func<&sceShellCoreUtilSetImposeStatusFlag, "TJp3kdSGsIw">,
        Hle::Export::Func<&sceShellCoreUtilSetPsStoreIconLayout, "qtjjorW1V94">,
        Hle::Export::Func<&sceShellCoreUtilSetPsStoreIconState, "g787tMBA1TE">,
        Hle::Export::Func<&sceShellCoreUtilSetRemotePlayStatus, "jqj5vbglbZU">,
        Hle::Export::Func<&sceShellCoreUtilSetSharePlayStatus, "l22TAIbbtFw">,
        Hle::Export::Func<&sceShellCoreUtilSetSkipUpdateCheck, "IWSCO20RwIY">,
        Hle::Export::Func<&sceShellCoreUtilSetSocialScreenStatus, "nA5rRwLrgIU">,
        Hle::Export::Func<&sceShellCoreUtilSetSplashScreenState, "2Pms7iCE-Fo">,
        Hle::Export::Func<&sceShellCoreUtilSetSystemBGState, "kfyuElAEnis">,
        Hle::Export::Func<&sceShellCoreUtilSetSystemBGWaveColor, "Ujz25JX-jPM">,
        Hle::Export::Func<&sceShellCoreUtilSetSystemBGWaveState, "GB19cfR-Tis">,
        Hle::Export::Func<&sceShellCoreUtilSetUIStatus, "atiUTsTFJ3k">);

    module.AddExports(
        "libSceShellCoreUtil", 1, "libSceSystemService",
        Hle::Export::Func<&sceShellCoreUtilSetUserFocus, "-9djWj1NU4E">,
        Hle::Export::Func<&sceShellCoreUtilShowCriticalErrorDialog, "lW+8pdTQMmg">,
        Hle::Export::Func<&sceShellCoreUtilShowErrorDialog, "0ptZiu0jBJs">,
        Hle::Export::Func<&sceShellCoreUtilShowErrorDialogWithFormatArgs, "chZFHnGa9x4">,
        Hle::Export::Func<&sceShellCoreUtilShowErrorDialogWithParam, "yxiUUPJoyYI">,
        Hle::Export::Func<&sceShellCoreUtilShowPsUnderLockIndicator, "GjOxjIVZA1Y">,
        Hle::Export::Func<&sceShellCoreUtilSignalUserInput, "R013D1VIETQ">,
        Hle::Export::Func<&sceShellCoreUtilStartOptimization, "nu542EmGFD4">,
        Hle::Export::Func<&sceShellCoreUtilStartPsNowGame, "HhBo--ix7Lg">,
        Hle::Export::Func<&sceShellCoreUtilStopOptimization, "kozqEeuRwrk">,
        Hle::Export::Func<&sceShellCoreUtilStopPsNowGame, "9dvVBukqOsw">,
        Hle::Export::Func<&sceShellCoreUtilTestBusTransferSpeed, "dbwyzALlKOQ">,
        Hle::Export::Func<&sceShellCoreUtilTickHeartBeat, "DWVv0MlE1sw">,
        Hle::Export::Func<&sceShellCoreUtilTriggerPapcRecalculation, "VxRZE4CZQw8">,
        Hle::Export::Func<&sceShellCoreUtilTriggerPapcUpdate, "CSl1MAdUbYs">,
        Hle::Export::Func<&sceShellCoreUtilTurnOffScreenSaver, "lcp9E77DAB4">,
        Hle::Export::Func<&sceShellCoreUtilUnmountAppRight, "T9xeifEUF3w">,
        Hle::Export::Func<&sceShellCoreUtilUnmountDownloadDataForShellUI, "qqL5VYwFLgo">,
        Hle::Export::Func<&sceShellCoreUtilUnmountHddForBackup, "YvCj4cb1-jU">,
        Hle::Export::Func<&sceShellCoreUtilUnmountHddForRestore, "oeyHRt5PP+Q">,
        Hle::Export::Func<&sceShellCoreUtilWriteSmrHddDummyData, "JTctYix8NXU">,
        Hle::Export::Func<&Func_1E5CA5A71FA7F028, "Hlylpx+n8Cg">,
        Hle::Export::Func<&Func_6D43644F75C38346, "bUNkT3XDg0Y">,
        Hle::Export::Func<&Func_739FB849CB28F445, "c5+4Scso9EU">,
        Hle::Export::Func<&Func_B20628FF35C74111, "sgYo-zXHQRE">);

    module.AddExports("libSceSystemService_jvm", 1, "libSceSystemService",
                      Hle::Export::Func<&sceSystemServiceAddLocalProcessForJvm, "jPKapVQLX70">,
                      Hle::Export::Func<&sceSystemServiceGetParentSocketForJvm, "zqjkZ5VKFSg">,
                      Hle::Export::Func<&sceSystemServiceKillLocalProcessForJvm, "2TJ5KzC73gY">);

    module.AddExports(
        "libSceSystemService", 1, "libSceSystemService",
        Hle::Export::Func<&sceSystemServiceAcquireFb0, "0z7srulNt7U">,
        Hle::Export::Func<&sceSystemServiceAddLocalProcess, "0cl8SuwosPQ">,
        Hle::Export::Func<&sceSystemServiceAddLocalProcessForPsmKit, "cltshBrDLC0">,
        Hle::Export::Func<&sceSystemServiceChangeAcpClock, "FI+VqGdttvI">,
        Hle::Export::Func<&sceSystemServiceChangeCpuClock, "ec72vt3WEQo">,
        Hle::Export::Func<&sceSystemServiceChangeGpuClock, "Z5RgV4Chwxg">,
        Hle::Export::Func<&sceSystemServiceChangeMemoryClock, "LFo00RWzqRU">,
        Hle::Export::Func<&sceSystemServiceChangeMemoryClockToBaseMode, "MyBXslDE+2o">,
        Hle::Export::Func<&sceSystemServiceChangeMemoryClockToDefault, "qv+X8gozqF4">,
        Hle::Export::Func<&sceSystemServiceChangeMemoryClockToMultiMediaMode, "fOsE5pTieqY">,
        Hle::Export::Func<&sceSystemServiceChangeNumberOfGpuCu, "5MLppFJZyX4">,
        Hle::Export::Func<&sceSystemServiceChangeSamuClock, "lgTlIAEJ33M">,
        Hle::Export::Func<&sceSystemServiceChangeUvdClock, "BQUi7AW+2tQ">,
        Hle::Export::Func<&sceSystemServiceChangeVceClock, "fzguXBQzNvI">,
        Hle::Export::Func<&sceSystemServiceDisableMusicPlayer, "x1UB9bwDSOw">,
        Hle::Export::Func<&sceSystemServiceDisablePersonalEyeToEyeDistanceSetting, "Mr1IgQaRff0">,
        Hle::Export::Func<&sceSystemServiceDisableSuspendConfirmationDialog, "PQ+SjXAg3EM">,
        Hle::Export::Func<&sceSystemServiceEnablePersonalEyeToEyeDistanceSetting, "O3irWUQ2s-g">,
        Hle::Export::Func<&sceSystemServiceEnableSuspendConfirmationDialog, "Rn32O5PDlmo">,
        Hle::Export::Func<&sceSystemServiceGetAppFocusedAppStatus, "xjE7xLfrLUk">,
        Hle::Export::Func<&sceSystemServiceGetAppIdOfBigApp, "f4oDTxAJCHE">,
        Hle::Export::Func<&sceSystemServiceGetAppIdOfMiniApp, "BBSmGrxok5o">,
        Hle::Export::Func<&sceSystemServiceGetAppStatus, "t5ShV0jWEFE">,
        Hle::Export::Func<&sceSystemServiceGetAppType, "YLbhAXS20C0">,
        Hle::Export::Func<&sceSystemServiceGetDisplaySafeAreaInfo, "1n37q1Bvc5Y">,
        Hle::Export::Func<&sceSystemServiceGetEventForDaemon, "JFg3az5ITN4">,
        Hle::Export::Func<&sceSystemServiceGetGpuLoadEmulationMode, "4imyVMxX5-8">,
        Hle::Export::Func<&sceSystemServiceGetHdrToneMapLuminance, "mPpPxv5CZt4">,
        Hle::Export::Func<&sceSystemServiceGetLocalProcessStatusList, "ZNIuJjqdtgI">,
        Hle::Export::Func<&sceSystemServiceGetParentSocket, "UMIlrOlGNQU">,
        Hle::Export::Func<&sceSystemServiceGetParentSocketForPsmKit, "4ZYuSI8i2aM">,
        Hle::Export::Func<&sceSystemServiceGetPSButtonEvent, "gbUBqHCEgAI">,
        Hle::Export::Func<&sceSystemServiceGetRenderingMode, "jA629PcMCKU">,
        Hle::Export::Func<&sceSystemServiceGetStatus, "rPo6tV8D9bM">,
        Hle::Export::Func<&sceSystemServiceGetTitleWorkaroundInfo, "VrvpoJEoSSU">,
        Hle::Export::Func<&sceSystemServiceGetVersionNumberOfCameraCalibrationData, "s4OcLqLsKn0">,
        Hle::Export::Func<&sceSystemServiceHideSplashScreen, "Vo5V8KAwCmk">,
        Hle::Export::Func<&sceSystemServiceIsAppSuspended, "d-15YTCUMVU">,
        Hle::Export::Func<&sceSystemServiceIsBgmPlaying, "SYqaqLuQU6w">,
        Hle::Export::Func<&sceSystemServiceIsEyeToEyeDistanceAdjusted, "O4x1B7aXRYE">,
        Hle::Export::Func<&sceSystemServiceIsScreenSaverOn, "bMDbofWFNfQ">,
        Hle::Export::Func<&sceSystemServiceIsShellUiFgAndGameBgCpuMode, "KQFyDkgAjVs">,
        Hle::Export::Func<&sceSystemServiceKillApp, "N4RkyJh7FtA">,
        Hle::Export::Func<&sceSystemServiceKillLocalProcess, "6jpZY0WUwLM">,
        Hle::Export::Func<&sceSystemServiceKillLocalProcessForPsmKit, "7cTc7seJLfQ">,
        Hle::Export::Func<&sceSystemServiceLaunchApp, "l4FB3wNa-Ac">,
        Hle::Export::Func<&sceSystemServiceLaunchEventDetails, "wX9wVFaegaM">,
        Hle::Export::Func<&sceSystemServiceLaunchTournamentList, "G5AwzWnHxks">,
        Hle::Export::Func<&sceSystemServiceLaunchTournamentsTeamProfile, "wIc92b0x6hk">,
        Hle::Export::Func<&sceSystemServiceLaunchWebBrowser, "-+3hY+y8bNo">,
        Hle::Export::Func<&sceSystemServiceLoadExec, "JoBqSQt1yyA">,
        Hle::Export::Func<&sceSystemServiceNavigateToAnotherApp, "9ScDVErRRgw">,
        Hle::Export::Func<&sceSystemServiceNavigateToGoBack, "e4E3MIEAS2A">,
        Hle::Export::Func<&sceSystemServiceNavigateToGoBackWithValue, "ZeubLhPDitw">,
        Hle::Export::Func<&sceSystemServiceNavigateToGoHome, "x2-o9eBw3ZU">,
        Hle::Export::Func<&sceSystemServiceParamGetInt, "fZo48un7LK4">,
        Hle::Export::Func<&sceSystemServiceParamGetString, "SsC-m-S9JTA">,
        Hle::Export::Func<&sceSystemServicePowerTick, "XbbJC3E+L5M">,
        Hle::Export::Func<&sceSystemServiceRaiseExceptionLocalProcess, "2xenlv7M-UU">,
        Hle::Export::Func<&sceSystemServiceReceiveEvent, "656LMQSrg6U">,
        Hle::Export::Func<&sceSystemServiceReenableMusicPlayer, "9kPCz7Or+1Y">,
        Hle::Export::Func<&sceSystemServiceRegisterDaemon, "Pi3K47Xw0ss">,
        Hle::Export::Func<&sceSystemServiceReleaseFb0, "Oms065qIClY">,
        Hle::Export::Func<&sceSystemServiceReportAbnormalTermination, "3s8cHiCBKBE">);

    module.AddExports(
        "libSceSystemService", 1, "libSceSystemService",
        Hle::Export::Func<&sceSystemServiceRequestCameraCalibration, "3ZFpzcRqYsk">,
        Hle::Export::Func<&sceSystemServiceRequestToChangeRenderingMode, "P71fvnHyFTQ">,
        Hle::Export::Func<&sceSystemServiceResumeLocalProcess, "tMuzuZcUIcA">,
        Hle::Export::Func<&sceSystemServiceSetControllerFocusPermission, "DNE77sfNw5Y">,
        Hle::Export::Func<&sceSystemServiceSetGpuLoadEmulationMode, "eLWnPuja+Y8">,
        Hle::Export::Func<&sceSystemServiceSetOutOfVrPlayAreaFlag, "Xn-eH9-Fu60">,
        Hle::Export::Func<&sceSystemServiceSetOutOfVrPlayZoneWarning, "sgRPNJjrWjg">,
        Hle::Export::Func<&sceSystemServiceShowControllerSettings, "w9wlKcHrmm8">,
        Hle::Export::Func<&sceSystemServiceShowDisplaySafeAreaSettings, "tPfQU2pD4-M">,
        Hle::Export::Func<&sceSystemServiceShowEyeToEyeDistanceSetting, "f8eZvJ8hV6o">,
        Hle::Export::Func<&sceSystemServiceSuspendBackgroundApp, "vY1-RZtvvbk">,
        Hle::Export::Func<&sceSystemServiceSuspendLocalProcess, "kTiAx7e2zU4">,
        Hle::Export::Func<&sceSystemServiceTickVideoPlayback, "zlXqkzPY-ds">,
        Hle::Export::Func<&sceSystemServiceTurnOffScreenSaver, "vOhqz-IMiW4">,
        Hle::Export::Func<&Func_9031A344CB540F1A, "kDGjRMtUDxo">,
        Hle::Export::Func<&Func_A9D4CF2568EAB837, "qdTPJWjquDc">);

    module.AddExports("libSceSystemServiceWebApp", 1, "libSceSystemService",
                      Hle::Export::Func<&sceSystemServiceLaunchWebApp, "f34qn7XA3QE">,
                      Hle::Export::Func<&Func_B8495C766861FDCF, "uElcdmhh-c8">);

    module.AddExports("libSceSystemServiceDbg", 1, "libSceSystemService",
                      Hle::Export::Func<&sceSystemServiceGetDbgExecutablePath, "0TDfP7R4fiQ">);

    module.AddExports("libSceSystemServiceActivateHevc", 1, "libSceSystemService",
                      Hle::Export::Func<&sceSystemServiceActivateHevc, "+2uXfrrQCyk">,
                      Hle::Export::Func<&sceSystemServiceActivateHevcAbort, "VXA8STT529w">,
                      Hle::Export::Func<&sceSystemServiceActivateHevcGetStatus, "-9LzYPdangA">,
                      Hle::Export::Func<&sceSystemServiceActivateHevcInit, "BgjPgbXKYjE">,
                      Hle::Export::Func<&sceSystemServiceActivateHevcIsActivated, "2HHfdrT+rnQ">,
                      Hle::Export::Func<&sceSystemServiceActivateHevcStart, "E9FdusyklCA">,
                      Hle::Export::Func<&sceSystemServiceActivateHevcTerm, "tImUgGSSHpc">);

    module.AddExports("libSceSystemServiceActivateMpeg2", 1, "libSceSystemService",
                      Hle::Export::Func<&sceSystemServiceActivateMpeg2Abort, "F-nn3DvNKww">,
                      Hle::Export::Func<&sceSystemServiceActivateMpeg2GetStatus, "W-U8F5o2SHg">,
                      Hle::Export::Func<&sceSystemServiceActivateMpeg2Init, "PkRTWNBI4IQ">,
                      Hle::Export::Func<&sceSystemServiceActivateMpeg2IsActivated, "aVZb961bWBU">,
                      Hle::Export::Func<&sceSystemServiceActivateMpeg2Start, "-7zMNJ1Ap1c">,
                      Hle::Export::Func<&sceSystemServiceActivateMpeg2Term, "JjIspXDbL6o">);

    module.AddExports(
        "libSceSystemStateMgr", 1, "libSceSystemService",
        Hle::Export::Func<&sceSystemStateMgrCancelShutdownTimer, "eBFzDYThras">,
        Hle::Export::Func<&sceSystemStateMgrEnterMediaPlaybackMode, "Ap5dJ0zHRVY">,
        Hle::Export::Func<&sceSystemStateMgrEnterStandby, "Laac0S4FuhE">,
        Hle::Export::Func<&sceSystemStateMgrExtendShutdownTimer, "rSquvOtwQmk">,
        Hle::Export::Func<&sceSystemStateMgrExtendShutdownTimerForPostAutoUpdateProcess,
                          "FzjISMWw5Xg">,
        Hle::Export::Func<&sceSystemStateMgrGetCurrentState, "ze0ky5Q1yE8">,
        Hle::Export::Func<&sceSystemStateMgrGetTriggerCode, "wlxvESTUplk">,
        Hle::Export::Func<&sceSystemStateMgrIsBdDriveReady, "cmjuYpVujQs">,
        Hle::Export::Func<&sceSystemStateMgrIsGpuPerformanceNormal, "texLPLDXDso">,
        Hle::Export::Func<&sceSystemStateMgrIsShellUIShutdownInProgress, "asLBe0esmIY">,
        Hle::Export::Func<&sceSystemStateMgrIsStandbyModeEnabled, "j3IrOCL+DmM">,
        Hle::Export::Func<&sceSystemStateMgrLeaveMediaPlaybackMode, "88y5DztlXBE">,
        Hle::Export::Func<&sceSystemStateMgrNotifySystemSuspendResumeProgress, "H2f6ZwIqLJg">,
        Hle::Export::Func<&sceSystemStateMgrReboot, "uR1wFHXX1XQ">,
        Hle::Export::Func<&sceSystemStateMgrSendCecOneTouchPlayCommand, "gPx1b36zyMY">,
        Hle::Export::Func<&sceSystemStateMgrStartRebootTimer, "PcJ5DLzZXSs">,
        Hle::Export::Func<&sceSystemStateMgrStartShutdownTimer, "7qf7mhzOQPo">,
        Hle::Export::Func<&sceSystemStateMgrStartStadbyTimer, "ZwhQSHTqGpE">,
        Hle::Export::Func<&sceSystemStateMgrStartVshAutoUpdateTimer, "YWftBq50hcA">,
        Hle::Export::Func<&sceSystemStateMgrTickMusicPlayback, "ypl-BoZZKOM">,
        Hle::Export::Func<&sceSystemStateMgrTickPartyChat, "GvqPsPX4EUI">,
        Hle::Export::Func<&sceSystemStateMgrTurnOff, "gK3EX6ZKtKc">,
        Hle::Export::Func<&sceSystemStateMgrVshAutoUpdate, "U1dZXAjkBVo">,
        Hle::Export::Func<&sceSystemStateMgrWaitVshAutoUpdateVerifyDone, "geg26leOsvw">,
        Hle::Export::Func<&sceSystemStateMgrWakeUp, "6gtqLPVTdJY">,
        Hle::Export::Func<&Func_89F262179C22B49E, "ifJiF5witJ4">,
        Hle::Export::Func<&Func_AC8A8FAB4A1696B8, "rIqPq0oWlrg">);

    module.AddExports("libSceSystemServiceAppLaunchLink", 1, "libSceSystemService",
                      Hle::Export::Func<&sceSystemServiceInvokeAppLaunchLink, "rTa0Vp-4nKA">);

    module.AddExports(
        "libSceSystemServiceClosedCaption", 1, "libSceSystemService",
        Hle::Export::Func<&sceSystemServiceShowClosedCaptionAdvancedSettings, "uhD7g7zXIQo">,
        Hle::Export::Func<&sceSystemServiceShowClosedCaptionSettings, "5W6LurzMZaY">);

    module.AddExports(
        "libSceSystemServiceEyeToEyeDistance", 1, "libSceSystemService",
        Hle::Export::Func<&sceSystemServiceDisablePersonalEyeToEyeDistanceSetting, "Mr1IgQaRff0">,
        Hle::Export::Func<&sceSystemServiceEnablePersonalEyeToEyeDistanceSetting, "O3irWUQ2s-g">);

    module.AddExports("libSceSystemServicePowerSaveLevel", 1, "libSceSystemService",
                      Hle::Export::Func<&sceSystemServiceSetPowerSaveLevel, "nT-7-iG55M8">);

    module.AddExports("libSceSystemServiceForShellCoreOnly", 1, "libSceSystemService",
                      Hle::Export::Func<&sceSystemServiceInitializeForShellCore, "gD4wh2+nuuU">);

    module.AddExports("libSceSystemServicePadspkRouting", 1, "libSceSystemService",
                      Hle::Export::Func<&Func_7C1183FC73629929, "fBGD-HNimSk">);

    module.AddExports("libSceSystemServicePartyVoice", 1, "libSceSystemService",
                      Hle::Export::Func<&sceSystemServiceDisablePartyVoice, "45QrFvUkrjg">,
                      Hle::Export::Func<&sceSystemServiceReenablePartyVoice, "hU3bSlF2OKs">);

    module.AddExports(
        "libSceSystemServicePlatformPrivacy", 1, "libSceSystemService",
        Hle::Export::Func<&sceSystemServiceGetPlatformPrivacyDefinitionData, "5u2WeL-PR2w">,
        Hle::Export::Func<&sceSystemServiceGetPlatformPrivacyDefinitionVersion, "t5K+IeMVD1Q">,
        Hle::Export::Func<&sceSystemServiceGetPlatformPrivacySetting, "hvoLYhc4cq0">);

    module.AddExports("libSceSystemServiceSuspend", 1, "libSceSystemService",
                      Hle::Export::Func<&sceSystemServiceDeclareReadyForSuspend, "EqcPA3ugRP8">,
                      Hle::Export::Func<&sceSystemServiceDisableSuspendNotification, "Mi0qwCb+rvo">,
                      Hle::Export::Func<&sceSystemServiceEnableSuspendNotification, "a5Kjjq6HgcU">);

    module.AddExports("libSceSystemServicePowerControl", 1, "libSceSystemService",
                      Hle::Export::Func<&sceSystemServiceRequestPowerOff, "d4imyunHryo">,
                      Hle::Export::Func<&sceSystemServiceRequestReboot, "oEJqGsNtFIw">);

    module.AddExports("libSceSystemServicePs2Emu", 1, "libSceSystemService",
                      Hle::Export::Func<&sceSystemServiceAddLocalProcessForPs2Emu, "tIdXUhSLyOU">,
                      Hle::Export::Func<&sceSystemServiceGetParentSocketForPs2Emu, "qhPJ1EfqLjQ">,
                      Hle::Export::Func<&sceSystemServiceKillLocalProcessForPs2Emu, "fKqJTnoZ8C8">,
                      Hle::Export::Func<&sceSystemServiceShowImposeMenuForPs2Emu, "YtDk7X3FF08">);

    module.AddExports("libSceSystemServiceVideoToken", 1, "libSceSystemService",
                      Hle::Export::Func<&sceSystemServiceSaveVideoToken, "DILuzcvXjGQ">);

    module.AddExports("libSceSystemServicePsmKit", 1, "libSceSystemService",
                      Hle::Export::Func<&sceSystemServiceAddLocalProcessForPsmKit, "cltshBrDLC0">,
                      Hle::Export::Func<&sceSystemServiceGetParentSocketForPsmKit, "4ZYuSI8i2aM">,
                      Hle::Export::Func<&sceSystemServiceKillLocalProcessForPsmKit, "7cTc7seJLfQ">);

    module.AddExports("libSceSystemServiceStore", 1, "libSceSystemService",
                      Hle::Export::Func<&sceSystemServiceLaunchStore, "Zj5FGJQPFxs">);

    module.AddExports("libSceSystemServiceTelemetry", 1, "libSceSystemService",
                      Hle::Export::Func<&sceSystemServiceTelemetrySetData, "3nn7rnOdt1g">);

    module.AddExports("libSceSystemServiceTournamentMlg", 1, "libSceSystemService",
                      Hle::Export::Func<&sceSystemServiceLaunchTournamentList, "G5AwzWnHxks">,
                      Hle::Export::Func<&Func_C67FC780F5B6F71E, "xn-HgPW29x4">);

    module.AddExports("libSceSystemServiceUdsApp", 1, "libSceSystemService",
                      Hle::Export::Func<&sceSystemServiceLaunchUdsApp, "YNoDjc1BPJI">);

    module.AddExports(
        "libSceSystemServiceVideoServiceWebApp", 1, "libSceSystemService",
        Hle::Export::Func<&sceSystemServiceLoadExecVideoServiceWebApp, "AmTvo3RT5ss">);

    module.AddExports("libSceSystemServiceVoiceRecognition", 1, "libSceSystemService",
                      Hle::Export::Func<&sceSystemServiceDisableVoiceRecognition, "d3OnoKtNjGg">,
                      Hle::Export::Func<&sceSystemServiceReenableVoiceRecognition, "c-aFKhn74h0">);

    module.AddExports("libSceSystemServiceWebBrowser", 1, "libSceSystemService",
                      Hle::Export::Func<&sceSystemServiceLaunchWebBrowser, "-+3hY+y8bNo">);

    module.AddExports("libSceSystemServiceYouTubeAccountLinkStatus", 1, "libSceSystemService",
                      Hle::Export::Func<&Func_6B1CDB955F0EBD65, "axzblV8OvWU">,
                      Hle::Export::Func<&Func_CB5E885E225F69F0, "y16IXiJfafA">);
};

} // namespace Libraries::SystemService
