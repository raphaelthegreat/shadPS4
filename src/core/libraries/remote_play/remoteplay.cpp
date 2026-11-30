// SPDX-FileCopyrightText: Copyright 2024 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include "remoteplay.h"

#include "common/logging/log.h"
#include "core/libraries/error_codes.h"
#include "core/libraries/libs.h"

namespace Libraries::Remoteplay {

int PS4_SYSV_ABI sceRemoteplayApprove() {
    LOG_ERROR(Lib_Remoteplay, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceRemoteplayChangeEnterKey() {
    LOG_ERROR(Lib_Remoteplay, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceRemoteplayClearAllRegistData() {
    LOG_ERROR(Lib_Remoteplay, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceRemoteplayClearConnectHistory() {
    LOG_ERROR(Lib_Remoteplay, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceRemoteplayConfirmDeviceRegist() {
    LOG_ERROR(Lib_Remoteplay, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceRemoteplayDisconnect() {
    LOG_ERROR(Lib_Remoteplay, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceRemoteplayGeneratePinCode() {
    LOG_ERROR(Lib_Remoteplay, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceRemoteplayGetApMode() {
    LOG_ERROR(Lib_Remoteplay, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceRemoteplayGetConnectHistory() {
    LOG_ERROR(Lib_Remoteplay, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceRemoteplayGetConnectionStatus(
    Libraries::UserService::OrbisUserServiceUserId userId, int* pStatus) {
    *pStatus = ORBIS_REMOTEPLAY_CONNECTION_STATUS_DISCONNECT;
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceRemoteplayGetConnectUserId() {
    LOG_ERROR(Lib_Remoteplay, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceRemoteplayGetMbusDeviceInfo() {
    LOG_ERROR(Lib_Remoteplay, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceRemoteplayGetOperationStatus() {
    LOG_ERROR(Lib_Remoteplay, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceRemoteplayGetRemoteplayStatus() {
    LOG_ERROR(Lib_Remoteplay, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceRemoteplayGetRpMode() {
    LOG_ERROR(Lib_Remoteplay, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceRemoteplayImeClose() {
    LOG_ERROR(Lib_Remoteplay, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceRemoteplayImeFilterResult() {
    LOG_ERROR(Lib_Remoteplay, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceRemoteplayImeGetEvent() {
    LOG_ERROR(Lib_Remoteplay, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceRemoteplayImeNotify() {
    LOG_ERROR(Lib_Remoteplay, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceRemoteplayImeNotifyEventResult() {
    LOG_ERROR(Lib_Remoteplay, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceRemoteplayImeOpen() {
    LOG_ERROR(Lib_Remoteplay, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceRemoteplayImeSetCaret() {
    LOG_ERROR(Lib_Remoteplay, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceRemoteplayImeSetText() {
    LOG_ERROR(Lib_Remoteplay, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceRemoteplayInitialize() {
    LOG_ERROR(Lib_Remoteplay, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceRemoteplayIsRemoteOskReady() {
    LOG_ERROR(Lib_Remoteplay, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceRemoteplayIsRemotePlaying() {
    LOG_ERROR(Lib_Remoteplay, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceRemoteplayNotifyMbusDeviceRegistComplete() {
    LOG_ERROR(Lib_Remoteplay, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceRemoteplayNotifyNpPushWakeup() {
    LOG_ERROR(Lib_Remoteplay, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceRemoteplayNotifyPinCodeError() {
    LOG_ERROR(Lib_Remoteplay, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceRemoteplayNotifyUserDelete() {
    LOG_ERROR(Lib_Remoteplay, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceRemoteplayPrintAllRegistData() {
    LOG_ERROR(Lib_Remoteplay, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceRemoteplayProhibit() {
    LOG_ERROR(Lib_Remoteplay, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceRemoteplayProhibitStreaming() {
    LOG_ERROR(Lib_Remoteplay, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceRemoteplayServerLock() {
    LOG_ERROR(Lib_Remoteplay, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceRemoteplayServerUnLock() {
    LOG_ERROR(Lib_Remoteplay, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceRemoteplaySetApMode() {
    LOG_ERROR(Lib_Remoteplay, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceRemoteplaySetLogLevel() {
    LOG_ERROR(Lib_Remoteplay, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceRemoteplaySetProhibition() {
    LOG_ERROR(Lib_Remoteplay, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceRemoteplaySetProhibitionForVsh() {
    LOG_ERROR(Lib_Remoteplay, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceRemoteplaySetRpMode() {
    LOG_ERROR(Lib_Remoteplay, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceRemoteplayTerminate() {
    LOG_ERROR(Lib_Remoteplay, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI Func_1D5EE365ED5FADB3() {
    LOG_ERROR(Lib_Remoteplay, "(STUBBED) called");
    return ORBIS_OK;
}

void RegisterLib(HleModuleDefinition& module) {
    module.AddExports(
        "libSceRemoteplay", 1, "libSceRemoteplay",
        Hle::Export::Func<&sceRemoteplayApprove, "xQeIryTX7dY">,
        Hle::Export::Func<&sceRemoteplayChangeEnterKey, "IYZ+Mu+8tPo">,
        Hle::Export::Func<&sceRemoteplayClearAllRegistData, "ZYUsJtcAnqA">,
        Hle::Export::Func<&sceRemoteplayClearConnectHistory, "cCheyCbF7qw">,
        Hle::Export::Func<&sceRemoteplayConfirmDeviceRegist, "tPYT-kGbZh8">,
        Hle::Export::Func<&sceRemoteplayDisconnect, "6Lg4BNleJWc">,
        Hle::Export::Func<&sceRemoteplayGeneratePinCode, "j98LdSGy4eY">,
        Hle::Export::Func<&sceRemoteplayGetApMode, "L+cL-M-DP3w">,
        Hle::Export::Func<&sceRemoteplayGetConnectHistory, "g4K51cY+PEw">,
        Hle::Export::Func<&sceRemoteplayGetConnectionStatus, "g3PNjYKWqnQ">,
        Hle::Export::Func<&sceRemoteplayGetConnectUserId, "3eBNV9A0BUM">,
        Hle::Export::Func<&sceRemoteplayGetMbusDeviceInfo, "ufesWMVX6iU">,
        Hle::Export::Func<&sceRemoteplayGetOperationStatus, "DxU4JGh4S2k">,
        Hle::Export::Func<&sceRemoteplayGetRemoteplayStatus, "n5OxFJEvPlc">,
        Hle::Export::Func<&sceRemoteplayGetRpMode, "Cekhs6LSHC0">,
        Hle::Export::Func<&sceRemoteplayImeClose, "ig1ocbR7Ptw">,
        Hle::Export::Func<&sceRemoteplayImeFilterResult, "gV9-8cJPM3I">,
        Hle::Export::Func<&sceRemoteplayImeGetEvent, "cMk57DZXe6c">,
        Hle::Export::Func<&sceRemoteplayImeNotify, "-gwkQpOCl68">,
        Hle::Export::Func<&sceRemoteplayImeNotifyEventResult, "58v9tSlRxc8">,
        Hle::Export::Func<&sceRemoteplayImeOpen, "C3r2zT5ebMg">,
        Hle::Export::Func<&sceRemoteplayImeSetCaret, "oB730zwoz0s">,
        Hle::Export::Func<&sceRemoteplayImeSetText, "rOTg1Nljp8w">,
        Hle::Export::Func<&sceRemoteplayInitialize, "k1SwgkMSOM8">,
        Hle::Export::Func<&sceRemoteplayIsRemoteOskReady, "R8RZC1ZIkzU">,
        Hle::Export::Func<&sceRemoteplayIsRemotePlaying, "uYhiELUtLgA">,
        Hle::Export::Func<&sceRemoteplayNotifyMbusDeviceRegistComplete, "d-BBSEq1nfc">,
        Hle::Export::Func<&sceRemoteplayNotifyNpPushWakeup, "Yytq7NE38R8">,
        Hle::Export::Func<&sceRemoteplayNotifyPinCodeError, "Wg-w8xjMZA4">,
        Hle::Export::Func<&sceRemoteplayNotifyUserDelete, "yheulqylKwI">,
        Hle::Export::Func<&sceRemoteplayPrintAllRegistData, "t5ZvUiZ1hpE">,
        Hle::Export::Func<&sceRemoteplayProhibit, "mrNh78tBpmg">,
        Hle::Export::Func<&sceRemoteplayProhibitStreaming, "7QLrixwVHcU">,
        Hle::Export::Func<&sceRemoteplayServerLock, "-ThIlThsN80">,
        Hle::Export::Func<&sceRemoteplayServerUnLock, "0Z-Pm5rZJOI">,
        Hle::Export::Func<&sceRemoteplaySetApMode, "xSrhtSLIjOc">,
        Hle::Export::Func<&sceRemoteplaySetLogLevel, "5-2agAeaE+c">,
        Hle::Export::Func<&sceRemoteplaySetProhibition, "Rf0XMVR7xPw">,
        Hle::Export::Func<&sceRemoteplaySetProhibitionForVsh, "n4l3FTZtNQM">,
        Hle::Export::Func<&sceRemoteplaySetRpMode, "-BPcEQ1w8xc">,
        Hle::Export::Func<&sceRemoteplayTerminate, "BOwybKVa3Do">,
        Hle::Export::Func<&Func_1D5EE365ED5FADB3, "HV7jZe1frbM">);
};

} // namespace Libraries::Remoteplay