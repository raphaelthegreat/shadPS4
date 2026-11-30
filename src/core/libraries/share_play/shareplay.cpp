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
    module.AddExports("libSceSharePlay", 1, "libSceSharePlay",
                      Hle::Export::Func<&sceSharePlayCrashDaemon, "ggnCfalLU-8">,
                      Hle::Export::Func<&sceSharePlayGetCurrentConnectionInfo, "OOrLKB0bSDs">,
                      Hle::Export::Func<&sceSharePlayGetCurrentConnectionInfoA, "+MCXJlWdi+s">,
                      Hle::Export::Func<&sceSharePlayGetCurrentInfo, "vUMkWXQff3w">,
                      Hle::Export::Func<&sceSharePlayGetEvent, "Md7Mdkr8LBc">,
                      Hle::Export::Func<&sceSharePlayInitialize, "isruqthpYcw">,
                      Hle::Export::Func<&sceSharePlayNotifyDialogOpen, "9zwJpai7jGc">,
                      Hle::Export::Func<&sceSharePlayNotifyForceCloseForCdlg, "VUW2V9cUTP4">,
                      Hle::Export::Func<&sceSharePlayNotifyOpenQuickMenu, "XL0WwUJoQPg">,
                      Hle::Export::Func<&sceSharePlayResumeScreenForCdlg, "6-1fKaa5HlY">,
                      Hle::Export::Func<&sceSharePlayServerLock, "U28jAuLHj6c">,
                      Hle::Export::Func<&sceSharePlayServerUnLock, "3Oaux9ITEtY">,
                      Hle::Export::Func<&sceSharePlaySetMode, "QZy+KmyqKPU">,
                      Hle::Export::Func<&sceSharePlaySetProhibition, "co2NCj--pnc">,
                      Hle::Export::Func<&sceSharePlaySetProhibitionModeWithAppId, "KADsbjNCgPo">,
                      Hle::Export::Func<&sceSharePlayStartStandby, "-F6NddfUsa4">,
                      Hle::Export::Func<&sceSharePlayStartStreaming, "rWVNHNnEx6g">,
                      Hle::Export::Func<&sceSharePlayStopStandby, "zEDkUWLVwFI">,
                      Hle::Export::Func<&sceSharePlayStopStreaming, "aGlema+JxUU">,
                      Hle::Export::Func<&sceSharePlayTerminate, "UaLjloJinow">,
                      Hle::Export::Func<&Func_2E93C0EA6A6B67C4, "LpPA6mprZ8Q">,
                      Hle::Export::Func<&Func_C1C236728D88E177, "wcI2co2I4Xc">,
                      Hle::Export::Func<&Func_E9E80C474781F115, "6egMR0eB8RU">,
                      Hle::Export::Func<&Func_F3DD6199DA15ED44, "891hmdoV7UQ">);

    module.AddExports("libSceSharePlayCompat", 1, "libSceSharePlay",
                      Hle::Export::Func<&sceSharePlayGetCurrentConnectionInfo, "OOrLKB0bSDs">);
};

} // namespace Libraries::SharePlay