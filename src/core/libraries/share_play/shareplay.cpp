// SPDX-FileCopyrightText: Copyright 2024-2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include "shareplay.h"

#include <cstring>
#include "common/logging/log.h"
#include "core/libraries/error_codes.h"
#include "core/libraries/libs.h"

namespace Libraries::SharePlay {

int PS4_SYSV_ABI sceSharePlayCrashDaemon() {
    LOG_ERROR(Lib_SharePlay, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSharePlayGetCurrentConnectionInfo(OrbisSharePlayConnectionInfo* pInfo) {
    if (!pInfo) {
        return ORBIS_SHARE_PLAY_ERROR_INVALID_ARGUMENT;
    }
    std::memset(pInfo, 0, sizeof(*pInfo));
    pInfo->status = ORBIS_SHARE_PLAY_CONNECTION_STATUS_DORMANT;
    LOG_DEBUG(Lib_SharePlay, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSharePlayGetCurrentConnectionInfoA(OrbisSharePlayConnectionInfoA* pInfo) {
    if (!pInfo) {
        return ORBIS_SHARE_PLAY_ERROR_INVALID_ARGUMENT;
    }
    std::memset(pInfo, 0, sizeof(*pInfo));
    pInfo->status = ORBIS_SHARE_PLAY_CONNECTION_STATUS_DORMANT;
    LOG_DEBUG(Lib_SharePlay, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSharePlayGetCurrentInfo() {
    LOG_ERROR(Lib_SharePlay, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSharePlayGetEvent() {
    LOG_ERROR(Lib_SharePlay, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSharePlayInitialize() {
    LOG_ERROR(Lib_SharePlay, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSharePlayNotifyDialogOpen() {
    LOG_ERROR(Lib_SharePlay, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSharePlayNotifyForceCloseForCdlg() {
    LOG_ERROR(Lib_SharePlay, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSharePlayNotifyOpenQuickMenu() {
    LOG_ERROR(Lib_SharePlay, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSharePlayResumeScreenForCdlg() {
    LOG_ERROR(Lib_SharePlay, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSharePlayServerLock() {
    LOG_ERROR(Lib_SharePlay, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSharePlayServerUnLock() {
    LOG_ERROR(Lib_SharePlay, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSharePlaySetMode() {
    LOG_ERROR(Lib_SharePlay, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSharePlaySetProhibition() {
    LOG_ERROR(Lib_SharePlay, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSharePlaySetProhibitionModeWithAppId() {
    LOG_ERROR(Lib_SharePlay, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSharePlayStartStandby() {
    LOG_ERROR(Lib_SharePlay, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSharePlayStartStreaming() {
    LOG_ERROR(Lib_SharePlay, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSharePlayStopStandby() {
    LOG_ERROR(Lib_SharePlay, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSharePlayStopStreaming() {
    LOG_ERROR(Lib_SharePlay, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSharePlayTerminate() {
    LOG_ERROR(Lib_SharePlay, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI Func_2E93C0EA6A6B67C4() {
    LOG_ERROR(Lib_SharePlay, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI Func_C1C236728D88E177() {
    LOG_ERROR(Lib_SharePlay, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI Func_E9E80C474781F115() {
    LOG_ERROR(Lib_SharePlay, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI Func_F3DD6199DA15ED44() {
    LOG_ERROR(Lib_SharePlay, "(STUBBED) called");
    return ORBIS_OK;
}

void RegisterLib(HleModuleDefinition& module) {
    auto& libSceSharePlay = module.AddLibrary("libSceSharePlay", 1, "libSceSharePlay");
    auto& libSceSharePlayCompat = module.AddLibrary("libSceSharePlayCompat", 1, "libSceSharePlay");
    LIB_FUNCTION(libSceSharePlay, "ggnCfalLU-8", sceSharePlayCrashDaemon);
    LIB_FUNCTION(libSceSharePlay, "OOrLKB0bSDs", sceSharePlayGetCurrentConnectionInfo);
    LIB_FUNCTION(libSceSharePlay, "+MCXJlWdi+s", sceSharePlayGetCurrentConnectionInfoA);
    LIB_FUNCTION(libSceSharePlay, "vUMkWXQff3w", sceSharePlayGetCurrentInfo);
    LIB_FUNCTION(libSceSharePlay, "Md7Mdkr8LBc", sceSharePlayGetEvent);
    LIB_FUNCTION(libSceSharePlay, "isruqthpYcw", sceSharePlayInitialize);
    LIB_FUNCTION(libSceSharePlay, "9zwJpai7jGc", sceSharePlayNotifyDialogOpen);
    LIB_FUNCTION(libSceSharePlay, "VUW2V9cUTP4", sceSharePlayNotifyForceCloseForCdlg);
    LIB_FUNCTION(libSceSharePlay, "XL0WwUJoQPg", sceSharePlayNotifyOpenQuickMenu);
    LIB_FUNCTION(libSceSharePlay, "6-1fKaa5HlY", sceSharePlayResumeScreenForCdlg);
    LIB_FUNCTION(libSceSharePlay, "U28jAuLHj6c", sceSharePlayServerLock);
    LIB_FUNCTION(libSceSharePlay, "3Oaux9ITEtY", sceSharePlayServerUnLock);
    LIB_FUNCTION(libSceSharePlay, "QZy+KmyqKPU", sceSharePlaySetMode);
    LIB_FUNCTION(libSceSharePlay, "co2NCj--pnc", sceSharePlaySetProhibition);
    LIB_FUNCTION(libSceSharePlay, "KADsbjNCgPo", sceSharePlaySetProhibitionModeWithAppId);
    LIB_FUNCTION(libSceSharePlay, "-F6NddfUsa4", sceSharePlayStartStandby);
    LIB_FUNCTION(libSceSharePlay, "rWVNHNnEx6g", sceSharePlayStartStreaming);
    LIB_FUNCTION(libSceSharePlay, "zEDkUWLVwFI", sceSharePlayStopStandby);
    LIB_FUNCTION(libSceSharePlay, "aGlema+JxUU", sceSharePlayStopStreaming);
    LIB_FUNCTION(libSceSharePlay, "UaLjloJinow", sceSharePlayTerminate);
    LIB_FUNCTION(libSceSharePlay, "LpPA6mprZ8Q", Func_2E93C0EA6A6B67C4);
    LIB_FUNCTION(libSceSharePlay, "wcI2co2I4Xc", Func_C1C236728D88E177);
    LIB_FUNCTION(libSceSharePlay, "6egMR0eB8RU", Func_E9E80C474781F115);
    LIB_FUNCTION(libSceSharePlay, "891hmdoV7UQ", Func_F3DD6199DA15ED44);
    LIB_FUNCTION(libSceSharePlayCompat, "OOrLKB0bSDs", sceSharePlayGetCurrentConnectionInfo);
};

} // namespace Libraries::SharePlay