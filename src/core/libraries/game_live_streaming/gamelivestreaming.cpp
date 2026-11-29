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
    auto& libSceGameLiveStreaming_debug = module.AddLibrary("libSceGameLiveStreaming_debug", 1, "libSceGameLiveStreaming");
    auto& libSceGameLiveStreaming = module.AddLibrary("libSceGameLiveStreaming", 1, "libSceGameLiveStreaming");
    auto& libSceGameLiveStreaming_direct_streaming = module.AddLibrary("libSceGameLiveStreaming_direct_streaming", 1, "libSceGameLiveStreaming");
    auto& libSceGameLiveStreamingCompat = module.AddLibrary("libSceGameLiveStreamingCompat", 1, "libSceGameLiveStreaming");
    LIB_FUNCTION(libSceGameLiveStreaming_debug, "caqgDl+V9qA", sceGameLiveStreamingStartDebugBroadcast);
    LIB_FUNCTION(libSceGameLiveStreaming_debug, "0i8Lrllxwow", sceGameLiveStreamingStopDebugBroadcast);
    LIB_FUNCTION(libSceGameLiveStreaming, "NqkTzemliC0", sceGameLiveStreamingApplySocialFeedbackMessageFilter);
    LIB_FUNCTION(libSceGameLiveStreaming, "PC4jq87+YQI", sceGameLiveStreamingCheckCallback);
    LIB_FUNCTION(libSceGameLiveStreaming, "FcHBfHjFXkA", sceGameLiveStreamingClearPresetSocialFeedbackCommands);
    LIB_FUNCTION(libSceGameLiveStreaming, "lZ2Sd0uEvpo", sceGameLiveStreamingClearSocialFeedbackMessages);
    LIB_FUNCTION(libSceGameLiveStreaming, "6c2zGtThFww", sceGameLiveStreamingClearSpoilerTag);
    LIB_FUNCTION(libSceGameLiveStreaming, "dWM80AX39o4", sceGameLiveStreamingEnableLiveStreaming);
    LIB_FUNCTION(libSceGameLiveStreaming, "wBOQWjbWMfU", sceGameLiveStreamingEnableSocialFeedback);
    LIB_FUNCTION(libSceGameLiveStreaming, "aRSQNqbats4", sceGameLiveStreamingGetCurrentBroadcastScreenLayout);
    LIB_FUNCTION(libSceGameLiveStreaming, "CoPMx369EqM", sceGameLiveStreamingGetCurrentStatus);
    LIB_FUNCTION(libSceGameLiveStreaming, "lK8dLBNp9OE", sceGameLiveStreamingGetCurrentStatus2);
    LIB_FUNCTION(libSceGameLiveStreaming, "OIIm19xu+NM", sceGameLiveStreamingGetProgramInfo);
    LIB_FUNCTION(libSceGameLiveStreaming, "PMx7N4WqNdo", sceGameLiveStreamingGetSocialFeedbackMessages);
    LIB_FUNCTION(libSceGameLiveStreaming, "yeQKjHETi40", sceGameLiveStreamingGetSocialFeedbackMessagesCount);
    LIB_FUNCTION(libSceGameLiveStreaming, "kvYEw2lBndk", sceGameLiveStreamingInitialize);
    LIB_FUNCTION(libSceGameLiveStreaming, "ysWfX5PPbfc", sceGameLiveStreamingLaunchLiveViewer);
    LIB_FUNCTION(libSceGameLiveStreaming, "cvRCb7DTAig", sceGameLiveStreamingLaunchLiveViewerA);
    LIB_FUNCTION(libSceGameLiveStreaming, "K0QxEbD7q+c", sceGameLiveStreamingPermitLiveStreaming);
    LIB_FUNCTION(libSceGameLiveStreaming, "-EHnU68gExU", sceGameLiveStreamingPermitServerSideRecording);
    LIB_FUNCTION(libSceGameLiveStreaming, "hggKhPySVgI", sceGameLiveStreamingPostSocialMessage);
    LIB_FUNCTION(libSceGameLiveStreaming, "nFP8qT9YXbo", sceGameLiveStreamingRegisterCallback);
    LIB_FUNCTION(libSceGameLiveStreaming, "b5RaMD2J0So", sceGameLiveStreamingScreenCloseSeparateMode);
    LIB_FUNCTION(libSceGameLiveStreaming, "hBdd8n6kuvE", sceGameLiveStreamingScreenConfigureSeparateMode);
    LIB_FUNCTION(libSceGameLiveStreaming, "uhCmn81s-mU", sceGameLiveStreamingScreenInitialize);
    LIB_FUNCTION(libSceGameLiveStreaming, "fo5B8RUaBxQ", sceGameLiveStreamingScreenInitializeSeparateModeParameter);
    LIB_FUNCTION(libSceGameLiveStreaming, "iorzW0pKOiA", sceGameLiveStreamingScreenOpenSeparateMode);
    LIB_FUNCTION(libSceGameLiveStreaming, "gDSvt78H3Oo", sceGameLiveStreamingScreenSetMode);
    LIB_FUNCTION(libSceGameLiveStreaming, "HE93dr-5rx4", sceGameLiveStreamingScreenTerminate);
    LIB_FUNCTION(libSceGameLiveStreaming, "3PSiwAzFISE", sceGameLiveStreamingSetCameraFrameSetting);
    LIB_FUNCTION(libSceGameLiveStreaming, "TwuUzTKKeek", sceGameLiveStreamingSetDefaultServiceProviderPermission);
    LIB_FUNCTION(libSceGameLiveStreaming, "Gw6S4oqlY7E", sceGameLiveStreamingSetGuardAreas);
    LIB_FUNCTION(libSceGameLiveStreaming, "QmQYwQ7OTJI", sceGameLiveStreamingSetInvitationSessionId);
    LIB_FUNCTION(libSceGameLiveStreaming, "Sb5bAXyUt5c", sceGameLiveStreamingSetLinkCommentPreset);
    LIB_FUNCTION(libSceGameLiveStreaming, "q-kxuaF7URU", sceGameLiveStreamingSetMaxBitrate);
    LIB_FUNCTION(libSceGameLiveStreaming, "hUY-mSOyGL0", sceGameLiveStreamingSetMetadata);
    LIB_FUNCTION(libSceGameLiveStreaming, "ycodiP2I0xo", sceGameLiveStreamingSetPresetSocialFeedbackCommands);
    LIB_FUNCTION(libSceGameLiveStreaming, "x6deXUpQbBo", sceGameLiveStreamingSetPresetSocialFeedbackCommandsDescription);
    LIB_FUNCTION(libSceGameLiveStreaming, "mCoz3k3zPmA", sceGameLiveStreamingSetServiceProviderPermission);
    LIB_FUNCTION(libSceGameLiveStreaming, "ZuX+zzz2DkA", sceGameLiveStreamingSetSpoilerTag);
    LIB_FUNCTION(libSceGameLiveStreaming, "MLvYI86FFAo", sceGameLiveStreamingSetStandbyScreenResource);
    LIB_FUNCTION(libSceGameLiveStreaming, "y0KkAydy9xE", sceGameLiveStreamingStartGenerateStandbyScreenResource);
    LIB_FUNCTION(libSceGameLiveStreaming, "Y1WxX7dPMCw", sceGameLiveStreamingStartSocialFeedbackMessageFiltering);
    LIB_FUNCTION(libSceGameLiveStreaming, "D7dg5QJ4FlE", sceGameLiveStreamingStopGenerateStandbyScreenResource);
    LIB_FUNCTION(libSceGameLiveStreaming, "bYuGUBuIsaY", sceGameLiveStreamingStopSocialFeedbackMessageFiltering);
    LIB_FUNCTION(libSceGameLiveStreaming, "9yK6Fk8mKOQ", sceGameLiveStreamingTerminate);
    LIB_FUNCTION(libSceGameLiveStreaming, "5XHaH3kL+bA", sceGameLiveStreamingUnregisterCallback);
    LIB_FUNCTION(libSceGameLiveStreaming_direct_streaming, "caqgDl+V9qA", sceGameLiveStreamingStartDebugBroadcast);
    LIB_FUNCTION(libSceGameLiveStreaming_direct_streaming, "0i8Lrllxwow", sceGameLiveStreamingStopDebugBroadcast);
    LIB_FUNCTION(libSceGameLiveStreamingCompat, "CoPMx369EqM", sceGameLiveStreamingGetCurrentStatus);
    LIB_FUNCTION(libSceGameLiveStreamingCompat, "ysWfX5PPbfc", sceGameLiveStreamingLaunchLiveViewer);
};

} // namespace Libraries::GameLiveStreaming