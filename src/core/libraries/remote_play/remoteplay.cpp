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
    auto& libSceRemoteplay = module.AddLibrary("libSceRemoteplay", 1, "libSceRemoteplay");
    LIB_FUNCTION(libSceRemoteplay, "xQeIryTX7dY", sceRemoteplayApprove);
    LIB_FUNCTION(libSceRemoteplay, "IYZ+Mu+8tPo", sceRemoteplayChangeEnterKey);
    LIB_FUNCTION(libSceRemoteplay, "ZYUsJtcAnqA", sceRemoteplayClearAllRegistData);
    LIB_FUNCTION(libSceRemoteplay, "cCheyCbF7qw", sceRemoteplayClearConnectHistory);
    LIB_FUNCTION(libSceRemoteplay, "tPYT-kGbZh8", sceRemoteplayConfirmDeviceRegist);
    LIB_FUNCTION(libSceRemoteplay, "6Lg4BNleJWc", sceRemoteplayDisconnect);
    LIB_FUNCTION(libSceRemoteplay, "j98LdSGy4eY", sceRemoteplayGeneratePinCode);
    LIB_FUNCTION(libSceRemoteplay, "L+cL-M-DP3w", sceRemoteplayGetApMode);
    LIB_FUNCTION(libSceRemoteplay, "g4K51cY+PEw", sceRemoteplayGetConnectHistory);
    LIB_FUNCTION(libSceRemoteplay, "g3PNjYKWqnQ", sceRemoteplayGetConnectionStatus);
    LIB_FUNCTION(libSceRemoteplay, "3eBNV9A0BUM", sceRemoteplayGetConnectUserId);
    LIB_FUNCTION(libSceRemoteplay, "ufesWMVX6iU", sceRemoteplayGetMbusDeviceInfo);
    LIB_FUNCTION(libSceRemoteplay, "DxU4JGh4S2k", sceRemoteplayGetOperationStatus);
    LIB_FUNCTION(libSceRemoteplay, "n5OxFJEvPlc", sceRemoteplayGetRemoteplayStatus);
    LIB_FUNCTION(libSceRemoteplay, "Cekhs6LSHC0", sceRemoteplayGetRpMode);
    LIB_FUNCTION(libSceRemoteplay, "ig1ocbR7Ptw", sceRemoteplayImeClose);
    LIB_FUNCTION(libSceRemoteplay, "gV9-8cJPM3I", sceRemoteplayImeFilterResult);
    LIB_FUNCTION(libSceRemoteplay, "cMk57DZXe6c", sceRemoteplayImeGetEvent);
    LIB_FUNCTION(libSceRemoteplay, "-gwkQpOCl68", sceRemoteplayImeNotify);
    LIB_FUNCTION(libSceRemoteplay, "58v9tSlRxc8", sceRemoteplayImeNotifyEventResult);
    LIB_FUNCTION(libSceRemoteplay, "C3r2zT5ebMg", sceRemoteplayImeOpen);
    LIB_FUNCTION(libSceRemoteplay, "oB730zwoz0s", sceRemoteplayImeSetCaret);
    LIB_FUNCTION(libSceRemoteplay, "rOTg1Nljp8w", sceRemoteplayImeSetText);
    LIB_FUNCTION(libSceRemoteplay, "k1SwgkMSOM8", sceRemoteplayInitialize);
    LIB_FUNCTION(libSceRemoteplay, "R8RZC1ZIkzU", sceRemoteplayIsRemoteOskReady);
    LIB_FUNCTION(libSceRemoteplay, "uYhiELUtLgA", sceRemoteplayIsRemotePlaying);
    LIB_FUNCTION(libSceRemoteplay, "d-BBSEq1nfc", sceRemoteplayNotifyMbusDeviceRegistComplete);
    LIB_FUNCTION(libSceRemoteplay, "Yytq7NE38R8", sceRemoteplayNotifyNpPushWakeup);
    LIB_FUNCTION(libSceRemoteplay, "Wg-w8xjMZA4", sceRemoteplayNotifyPinCodeError);
    LIB_FUNCTION(libSceRemoteplay, "yheulqylKwI", sceRemoteplayNotifyUserDelete);
    LIB_FUNCTION(libSceRemoteplay, "t5ZvUiZ1hpE", sceRemoteplayPrintAllRegistData);
    LIB_FUNCTION(libSceRemoteplay, "mrNh78tBpmg", sceRemoteplayProhibit);
    LIB_FUNCTION(libSceRemoteplay, "7QLrixwVHcU", sceRemoteplayProhibitStreaming);
    LIB_FUNCTION(libSceRemoteplay, "-ThIlThsN80", sceRemoteplayServerLock);
    LIB_FUNCTION(libSceRemoteplay, "0Z-Pm5rZJOI", sceRemoteplayServerUnLock);
    LIB_FUNCTION(libSceRemoteplay, "xSrhtSLIjOc", sceRemoteplaySetApMode);
    LIB_FUNCTION(libSceRemoteplay, "5-2agAeaE+c", sceRemoteplaySetLogLevel);
    LIB_FUNCTION(libSceRemoteplay, "Rf0XMVR7xPw", sceRemoteplaySetProhibition);
    LIB_FUNCTION(libSceRemoteplay, "n4l3FTZtNQM", sceRemoteplaySetProhibitionForVsh);
    LIB_FUNCTION(libSceRemoteplay, "-BPcEQ1w8xc", sceRemoteplaySetRpMode);
    LIB_FUNCTION(libSceRemoteplay, "BOwybKVa3Do", sceRemoteplayTerminate);
    LIB_FUNCTION(libSceRemoteplay, "HV7jZe1frbM", Func_1D5EE365ED5FADB3);
};

} // namespace Libraries::Remoteplay