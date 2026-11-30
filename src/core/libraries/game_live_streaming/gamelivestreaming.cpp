// SPDX-FileCopyrightText: Copyright 2024 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include "gamelivestreaming.h"

#include "common/logging/log.h"
#include "core/libraries/error_codes.h"
#include "core/libraries/libs.h"

namespace Libraries::GameLiveStreaming {

int PS4_SYSV_ABI sceGameLiveStreamingStartDebugBroadcast() {
    LOG_ERROR(Lib_GameLiveStreaming, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceGameLiveStreamingStopDebugBroadcast() {
    LOG_ERROR(Lib_GameLiveStreaming, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceGameLiveStreamingApplySocialFeedbackMessageFilter() {
    LOG_ERROR(Lib_GameLiveStreaming, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceGameLiveStreamingCheckCallback() {
    LOG_ERROR(Lib_GameLiveStreaming, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceGameLiveStreamingClearPresetSocialFeedbackCommands() {
    LOG_ERROR(Lib_GameLiveStreaming, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceGameLiveStreamingClearSocialFeedbackMessages() {
    LOG_ERROR(Lib_GameLiveStreaming, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceGameLiveStreamingClearSpoilerTag() {
    LOG_ERROR(Lib_GameLiveStreaming, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceGameLiveStreamingEnableLiveStreaming() {
    LOG_ERROR(Lib_GameLiveStreaming, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceGameLiveStreamingEnableSocialFeedback() {
    LOG_ERROR(Lib_GameLiveStreaming, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceGameLiveStreamingGetCurrentBroadcastScreenLayout() {
    LOG_ERROR(Lib_GameLiveStreaming, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceGameLiveStreamingGetCurrentStatus(OrbisGameLiveStreamingStatus* status) {
    memset(status, 0, sizeof(*status));
    status->isOnAir = false;
    LOG_DEBUG(Lib_GameLiveStreaming, "(STUBBED) called userid = {}", status->userId);
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceGameLiveStreamingGetCurrentStatus2() {
    LOG_ERROR(Lib_GameLiveStreaming, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceGameLiveStreamingGetProgramInfo() {
    LOG_ERROR(Lib_GameLiveStreaming, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceGameLiveStreamingGetSocialFeedbackMessages() {
    LOG_ERROR(Lib_GameLiveStreaming, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceGameLiveStreamingGetSocialFeedbackMessagesCount() {
    LOG_ERROR(Lib_GameLiveStreaming, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceGameLiveStreamingInitialize() {
    LOG_ERROR(Lib_GameLiveStreaming, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceGameLiveStreamingLaunchLiveViewer() {
    LOG_ERROR(Lib_GameLiveStreaming, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceGameLiveStreamingLaunchLiveViewerA() {
    LOG_ERROR(Lib_GameLiveStreaming, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceGameLiveStreamingPermitLiveStreaming() {
    LOG_ERROR(Lib_GameLiveStreaming, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceGameLiveStreamingPermitServerSideRecording() {
    LOG_ERROR(Lib_GameLiveStreaming, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceGameLiveStreamingPostSocialMessage() {
    LOG_ERROR(Lib_GameLiveStreaming, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceGameLiveStreamingRegisterCallback() {
    LOG_ERROR(Lib_GameLiveStreaming, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceGameLiveStreamingScreenCloseSeparateMode() {
    LOG_ERROR(Lib_GameLiveStreaming, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceGameLiveStreamingScreenConfigureSeparateMode() {
    LOG_ERROR(Lib_GameLiveStreaming, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceGameLiveStreamingScreenInitialize() {
    LOG_ERROR(Lib_GameLiveStreaming, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceGameLiveStreamingScreenInitializeSeparateModeParameter() {
    LOG_ERROR(Lib_GameLiveStreaming, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceGameLiveStreamingScreenOpenSeparateMode() {
    LOG_ERROR(Lib_GameLiveStreaming, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceGameLiveStreamingScreenSetMode() {
    LOG_ERROR(Lib_GameLiveStreaming, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceGameLiveStreamingScreenTerminate() {
    LOG_ERROR(Lib_GameLiveStreaming, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceGameLiveStreamingSetCameraFrameSetting() {
    LOG_ERROR(Lib_GameLiveStreaming, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceGameLiveStreamingSetDefaultServiceProviderPermission() {
    LOG_ERROR(Lib_GameLiveStreaming, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceGameLiveStreamingSetGuardAreas() {
    LOG_ERROR(Lib_GameLiveStreaming, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceGameLiveStreamingSetInvitationSessionId() {
    LOG_ERROR(Lib_GameLiveStreaming, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceGameLiveStreamingSetLinkCommentPreset() {
    LOG_ERROR(Lib_GameLiveStreaming, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceGameLiveStreamingSetMaxBitrate() {
    LOG_ERROR(Lib_GameLiveStreaming, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceGameLiveStreamingSetMetadata() {
    LOG_ERROR(Lib_GameLiveStreaming, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceGameLiveStreamingSetPresetSocialFeedbackCommands() {
    LOG_ERROR(Lib_GameLiveStreaming, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceGameLiveStreamingSetPresetSocialFeedbackCommandsDescription() {
    LOG_ERROR(Lib_GameLiveStreaming, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceGameLiveStreamingSetServiceProviderPermission() {
    LOG_ERROR(Lib_GameLiveStreaming, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceGameLiveStreamingSetSpoilerTag() {
    LOG_ERROR(Lib_GameLiveStreaming, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceGameLiveStreamingSetStandbyScreenResource() {
    LOG_ERROR(Lib_GameLiveStreaming, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceGameLiveStreamingStartGenerateStandbyScreenResource() {
    LOG_ERROR(Lib_GameLiveStreaming, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceGameLiveStreamingStartSocialFeedbackMessageFiltering() {
    LOG_ERROR(Lib_GameLiveStreaming, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceGameLiveStreamingStopGenerateStandbyScreenResource() {
    LOG_ERROR(Lib_GameLiveStreaming, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceGameLiveStreamingStopSocialFeedbackMessageFiltering() {
    LOG_ERROR(Lib_GameLiveStreaming, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceGameLiveStreamingTerminate() {
    LOG_ERROR(Lib_GameLiveStreaming, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceGameLiveStreamingUnregisterCallback() {
    LOG_ERROR(Lib_GameLiveStreaming, "(STUBBED) called");
    return ORBIS_OK;
}

void RegisterLib(HleModuleDefinition& module) {
    module.AddExports("libSceGameLiveStreaming_debug", 1, "libSceGameLiveStreaming",
                      Hle::Export::Func<&sceGameLiveStreamingStartDebugBroadcast, "caqgDl+V9qA">,
                      Hle::Export::Func<&sceGameLiveStreamingStopDebugBroadcast, "0i8Lrllxwow">);

    module.AddExports(
        "libSceGameLiveStreaming", 1, "libSceGameLiveStreaming",
        Hle::Export::Func<&sceGameLiveStreamingApplySocialFeedbackMessageFilter, "NqkTzemliC0">,
        Hle::Export::Func<&sceGameLiveStreamingCheckCallback, "PC4jq87+YQI">,
        Hle::Export::Func<&sceGameLiveStreamingClearPresetSocialFeedbackCommands, "FcHBfHjFXkA">,
        Hle::Export::Func<&sceGameLiveStreamingClearSocialFeedbackMessages, "lZ2Sd0uEvpo">,
        Hle::Export::Func<&sceGameLiveStreamingClearSpoilerTag, "6c2zGtThFww">,
        Hle::Export::Func<&sceGameLiveStreamingEnableLiveStreaming, "dWM80AX39o4">,
        Hle::Export::Func<&sceGameLiveStreamingEnableSocialFeedback, "wBOQWjbWMfU">,
        Hle::Export::Func<&sceGameLiveStreamingGetCurrentBroadcastScreenLayout, "aRSQNqbats4">,
        Hle::Export::Func<&sceGameLiveStreamingGetCurrentStatus, "CoPMx369EqM">,
        Hle::Export::Func<&sceGameLiveStreamingGetCurrentStatus2, "lK8dLBNp9OE">,
        Hle::Export::Func<&sceGameLiveStreamingGetProgramInfo, "OIIm19xu+NM">,
        Hle::Export::Func<&sceGameLiveStreamingGetSocialFeedbackMessages, "PMx7N4WqNdo">,
        Hle::Export::Func<&sceGameLiveStreamingGetSocialFeedbackMessagesCount, "yeQKjHETi40">,
        Hle::Export::Func<&sceGameLiveStreamingInitialize, "kvYEw2lBndk">,
        Hle::Export::Func<&sceGameLiveStreamingLaunchLiveViewer, "ysWfX5PPbfc">,
        Hle::Export::Func<&sceGameLiveStreamingLaunchLiveViewerA, "cvRCb7DTAig">,
        Hle::Export::Func<&sceGameLiveStreamingPermitLiveStreaming, "K0QxEbD7q+c">,
        Hle::Export::Func<&sceGameLiveStreamingPermitServerSideRecording, "-EHnU68gExU">,
        Hle::Export::Func<&sceGameLiveStreamingPostSocialMessage, "hggKhPySVgI">,
        Hle::Export::Func<&sceGameLiveStreamingRegisterCallback, "nFP8qT9YXbo">,
        Hle::Export::Func<&sceGameLiveStreamingScreenCloseSeparateMode, "b5RaMD2J0So">,
        Hle::Export::Func<&sceGameLiveStreamingScreenConfigureSeparateMode, "hBdd8n6kuvE">,
        Hle::Export::Func<&sceGameLiveStreamingScreenInitialize, "uhCmn81s-mU">,
        Hle::Export::Func<&sceGameLiveStreamingScreenInitializeSeparateModeParameter,
                          "fo5B8RUaBxQ">,
        Hle::Export::Func<&sceGameLiveStreamingScreenOpenSeparateMode, "iorzW0pKOiA">,
        Hle::Export::Func<&sceGameLiveStreamingScreenSetMode, "gDSvt78H3Oo">,
        Hle::Export::Func<&sceGameLiveStreamingScreenTerminate, "HE93dr-5rx4">,
        Hle::Export::Func<&sceGameLiveStreamingSetCameraFrameSetting, "3PSiwAzFISE">,
        Hle::Export::Func<&sceGameLiveStreamingSetDefaultServiceProviderPermission, "TwuUzTKKeek">,
        Hle::Export::Func<&sceGameLiveStreamingSetGuardAreas, "Gw6S4oqlY7E">,
        Hle::Export::Func<&sceGameLiveStreamingSetInvitationSessionId, "QmQYwQ7OTJI">,
        Hle::Export::Func<&sceGameLiveStreamingSetLinkCommentPreset, "Sb5bAXyUt5c">,
        Hle::Export::Func<&sceGameLiveStreamingSetMaxBitrate, "q-kxuaF7URU">,
        Hle::Export::Func<&sceGameLiveStreamingSetMetadata, "hUY-mSOyGL0">,
        Hle::Export::Func<&sceGameLiveStreamingSetPresetSocialFeedbackCommands, "ycodiP2I0xo">,
        Hle::Export::Func<&sceGameLiveStreamingSetPresetSocialFeedbackCommandsDescription,
                          "x6deXUpQbBo">,
        Hle::Export::Func<&sceGameLiveStreamingSetServiceProviderPermission, "mCoz3k3zPmA">,
        Hle::Export::Func<&sceGameLiveStreamingSetSpoilerTag, "ZuX+zzz2DkA">,
        Hle::Export::Func<&sceGameLiveStreamingSetStandbyScreenResource, "MLvYI86FFAo">,
        Hle::Export::Func<&sceGameLiveStreamingStartGenerateStandbyScreenResource, "y0KkAydy9xE">,
        Hle::Export::Func<&sceGameLiveStreamingStartSocialFeedbackMessageFiltering, "Y1WxX7dPMCw">,
        Hle::Export::Func<&sceGameLiveStreamingStopGenerateStandbyScreenResource, "D7dg5QJ4FlE">,
        Hle::Export::Func<&sceGameLiveStreamingStopSocialFeedbackMessageFiltering, "bYuGUBuIsaY">,
        Hle::Export::Func<&sceGameLiveStreamingTerminate, "9yK6Fk8mKOQ">,
        Hle::Export::Func<&sceGameLiveStreamingUnregisterCallback, "5XHaH3kL+bA">);

    module.AddExports("libSceGameLiveStreaming_direct_streaming", 1, "libSceGameLiveStreaming",
                      Hle::Export::Func<&sceGameLiveStreamingStartDebugBroadcast, "caqgDl+V9qA">,
                      Hle::Export::Func<&sceGameLiveStreamingStopDebugBroadcast, "0i8Lrllxwow">);

    module.AddExports("libSceGameLiveStreamingCompat", 1, "libSceGameLiveStreaming",
                      Hle::Export::Func<&sceGameLiveStreamingGetCurrentStatus, "CoPMx369EqM">,
                      Hle::Export::Func<&sceGameLiveStreamingLaunchLiveViewer, "ysWfX5PPbfc">);
};

} // namespace Libraries::GameLiveStreaming