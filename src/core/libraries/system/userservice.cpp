// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include <queue>

#include "common/logging/log.h"

#include <core/user_settings.h>
#include <queue>
#include "common/singleton.h"
#include "core/emulator_settings.h"
#include "core/libraries/libs.h"
#include "core/libraries/np/np_handler/np_handler.h"
#include "core/libraries/np/np_manager.h"
#include "core/libraries/system/userservice.h"
#include "core/libraries/system/userservice_error.h"
#include "core/tls.h"
#include "input/controller.h"

namespace Libraries::UserService {

static bool g_shadnet_enabled = false;

int PS4_SYSV_ABI sceUserServiceInitializeForShellCore() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceTerminateForShellCore() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceDestroyUser() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetAccessibilityKeyremapData() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetAccessibilityKeyremapEnable() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetAccessibilityPressAndHoldDelay() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetAccessibilityVibration() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetAccessibilityZoom() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetAccessibilityZoomEnabled() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetAccountRemarks() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetAgeVerified() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetAppearOfflineSetting() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetAppSortOrder() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetAutoLoginEnabled() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetCreatedVersion() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetCurrentUserGroupIndex() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetDefaultNewUserGroupName() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetDeletedUserInfo() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetDiscPlayerFlag() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

std::queue<OrbisUserServiceEvent> user_service_event_queue = {};

struct UserServiceEventCallbackEntry {
    OrbisUserServiceEventCallback func{nullptr};
    void* userdata{nullptr};
};

static std::mutex g_user_service_callbacks_mutex;
static std::vector<UserServiceEventCallbackEntry> g_user_service_callbacks;

void AddUserServiceEvent(const OrbisUserServiceEvent e) {
    LOG_DEBUG(Lib_UserService, "Event added to queue: {} {}", (u8)e.event, e.userId);
    user_service_event_queue.push(e);

    std::vector<UserServiceEventCallbackEntry> callbacks;
    {
        std::scoped_lock lock{g_user_service_callbacks_mutex};
        callbacks = g_user_service_callbacks;
    }
    for (const auto& cb : callbacks) {
        if (cb.func != nullptr) {
            cb.func(&e, cb.userdata);
        }
    }
}

s32 PS4_SYSV_ABI sceUserServiceGetEvent(OrbisUserServiceEvent* event) {
    LOG_TRACE(Lib_UserService, "called");

    if (!user_service_event_queue.empty()) {
        OrbisUserServiceEvent& temp = user_service_event_queue.front();
        event->event = temp.event;
        event->userId = temp.userId;
        user_service_event_queue.pop();
        Libraries::Np::NpManager::NotifyNpStateFromUserServiceEvent(temp.event, temp.userId);
        LOG_INFO(Lib_UserService, "Event processed by the game: {} {}", (u8)temp.event,
                 temp.userId);
        return ORBIS_OK;
    }

    return ORBIS_USER_SERVICE_ERROR_NO_EVENT;
}

int PS4_SYSV_ABI sceUserServiceGetEventCalendarType() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetEventFilterTeamEvent() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetEventSortEvent() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetEventSortTitle() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetEventUiFlag() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetEventVsh() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetFaceRecognitionDeleteCount() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetFaceRecognitionRegisterCount() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetFileBrowserFilter() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetFileBrowserSortContent() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetFileBrowserSortTitle() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetFileSelectorFilter() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetFileSelectorSortContent() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetFileSelectorSortTitle() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetForegroundUser() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetFriendCustomListLastFocus() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetFriendFlag() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetGlsAccessTokenNiconicoLive() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetGlsAccessTokenTwitch() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetGlsAccessTokenUstream() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetGlsAnonymousUserId() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetGlsBcTags() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetGlsBcTitle() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetGlsBroadcastChannel() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetGlsBroadcastersComment() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetGlsBroadcastersCommentColor() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetGlsBroadcastService() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetGlsBroadcastUiLayout() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetGlsCamCrop() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetGlsCameraBgFilter() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetGlsCameraBrightness() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetGlsCameraChromaKeyLevel() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetGlsCameraContrast() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetGlsCameraDepthLevel() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetGlsCameraEdgeLevel() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetGlsCameraEffect() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetGlsCameraEliminationLevel() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetGlsCameraPosition() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetGlsCameraReflection() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetGlsCameraSize() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetGlsCameraTransparency() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetGlsCommunityId() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetGlsFloatingMessage() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetGlsHintFlag() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetGlsInitSpectating() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetGlsIsCameraHidden() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetGlsIsFacebookEnabled() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetGlsIsMuteEnabled() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetGlsIsRecDisabled() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetGlsIsRecievedMessageHidden() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetGlsIsTwitterEnabled() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetGlsLanguageFilter() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetGlsLfpsSortOrder() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetGlsLiveQuality() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetGlsLiveQuality2() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetGlsLiveQuality3() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetGlsLiveQuality4() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetGlsLiveQuality5() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetGlsMessageFilterLevel() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetGlsTtsFlags() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetGlsTtsPitch() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetGlsTtsSpeed() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetGlsTtsVolume() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetHmuBrightness() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetHmuZoom() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetHoldAudioOutDevice() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetHomeDirectory() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetImeAutoCapitalEnabled() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetImeInitFlag() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetImeInputType() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetImeLastUnit() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetImePointerMode() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetImePredictiveTextEnabled() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetImeRunCount() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceUserServiceGetInitialUser(int* user_id) {
    LOG_DEBUG(Lib_UserService, "called");
    if (user_id == nullptr) {
        LOG_ERROR(Lib_UserService, "user_id is null");
        return ORBIS_USER_SERVICE_ERROR_INVALID_ARGUMENT;
    }
    *user_id = UserManagement.GetDefaultUser().user_id;
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetIPDLeft() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetIPDRight() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetIsFakePlus() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetIsQuickSignup() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetIsRemotePlayAllowed() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetJapaneseInputType() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetKeyboardType() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetKeyRepeatSpeed() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetKeyRepeatStartingTime() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetKratosPrimaryUser() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetLastLoginOrder() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetLightBarBaseBrightness() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetLoginFlag() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceUserServiceGetLoginUserIdList(OrbisUserServiceLoginUserIdList* userIdList) {
    if (userIdList == nullptr) {
        LOG_ERROR(Lib_UserService, "userIdList is null");
        return ORBIS_USER_SERVICE_ERROR_INVALID_ARGUMENT;
    }

    // Initialize all slots to invalid (-1)
    for (int i = 0; i < ORBIS_USER_SERVICE_MAX_LOGIN_USERS; i++) {
        userIdList->user_id[i] = ORBIS_USER_SERVICE_USER_ID_INVALID;
    }

    auto& user_manager = UserManagement;

    auto logged_in_users = user_manager.GetLoggedInUsers();

    for (int i = 0; i < ORBIS_USER_SERVICE_MAX_LOGIN_USERS; i++) {
        s32 id =
            logged_in_users[i] ? logged_in_users[i]->user_id : ORBIS_USER_SERVICE_USER_ID_INVALID;
        userIdList->user_id[i] = id;
        LOG_DEBUG(Lib_UserService, "Slot {}: User ID {} (port {})", i, id,
                  logged_in_users[i] ? logged_in_users[i]->player_index : -1);
    }
    return ORBIS_OK;
}
int PS4_SYSV_ABI sceUserServiceGetMicLevel() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetMouseHandType() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetMousePointerSpeed() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetNotificationBehavior() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetNotificationSettings() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetNpAccountId() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetNpAccountUpgradeFlag() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetNpAge() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetNpAuthErrorFlag() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetNpCountryCode() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetNpDateOfBirth() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetNpEnv() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetNpLanguageCode() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetNpLanguageCode2() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetNpLoginId() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetNpMAccountId() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetNpNpId() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetNpOfflineAccountAdult() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetNpOfflineAccountId() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetNpOnlineId() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetNpSubAccount() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetPadSpeakerVolume() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetParentalBdAge() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetParentalBrowser() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetParentalDvd() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetParentalDvdRegion() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetParentalGame() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetParentalGameAgeLevel() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetParentalMorpheus() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetPartyMuteList() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetPartyMuteListA() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetPartySettingFlags() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetPasscode() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetPbtcAdditionalTime() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetPbtcFlag() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetPbtcFridayDuration() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetPbtcFridayHoursEnd() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetPbtcFridayHoursStart() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetPbtcMode() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetPbtcMondayDuration() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetPbtcMondayHoursEnd() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetPbtcMondayHoursStart() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetPbtcPlayTime() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetPbtcPlayTimeLastUpdated() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetPbtcSaturdayDuration() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetPbtcSaturdayHoursEnd() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetPbtcSaturdayHoursStart() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetPbtcSundayDuration() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetPbtcSundayHoursEnd() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetPbtcSundayHoursStart() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetPbtcThursdayDuration() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetPbtcThursdayHoursEnd() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetPbtcThursdayHoursStart() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetPbtcTuesdayDuration() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetPbtcTuesdayHoursEnd() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetPbtcTuesdayHoursStart() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetPbtcTzOffset() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetPbtcWednesdayDuration() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetPbtcWednesdayHoursEnd() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetPbtcWednesdayHoursStart() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetPlayTogetherFlags() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetPsnPasswordForDebug() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetRegisteredHomeUserIdList() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetRegisteredUserIdList() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetSaveDataAutoUpload() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetSaveDataSort() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetSaveDataTutorialFlag() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetSecureHomeDirectory() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetShareButtonAssign() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetShareDailymotionAccessToken() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetShareDailymotionRefreshToken() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetSharePlayFlags() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetSharePlayFramerateHost() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetSharePlayResolutionHost() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetShareStatus() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetShareStatus2() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetSystemLoggerHashedAccountId() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetSystemLoggerHashedAccountIdClockType() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetSystemLoggerHashedAccountIdParam() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetSystemLoggerHashedAccountIdTtl() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetTeamShowAboutTeam() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetThemeBgImageDimmer() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetThemeBgImageWaveColor() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetThemeBgImageZoom() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetThemeEntitlementId() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetThemeHomeShareOwner() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetThemeTextShadow() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetThemeWaveColor() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetTopMenuLimitItem() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetTopMenuNotificationFlag() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetTopMenuTutorialFlag() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetTraditionalChineseInputType() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceUserServiceGetUserColor(int user_id, OrbisUserServiceUserColor* color) {
    LOG_DEBUG(Lib_UserService, "called user_id = {}", user_id);
    if (color == nullptr) {
        LOG_ERROR(Lib_UserService, "color is null");
        return ORBIS_USER_SERVICE_ERROR_INVALID_ARGUMENT;
    }
    const auto* user = UserManagement.GetUserByID(user_id);
    if (user == nullptr) {
        LOG_ERROR(Lib_UserService, "No user found for user_id = {}", user_id);
        return ORBIS_USER_SERVICE_ERROR_NOT_LOGGED_IN;
    }
    s32 color_idx = static_cast<s32>(user->user_color) - 1;
    if (color_idx < 0 || color_idx > 3) {
        color_idx = std::clamp(user->player_index - 1, 0, 3);
    }
    *color = static_cast<OrbisUserServiceUserColor>(color_idx);
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetUserGroupName() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetUserGroupNameList() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetUserGroupNum() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceUserServiceGetUserName(int user_id, char* user_name, std::size_t size) {
    LOG_DEBUG(Lib_UserService, "called user_id = {}, size = {} ", user_id, size);
    if (user_id == ORBIS_USER_SERVICE_USER_ID_INVALID) {
        LOG_ERROR(Lib_UserService, "invalid user_id");
        return ORBIS_USER_SERVICE_ERROR_INVALID_ARGUMENT;
    }
    if (user_name == nullptr) {
        LOG_ERROR(Lib_UserService, "user_name is null");
        return ORBIS_USER_SERVICE_ERROR_INVALID_ARGUMENT;
    }

    std::string name = "shadPS4";
    auto const* u = UserManagement.GetUserByID(user_id);
    if (u != nullptr) {
        name = u->user_name;
    } else {
        LOG_ERROR(Lib_UserService, "No user found");
    }
    // once signed in shadnet onlineid is set as username
    if (g_shadnet_enabled && Libraries::Np::NpHandler::GetInstance().IsPsnSignedIn(user_id)) {
        const auto np_id = Libraries::Np::NpHandler::GetInstance().GetNpId(user_id);
        const std::size_t handle_len = strnlen(np_id.handle.data, sizeof(np_id.handle.data));
        if (handle_len > 0) {
            name.assign(np_id.handle.data, handle_len);
        }
    }

    if (size < name.length() + 1) {
        LOG_ERROR(Lib_UserService, "buffer is too short");
        return ORBIS_USER_SERVICE_ERROR_BUFFER_TOO_SHORT;
    }
    snprintf(user_name, size, "%s", name.c_str());
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetUserStatus() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetVibrationEnabled() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetVoiceRecognitionLastUsedOsk() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetVoiceRecognitionTutorialState() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetVolumeForController() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetVolumeForGenericUSB() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetVolumeForMorpheusSidetone() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceGetVolumeForSidetone() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceUserServiceInitialize(const OrbisUserServiceInitializeParams* initParams) {
    LOG_WARNING(Lib_UserService, "(dummy) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceInitialize2() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceIsGuestUser() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceIsKratosPrimaryUser() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceIsKratosUser() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceIsLoggedIn() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceIsLoggedInWithoutLock() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceIsSharePlayClientUser() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceIsUserStorageAccountBound() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceLogin() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceLogout() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceRegisterEventCallback(OrbisUserServiceEventCallback callback,
                                                     void* userdata) {
    if (callback == nullptr) {
        LOG_WARNING(Lib_UserService, "called with NULL callback");
        return ORBIS_OK;
    }

    {
        std::scoped_lock lock{g_user_service_callbacks_mutex};
        for (const auto& entry : g_user_service_callbacks) {
            if (entry.func == callback && entry.userdata == userdata) {
                return ORBIS_OK;
            }
        }
        g_user_service_callbacks.push_back({callback, userdata});
    }

    LOG_INFO(Lib_UserService, "called callback={:p}, userdata={}",
             reinterpret_cast<const void*>(callback), userdata);
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetAccessibilityKeyremapData() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetAccessibilityKeyremapEnable() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetAccessibilityZoom() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetAccountRemarks() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetAgeVerified() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetAppearOfflineSetting() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetAppSortOrder() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetAutoLoginEnabled() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetCreatedVersion() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetDiscPlayerFlag() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetEventCalendarType() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetEventFilterTeamEvent() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetEventSortEvent() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetEventSortTitle() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetEventUiFlag() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetFaceRecognitionDeleteCount() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetFaceRecognitionRegisterCount() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetFileBrowserFilter() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetFileBrowserSortContent() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetFileBrowserSortTitle() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetFileSelectorFilter() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetFileSelectorSortContent() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetFileSelectorSortTitle() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetForegroundUser() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetFriendCustomListLastFocus() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetFriendFlag() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetGlsAccessTokenNiconicoLive() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetGlsAccessTokenTwitch() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetGlsAccessTokenUstream() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetGlsAnonymousUserId() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetGlsBcTags() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetGlsBcTitle() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetGlsBroadcastChannel() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetGlsBroadcastersComment() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetGlsBroadcastersCommentColor() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetGlsBroadcastService() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetGlsBroadcastUiLayout() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetGlsCamCrop() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetGlsCameraBgFilter() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetGlsCameraBrightness() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetGlsCameraChromaKeyLevel() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetGlsCameraContrast() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetGlsCameraDepthLevel() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetGlsCameraEdgeLevel() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetGlsCameraEffect() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetGlsCameraEliminationLevel() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetGlsCameraPosition() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetGlsCameraReflection() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetGlsCameraSize() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetGlsCameraTransparency() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetGlsCommunityId() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetGlsFloatingMessage() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetGlsHintFlag() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetGlsInitSpectating() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetGlsIsCameraHidden() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetGlsIsFacebookEnabled() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetGlsIsMuteEnabled() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetGlsIsRecDisabled() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetGlsIsRecievedMessageHidden() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetGlsIsTwitterEnabled() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetGlsLanguageFilter() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetGlsLfpsSortOrder() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetGlsLiveQuality() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetGlsLiveQuality2() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetGlsLiveQuality3() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetGlsLiveQuality4() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetGlsLiveQuality5() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetGlsMessageFilterLevel() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetGlsTtsFlags() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetGlsTtsPitch() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetGlsTtsSpeed() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetGlsTtsVolume() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetHmuBrightness() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetHmuZoom() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetHoldAudioOutDevice() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetImeAutoCapitalEnabled() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetImeInitFlag() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetImeInputType() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetImeLastUnit() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetImePointerMode() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetImePredictiveTextEnabled() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetImeRunCount() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetIPDLeft() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetIPDRight() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetIsFakePlus() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetIsQuickSignup() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetIsRemotePlayAllowed() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetJapaneseInputType() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetKeyboardType() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetKeyRepeatSpeed() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetKeyRepeatStartingTime() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetLightBarBaseBrightness() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetLoginFlag() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetMicLevel() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetMouseHandType() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetMousePointerSpeed() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetNotificationBehavior() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetNotificationSettings() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetNpAccountUpgradeFlag() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetNpAge() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetNpAuthErrorFlag() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetNpCountryCode() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetNpDateOfBirth() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetNpEnv() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetNpLanguageCode() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetNpLanguageCode2() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetNpLoginId() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetNpMAccountId() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetNpNpId() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetNpOfflineAccountAdult() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetNpOnlineId() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetNpSubAccount() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetPadSpeakerVolume() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetParentalBdAge() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetParentalBrowser() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetParentalDvd() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetParentalDvdRegion() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetParentalGame() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetParentalGameAgeLevel() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetParentalMorpheus() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetPartyMuteList() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetPartyMuteListA() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetPartySettingFlags() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetPasscode() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetPbtcAdditionalTime() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetPbtcFlag() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetPbtcFridayDuration() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetPbtcFridayHoursEnd() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetPbtcFridayHoursStart() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetPbtcMode() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetPbtcMondayDuration() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetPbtcMondayHoursEnd() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetPbtcMondayHoursStart() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetPbtcPlayTime() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetPbtcPlayTimeLastUpdated() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetPbtcSaturdayDuration() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetPbtcSaturdayHoursEnd() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetPbtcSaturdayHoursStart() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetPbtcSundayDuration() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetPbtcSundayHoursEnd() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetPbtcSundayHoursStart() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetPbtcThursdayDuration() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetPbtcThursdayHoursEnd() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetPbtcThursdayHoursStart() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetPbtcTuesdayDuration() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetPbtcTuesdayHoursEnd() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetPbtcTuesdayHoursStart() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetPbtcTzOffset() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetPbtcWednesdayDuration() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetPbtcWednesdayHoursEnd() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetPbtcWednesdayHoursStart() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetPlayTogetherFlags() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetPsnPasswordForDebug() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetSaveDataAutoUpload() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetSaveDataSort() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetSaveDataTutorialFlag() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetShareButtonAssign() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetShareDailymotionAccessToken() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetShareDailymotionRefreshToken() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetSharePlayFlags() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetSharePlayFramerateHost() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetSharePlayResolutionHost() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetShareStatus() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetShareStatus2() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetSystemLoggerHashedAccountId() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetSystemLoggerHashedAccountIdClockType() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetSystemLoggerHashedAccountIdParam() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetSystemLoggerHashedAccountIdTtl() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetTeamShowAboutTeam() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetThemeBgImageDimmer() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetThemeBgImageWaveColor() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetThemeBgImageZoom() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetThemeEntitlementId() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetThemeHomeShareOwner() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetThemeTextShadow() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetThemeWaveColor() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetTopMenuLimitItem() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetTopMenuNotificationFlag() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetTopMenuTutorialFlag() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetTraditionalChineseInputType() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetUserGroupIndex() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetUserGroupName() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetUserName() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetUserStatus() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetVibrationEnabled() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetVoiceRecognitionLastUsedOsk() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetVoiceRecognitionTutorialState() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetVolumeForController() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetVolumeForGenericUSB() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetVolumeForMorpheusSidetone() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceSetVolumeForSidetone() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceTerminate() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceUserServiceUnregisterEventCallback(OrbisUserServiceEventCallback callback,
                                                       void* userdata) {
    if (callback == nullptr) {
        LOG_WARNING(Lib_UserService, "called with NULL callback");
        return ORBIS_USER_SERVICE_ERROR_INVALID_ARGUMENT;
    }

    std::scoped_lock lock{g_user_service_callbacks_mutex};
    auto it = std::remove_if(g_user_service_callbacks.begin(), g_user_service_callbacks.end(),
                             [callback, userdata](const UserServiceEventCallbackEntry& entry) {
                                 return entry.func == callback &&
                                        (userdata == nullptr || entry.userdata == userdata);
                             });
    g_user_service_callbacks.erase(it, g_user_service_callbacks.end());
    LOG_INFO(Lib_UserService, "called callback={:p}, userdata={}",
             reinterpret_cast<const void*>(callback), userdata);
    return ORBIS_OK;
}

int PS4_SYSV_ABI Func_8AC6DC4168D5FEA5() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI Func_A6BDC9DFDAFD02B4() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI Func_BB9491DFE6B4953C() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI Func_D2B814603E7B4477() {
    LOG_ERROR(Lib_UserService, "(STUBBED) called");
    return ORBIS_OK;
}

void RegisterLib(HleModuleDefinition& module) {
    auto& libSceUserServiceForShellCore = module.AddLibrary("libSceUserServiceForShellCore", 1, "libSceUserService");
    auto& libSceUserService = module.AddLibrary("libSceUserService", 1, "libSceUserService");
    auto& libSceUserServiceForNpToolkit = module.AddLibrary("libSceUserServiceForNpToolkit", 1, "libSceUserService");
    auto& libSceUserServiceRegisteredUserIdList = module.AddLibrary("libSceUserServiceRegisteredUserIdList", 1, "libSceUserService");
    g_shadnet_enabled = EmulatorSettings.IsShadNetEnabled();
    LIB_FUNCTION(libSceUserServiceForShellCore, "Psl9mfs3duM", sceUserServiceInitializeForShellCore);
    LIB_FUNCTION(libSceUserServiceForShellCore, "CydP+QtA0KI", sceUserServiceTerminateForShellCore);
    LIB_FUNCTION(libSceUserService, "GC18r56Bp7Y", sceUserServiceDestroyUser);
    LIB_FUNCTION(libSceUserService, "g6ojqW3c8Z4", sceUserServiceGetAccessibilityKeyremapData);
    LIB_FUNCTION(libSceUserService, "xrtki9sUopg", sceUserServiceGetAccessibilityKeyremapEnable);
    LIB_FUNCTION(libSceUserService, "ZKJtxdgvzwg", sceUserServiceGetAccessibilityPressAndHoldDelay);
    LIB_FUNCTION(libSceUserService, "qWYHOFwqCxY", sceUserServiceGetAccessibilityVibration);
    LIB_FUNCTION(libSceUserService, "1zDEFUmBdoo", sceUserServiceGetAccessibilityZoom);
    LIB_FUNCTION(libSceUserService, "hD-H81EN9Vg", sceUserServiceGetAccessibilityZoomEnabled);
    LIB_FUNCTION(libSceUserService, "7zu3F7ykVeo", sceUserServiceGetAccountRemarks);
    LIB_FUNCTION(libSceUserService, "oJzfZxZchX4", sceUserServiceGetAgeVerified);
    LIB_FUNCTION(libSceUserService, "6r4hDyrRUGg", sceUserServiceGetAppearOfflineSetting);
    LIB_FUNCTION(libSceUserService, "PhXZbj4wVhE", sceUserServiceGetAppSortOrder);
    LIB_FUNCTION(libSceUserService, "nqDEnj7M0QE", sceUserServiceGetAutoLoginEnabled);
    LIB_FUNCTION(libSceUserService, "WGXOvoUwrOs", sceUserServiceGetCreatedVersion);
    LIB_FUNCTION(libSceUserService, "5G-MA1x5utw", sceUserServiceGetCurrentUserGroupIndex);
    LIB_FUNCTION(libSceUserService, "1U5cFdTdso0", sceUserServiceGetDefaultNewUserGroupName);
    LIB_FUNCTION(libSceUserService, "NiTGNLkBc-Q", sceUserServiceGetDeletedUserInfo);
    LIB_FUNCTION(libSceUserService, "RdpmnHZ3Q9M", sceUserServiceGetDiscPlayerFlag);
    LIB_FUNCTION(libSceUserService, "yH17Q6NWtVg", sceUserServiceGetEvent);
    LIB_FUNCTION(libSceUserService, "zs60MvClEkc", sceUserServiceGetEventCalendarType);
    LIB_FUNCTION(libSceUserService, "TwELPoqW8tA", sceUserServiceGetEventFilterTeamEvent);
    LIB_FUNCTION(libSceUserService, "ygVuZ1Hb-nc", sceUserServiceGetEventSortEvent);
    LIB_FUNCTION(libSceUserService, "aaC3005VtY4", sceUserServiceGetEventSortTitle);
    LIB_FUNCTION(libSceUserService, "kUaJUV1b+PM", sceUserServiceGetEventUiFlag);
    LIB_FUNCTION(libSceUserService, "3wTtZ3c2+0A", sceUserServiceGetEventVsh);
    LIB_FUNCTION(libSceUserService, "uRU0lQe+9xY", sceUserServiceGetFaceRecognitionDeleteCount);
    LIB_FUNCTION(libSceUserService, "fbCC0yo2pVQ", sceUserServiceGetFaceRecognitionRegisterCount);
    LIB_FUNCTION(libSceUserService, "k-7kxXGr+r0", sceUserServiceGetFileBrowserFilter);
    LIB_FUNCTION(libSceUserService, "fCBpPJbELDk", sceUserServiceGetFileBrowserSortContent);
    LIB_FUNCTION(libSceUserService, "UYR9fcPXDUE", sceUserServiceGetFileBrowserSortTitle);
    LIB_FUNCTION(libSceUserService, "FsOBy3JfbrM", sceUserServiceGetFileSelectorFilter);
    LIB_FUNCTION(libSceUserService, "IAB7wscPwio", sceUserServiceGetFileSelectorSortContent);
    LIB_FUNCTION(libSceUserService, "6Et3d4p1u8c", sceUserServiceGetFileSelectorSortTitle);
    LIB_FUNCTION(libSceUserService, "eNb53LQJmIM", sceUserServiceGetForegroundUser);
    LIB_FUNCTION(libSceUserService, "eMGF77hKF6U", sceUserServiceGetFriendCustomListLastFocus);
    LIB_FUNCTION(libSceUserService, "wBGmrRTUC14", sceUserServiceGetFriendFlag);
    LIB_FUNCTION(libSceUserService, "64PEUYPuK98", sceUserServiceGetGlsAccessTokenNiconicoLive);
    LIB_FUNCTION(libSceUserService, "8Y+aDvVGLiw", sceUserServiceGetGlsAccessTokenTwitch);
    LIB_FUNCTION(libSceUserService, "V7ZG7V+dd08", sceUserServiceGetGlsAccessTokenUstream);
    LIB_FUNCTION(libSceUserService, "QqZ1A3vukFM", sceUserServiceGetGlsAnonymousUserId);
    LIB_FUNCTION(libSceUserService, "FP4TKrdRXXM", sceUserServiceGetGlsBcTags);
    LIB_FUNCTION(libSceUserService, "yX-TpbFAYxo", sceUserServiceGetGlsBcTitle);
    LIB_FUNCTION(libSceUserService, "Mm4+PSflHbM", sceUserServiceGetGlsBroadcastChannel);
    LIB_FUNCTION(libSceUserService, "NpEYVDOyjRk", sceUserServiceGetGlsBroadcastersComment);
    LIB_FUNCTION(libSceUserService, "WvM21J1SI0U", sceUserServiceGetGlsBroadcastersCommentColor);
    LIB_FUNCTION(libSceUserService, "HxNRiCWfVFw", sceUserServiceGetGlsBroadcastService);
    LIB_FUNCTION(libSceUserService, "6ZQ4kfhM37c", sceUserServiceGetGlsBroadcastUiLayout);
    LIB_FUNCTION(libSceUserService, "YmmFiEoegko", sceUserServiceGetGlsCamCrop);
    LIB_FUNCTION(libSceUserService, "Y5U66nk0bUc", sceUserServiceGetGlsCameraBgFilter);
    LIB_FUNCTION(libSceUserService, "LbQ-jU9jOsk", sceUserServiceGetGlsCameraBrightness);
    LIB_FUNCTION(libSceUserService, "91kOKRnkrhE", sceUserServiceGetGlsCameraChromaKeyLevel);
    LIB_FUNCTION(libSceUserService, "1ppzHkQhiNs", sceUserServiceGetGlsCameraContrast);
    LIB_FUNCTION(libSceUserService, "jIe8ZED06XI", sceUserServiceGetGlsCameraDepthLevel);
    LIB_FUNCTION(libSceUserService, "0H51EFxR3mc", sceUserServiceGetGlsCameraEdgeLevel);
    LIB_FUNCTION(libSceUserService, "rLEw4n5yI40", sceUserServiceGetGlsCameraEffect);
    LIB_FUNCTION(libSceUserService, "+Prbx5iagl0", sceUserServiceGetGlsCameraEliminationLevel);
    LIB_FUNCTION(libSceUserService, "F0wuEvioQd4", sceUserServiceGetGlsCameraPosition);
    LIB_FUNCTION(libSceUserService, "GkcHilidQHk", sceUserServiceGetGlsCameraReflection);
    LIB_FUNCTION(libSceUserService, "zBLxX8JRMoo", sceUserServiceGetGlsCameraSize);
    LIB_FUNCTION(libSceUserService, "O1nURsxyYmk", sceUserServiceGetGlsCameraTransparency);
    LIB_FUNCTION(libSceUserService, "4TOEFdmFVcI", sceUserServiceGetGlsCommunityId);
    LIB_FUNCTION(libSceUserService, "+29DSndZ9Oc", sceUserServiceGetGlsFloatingMessage);
    LIB_FUNCTION(libSceUserService, "ki81gh1yZDM", sceUserServiceGetGlsHintFlag);
    LIB_FUNCTION(libSceUserService, "zR+J2PPJgSU", sceUserServiceGetGlsInitSpectating);
    LIB_FUNCTION(libSceUserService, "8IqdtMmc5Uc", sceUserServiceGetGlsIsCameraHidden);
    LIB_FUNCTION(libSceUserService, "f5lAVp0sFNo", sceUserServiceGetGlsIsFacebookEnabled);
    LIB_FUNCTION(libSceUserService, "W3neFYAvZss", sceUserServiceGetGlsIsMuteEnabled);
    LIB_FUNCTION(libSceUserService, "4IXuUaBxzEg", sceUserServiceGetGlsIsRecDisabled);
    LIB_FUNCTION(libSceUserService, "hyW5w855fk4", sceUserServiceGetGlsIsRecievedMessageHidden);
    LIB_FUNCTION(libSceUserService, "Xp9Px0V0tas", sceUserServiceGetGlsIsTwitterEnabled);
    LIB_FUNCTION(libSceUserService, "uMkqgm70thg", sceUserServiceGetGlsLanguageFilter);
    LIB_FUNCTION(libSceUserService, "LyXzCtzleAQ", sceUserServiceGetGlsLfpsSortOrder);
    LIB_FUNCTION(libSceUserService, "CvwCMJtzp1I", sceUserServiceGetGlsLiveQuality);
    LIB_FUNCTION(libSceUserService, "Z+dzNaClq7w", sceUserServiceGetGlsLiveQuality2);
    LIB_FUNCTION(libSceUserService, "X5On-7hVCs0", sceUserServiceGetGlsLiveQuality3);
    LIB_FUNCTION(libSceUserService, "+qAE4tRMrXk", sceUserServiceGetGlsLiveQuality4);
    LIB_FUNCTION(libSceUserService, "4ys00CRU6V8", sceUserServiceGetGlsLiveQuality5);
    LIB_FUNCTION(libSceUserService, "75cwn1y2ffk", sceUserServiceGetGlsMessageFilterLevel);
    LIB_FUNCTION(libSceUserService, "+NVJMeISrM4", sceUserServiceGetGlsTtsFlags);
    LIB_FUNCTION(libSceUserService, "eQrBbMmZ1Ss", sceUserServiceGetGlsTtsPitch);
    LIB_FUNCTION(libSceUserService, "BCDA6jn4HVY", sceUserServiceGetGlsTtsSpeed);
    LIB_FUNCTION(libSceUserService, "SBurFYk7M74", sceUserServiceGetGlsTtsVolume);
    LIB_FUNCTION(libSceUserService, "YVzw4T1fnS4", sceUserServiceGetHmuBrightness);
    LIB_FUNCTION(libSceUserService, "O8ONJV3b8jg", sceUserServiceGetHmuZoom);
    LIB_FUNCTION(libSceUserService, "VjLkKY0CQew", sceUserServiceGetHoldAudioOutDevice);
    LIB_FUNCTION(libSceUserService, "J-KEr4gUEvQ", sceUserServiceGetHomeDirectory);
    LIB_FUNCTION(libSceUserService, "yLNm3n7fgpw", sceUserServiceGetImeAutoCapitalEnabled);
    LIB_FUNCTION(libSceUserService, "gnViUj0ab8U", sceUserServiceGetImeInitFlag);
    LIB_FUNCTION(libSceUserService, "zru8Zhuy1UY", sceUserServiceGetImeInputType);
    LIB_FUNCTION(libSceUserService, "2-b8QbU+HNc", sceUserServiceGetImeLastUnit);
    LIB_FUNCTION(libSceUserService, "NNblpSGxrY8", sceUserServiceGetImePointerMode);
    LIB_FUNCTION(libSceUserService, "YUhBM-ASEcA", sceUserServiceGetImePredictiveTextEnabled);
    LIB_FUNCTION(libSceUserService, "IWEla-izyTs", sceUserServiceGetImeRunCount);
    LIB_FUNCTION(libSceUserService, "CdWp0oHWGr0", sceUserServiceGetInitialUser);
    LIB_FUNCTION(libSceUserService, "PQlF4cjUz9U", sceUserServiceGetIPDLeft);
    LIB_FUNCTION(libSceUserService, "UDx67PTzB20", sceUserServiceGetIPDRight);
    LIB_FUNCTION(libSceUserService, "IKk3EGj+xRI", sceUserServiceGetIsFakePlus);
    LIB_FUNCTION(libSceUserService, "MzVmbq2IVCo", sceUserServiceGetIsQuickSignup);
    LIB_FUNCTION(libSceUserService, "Lgi5A4fQwHc", sceUserServiceGetIsRemotePlayAllowed);
    LIB_FUNCTION(libSceUserService, "u-dCVE6fQAU", sceUserServiceGetJapaneseInputType);
    LIB_FUNCTION(libSceUserService, "Ta52bXx5Tek", sceUserServiceGetKeyboardType);
    LIB_FUNCTION(libSceUserService, "XUT7ad-BUMc", sceUserServiceGetKeyRepeatSpeed);
    LIB_FUNCTION(libSceUserService, "iWpzXixD0UE", sceUserServiceGetKeyRepeatStartingTime);
    LIB_FUNCTION(libSceUserService, "uAPBw-7641s", sceUserServiceGetKratosPrimaryUser);
    LIB_FUNCTION(libSceUserService, "4nUbGGBcGco", sceUserServiceGetLastLoginOrder);
    LIB_FUNCTION(libSceUserService, "q+7UTGELzj4", sceUserServiceGetLightBarBaseBrightness);
    LIB_FUNCTION(libSceUserService, "QNk7qD4dlD4", sceUserServiceGetLoginFlag);
    LIB_FUNCTION(libSceUserService, "fPhymKNvK-A", sceUserServiceGetLoginUserIdList);
    LIB_FUNCTION(libSceUserService, "YfDgKz5SolU", sceUserServiceGetMicLevel);
    LIB_FUNCTION(libSceUserService, "sukPd-xBDjM", sceUserServiceGetMouseHandType);
    LIB_FUNCTION(libSceUserService, "Y5zgw69ndoE", sceUserServiceGetMousePointerSpeed);
    LIB_FUNCTION(libSceUserService, "3oqgIFPVkV8", sceUserServiceGetNotificationBehavior);
    LIB_FUNCTION(libSceUserService, "5iqtUryI-hI", sceUserServiceGetNotificationSettings);
    LIB_FUNCTION(libSceUserService, "6dfDreosXGY", sceUserServiceGetNpAccountId);
    LIB_FUNCTION(libSceUserService, "Veo1PbQZzG4", sceUserServiceGetNpAccountUpgradeFlag);
    LIB_FUNCTION(libSceUserService, "OySMIASmH0Y", sceUserServiceGetNpAge);
    LIB_FUNCTION(libSceUserService, "nlOWAiRyxkA", sceUserServiceGetNpAuthErrorFlag);
    LIB_FUNCTION(libSceUserService, "8vhI2SwEfes", sceUserServiceGetNpCountryCode);
    LIB_FUNCTION(libSceUserService, "YyC7QCLoSxY", sceUserServiceGetNpDateOfBirth);
    LIB_FUNCTION(libSceUserService, "-YcNkLzNGmY", sceUserServiceGetNpEnv);
    LIB_FUNCTION(libSceUserService, "J4ten1IOe5w", sceUserServiceGetNpLanguageCode);
    LIB_FUNCTION(libSceUserService, "ruF+U6DexT4", sceUserServiceGetNpLanguageCode2);
    LIB_FUNCTION(libSceUserService, "W5RgPUuv35Y", sceUserServiceGetNpLoginId);
    LIB_FUNCTION(libSceUserService, "j-CnRJn3K+Q", sceUserServiceGetNpMAccountId);
    LIB_FUNCTION(libSceUserService, "5Ds-y6A1nAI", sceUserServiceGetNpNpId);
    LIB_FUNCTION(libSceUserService, "auc64RJAcus", sceUserServiceGetNpOfflineAccountAdult);
    LIB_FUNCTION(libSceUserService, "fEy0EW0AR18", sceUserServiceGetNpOfflineAccountId);
    LIB_FUNCTION(libSceUserService, "if-BeWwY0aU", sceUserServiceGetNpOnlineId);
    LIB_FUNCTION(libSceUserService, "wCGnkXhpRL4", sceUserServiceGetNpSubAccount);
    LIB_FUNCTION(libSceUserService, "zNvCnHpkPmM", sceUserServiceGetPadSpeakerVolume);
    LIB_FUNCTION(libSceUserService, "lXKtAHMrwig", sceUserServiceGetParentalBdAge);
    LIB_FUNCTION(libSceUserService, "t04S4aC0LCM", sceUserServiceGetParentalBrowser);
    LIB_FUNCTION(libSceUserService, "5vtFYXFJ7OU", sceUserServiceGetParentalDvd);
    LIB_FUNCTION(libSceUserService, "d9DOmIk9-y4", sceUserServiceGetParentalDvdRegion);
    LIB_FUNCTION(libSceUserService, "OdiXSuoIK7c", sceUserServiceGetParentalGame);
    LIB_FUNCTION(libSceUserService, "oXARzvLAiyc", sceUserServiceGetParentalGameAgeLevel);
    LIB_FUNCTION(libSceUserService, "yXvfR+AcgaY", sceUserServiceGetParentalMorpheus);
    LIB_FUNCTION(libSceUserService, "UeIv6aNXlOw", sceUserServiceGetPartyMuteList);
    LIB_FUNCTION(libSceUserService, "aq1jwlgyOV4", sceUserServiceGetPartyMuteListA);
    LIB_FUNCTION(libSceUserService, "yARnQeWzhdM", sceUserServiceGetPartySettingFlags);
    LIB_FUNCTION(libSceUserService, "X5rJZNDZ2Ss", sceUserServiceGetPasscode);
    LIB_FUNCTION(libSceUserService, "m1h-E6BU6CA", sceUserServiceGetPbtcAdditionalTime);
    LIB_FUNCTION(libSceUserService, "HsOlaoGngDc", sceUserServiceGetPbtcFlag);
    LIB_FUNCTION(libSceUserService, "3DuTkVXaj9Y", sceUserServiceGetPbtcFridayDuration);
    LIB_FUNCTION(libSceUserService, "5dM-i0Ox2d8", sceUserServiceGetPbtcFridayHoursEnd);
    LIB_FUNCTION(libSceUserService, "vcd5Kfs1QeA", sceUserServiceGetPbtcFridayHoursStart);
    LIB_FUNCTION(libSceUserService, "Q5Um9Yri-VA", sceUserServiceGetPbtcMode);
    LIB_FUNCTION(libSceUserService, "NnvYm9PFJiw", sceUserServiceGetPbtcMondayDuration);
    LIB_FUNCTION(libSceUserService, "42K0F17ml9c", sceUserServiceGetPbtcMondayHoursEnd);
    LIB_FUNCTION(libSceUserService, "WunW7G5bHYo", sceUserServiceGetPbtcMondayHoursStart);
    LIB_FUNCTION(libSceUserService, "JrFGcFUL0lg", sceUserServiceGetPbtcPlayTime);
    LIB_FUNCTION(libSceUserService, "R6ldE-2ON1w", sceUserServiceGetPbtcPlayTimeLastUpdated);
    LIB_FUNCTION(libSceUserService, "DembpCGx9DU", sceUserServiceGetPbtcSaturdayDuration);
    LIB_FUNCTION(libSceUserService, "Cf8NftzheE4", sceUserServiceGetPbtcSaturdayHoursEnd);
    LIB_FUNCTION(libSceUserService, "+1qj-S-k6m0", sceUserServiceGetPbtcSaturdayHoursStart);
    LIB_FUNCTION(libSceUserService, "JVMIyR8vDec", sceUserServiceGetPbtcSundayDuration);
    LIB_FUNCTION(libSceUserService, "J+bKHRzY4nw", sceUserServiceGetPbtcSundayHoursEnd);
    LIB_FUNCTION(libSceUserService, "J+cECJ7CBFM", sceUserServiceGetPbtcSundayHoursStart);
    LIB_FUNCTION(libSceUserService, "z-hJNdfLRN0", sceUserServiceGetPbtcThursdayDuration);
    LIB_FUNCTION(libSceUserService, "BkOBCo0sdLM", sceUserServiceGetPbtcThursdayHoursEnd);
    LIB_FUNCTION(libSceUserService, "T70Qyzo51uw", sceUserServiceGetPbtcThursdayHoursStart);
    LIB_FUNCTION(libSceUserService, "UPDgXiV1Zp0", sceUserServiceGetPbtcTuesdayDuration);
    LIB_FUNCTION(libSceUserService, "Kpds+6CpTus", sceUserServiceGetPbtcTuesdayHoursEnd);
    LIB_FUNCTION(libSceUserService, "azCh0Ibz8ls", sceUserServiceGetPbtcTuesdayHoursStart);
    LIB_FUNCTION(libSceUserService, "NjEMsEjXlTY", sceUserServiceGetPbtcTzOffset);
    LIB_FUNCTION(libSceUserService, "VwF4r--aouQ", sceUserServiceGetPbtcWednesdayDuration);
    LIB_FUNCTION(libSceUserService, "nxGZSi5FEwc", sceUserServiceGetPbtcWednesdayHoursEnd);
    LIB_FUNCTION(libSceUserService, "7Wes8MVwuoM", sceUserServiceGetPbtcWednesdayHoursStart);
    LIB_FUNCTION(libSceUserService, "yAWUqugjPvE", sceUserServiceGetPlayTogetherFlags);
    LIB_FUNCTION(libSceUserService, "VSQR9qYpaCM", sceUserServiceGetPsnPasswordForDebug);
    LIB_FUNCTION(libSceUserService, "OVdVBcejvmQ", sceUserServiceGetRegisteredHomeUserIdList);
    LIB_FUNCTION(libSceUserService, "5EiQCnL2G1Y", sceUserServiceGetRegisteredUserIdList);
    LIB_FUNCTION(libSceUserService, "UxrSdH6jA3E", sceUserServiceGetSaveDataAutoUpload);
    LIB_FUNCTION(libSceUserService, "pVsEKLk5bIA", sceUserServiceGetSaveDataSort);
    LIB_FUNCTION(libSceUserService, "88+nqBN-SQM", sceUserServiceGetSaveDataTutorialFlag);
    LIB_FUNCTION(libSceUserService, "xzQVBcKYoI8", sceUserServiceGetSecureHomeDirectory);
    LIB_FUNCTION(libSceUserService, "zsJcWtE81Rk", sceUserServiceGetShareButtonAssign);
    LIB_FUNCTION(libSceUserService, "NjhK36GfEGQ", sceUserServiceGetShareDailymotionAccessToken);
    LIB_FUNCTION(libSceUserService, "t-I2Lbj8a+0", sceUserServiceGetShareDailymotionRefreshToken);
    LIB_FUNCTION(libSceUserService, "lrPF-kNBPro", sceUserServiceGetSharePlayFlags);
    LIB_FUNCTION(libSceUserService, "eC88db1i-f8", sceUserServiceGetSharePlayFramerateHost);
    LIB_FUNCTION(libSceUserService, "ttiSviAPLXI", sceUserServiceGetSharePlayResolutionHost);
    LIB_FUNCTION(libSceUserService, "YnXM2saZkl4", sceUserServiceGetShareStatus);
    LIB_FUNCTION(libSceUserService, "wMtSHLNAVj0", sceUserServiceGetShareStatus2);
    LIB_FUNCTION(libSceUserService, "8no2rlDjl7o", sceUserServiceGetSystemLoggerHashedAccountId);
    LIB_FUNCTION(libSceUserService, "vW2qWKYmlvw", sceUserServiceGetSystemLoggerHashedAccountIdClockType);
    LIB_FUNCTION(libSceUserService, "Zr4h+Bbx0do", sceUserServiceGetSystemLoggerHashedAccountIdParam);
    LIB_FUNCTION(libSceUserService, "cf9BIMy4muY", sceUserServiceGetSystemLoggerHashedAccountIdTtl);
    LIB_FUNCTION(libSceUserService, "AGDKupLjTZM", sceUserServiceGetTeamShowAboutTeam);
    LIB_FUNCTION(libSceUserService, "EZJecX+WvJc", sceUserServiceGetThemeBgImageDimmer);
    LIB_FUNCTION(libSceUserService, "POVfvCDcVUw", sceUserServiceGetThemeBgImageWaveColor);
    LIB_FUNCTION(libSceUserService, "qI2HG1pV+OA", sceUserServiceGetThemeBgImageZoom);
    LIB_FUNCTION(libSceUserService, "x6m8P9DBPSc", sceUserServiceGetThemeEntitlementId);
    LIB_FUNCTION(libSceUserService, "K8Nh6fhmYkc", sceUserServiceGetThemeHomeShareOwner);
    LIB_FUNCTION(libSceUserService, "EgEPXDie5XQ", sceUserServiceGetThemeTextShadow);
    LIB_FUNCTION(libSceUserService, "WaHZGp0Vn2k", sceUserServiceGetThemeWaveColor);
    LIB_FUNCTION(libSceUserService, "IxCpDYsiTX0", sceUserServiceGetTopMenuLimitItem);
    LIB_FUNCTION(libSceUserService, "SykFcJEGvz4", sceUserServiceGetTopMenuNotificationFlag);
    LIB_FUNCTION(libSceUserService, "MG+ObGDYePw", sceUserServiceGetTopMenuTutorialFlag);
    LIB_FUNCTION(libSceUserService, "oXVAQutr3Ns", sceUserServiceGetTraditionalChineseInputType);
    LIB_FUNCTION(libSceUserService, "lUoqwTQu4Go", sceUserServiceGetUserColor);
    LIB_FUNCTION(libSceUserService, "1+nxJ4awLH8", sceUserServiceGetUserGroupName);
    LIB_FUNCTION(libSceUserService, "ga2z3AAn8XI", sceUserServiceGetUserGroupNameList);
    LIB_FUNCTION(libSceUserService, "xzdhJrL3Hns", sceUserServiceGetUserGroupNum);
    LIB_FUNCTION(libSceUserService, "1xxcMiGu2fo", sceUserServiceGetUserName);
    LIB_FUNCTION(libSceUserService, "RJX7T4sjNgI", sceUserServiceGetUserStatus);
    LIB_FUNCTION(libSceUserService, "O0mtfoE5Cek", sceUserServiceGetVibrationEnabled);
    LIB_FUNCTION(libSceUserService, "T4L2vVa0zuA", sceUserServiceGetVoiceRecognitionLastUsedOsk);
    LIB_FUNCTION(libSceUserService, "-jRGLt2Dbe4", sceUserServiceGetVoiceRecognitionTutorialState);
    LIB_FUNCTION(libSceUserService, "ld396XJQPgM", sceUserServiceGetVolumeForController);
    LIB_FUNCTION(libSceUserService, "TEsQ0HWJ8R4", sceUserServiceGetVolumeForGenericUSB);
    LIB_FUNCTION(libSceUserService, "r2QuHIT8u9I", sceUserServiceGetVolumeForMorpheusSidetone);
    LIB_FUNCTION(libSceUserService, "3UZADLBXpiA", sceUserServiceGetVolumeForSidetone);
    LIB_FUNCTION(libSceUserService, "j3YMu1MVNNo", sceUserServiceInitialize);
    LIB_FUNCTION(libSceUserService, "az-0R6eviZ0", sceUserServiceInitialize2);
    LIB_FUNCTION(libSceUserService, "FnWkLNOmJXw", sceUserServiceIsGuestUser);
    LIB_FUNCTION(libSceUserService, "mNnB2PWMSgw", sceUserServiceIsKratosPrimaryUser);
    LIB_FUNCTION(libSceUserService, "pZL154KvMjU", sceUserServiceIsKratosUser);
    LIB_FUNCTION(libSceUserService, "MZxH8029+Wg", sceUserServiceIsLoggedIn);
    LIB_FUNCTION(libSceUserService, "hTdcWcUUcrk", sceUserServiceIsLoggedInWithoutLock);
    LIB_FUNCTION(libSceUserService, "-7XgCmEwKrs", sceUserServiceIsSharePlayClientUser);
    LIB_FUNCTION(libSceUserService, "TLrDgrPYTDo", sceUserServiceIsUserStorageAccountBound);
    LIB_FUNCTION(libSceUserService, "uvVR70ZxFrQ", sceUserServiceLogin);
    LIB_FUNCTION(libSceUserService, "3T9y5xDcfOk", sceUserServiceLogout);
    LIB_FUNCTION(libSceUserService, "wuI7c7UNk0A", sceUserServiceRegisterEventCallback);
    LIB_FUNCTION(libSceUserService, "SfGVfyEN8iw", sceUserServiceSetAccessibilityKeyremapData);
    LIB_FUNCTION(libSceUserService, "ZP0ti1CRxNA", sceUserServiceSetAccessibilityKeyremapEnable);
    LIB_FUNCTION(libSceUserService, "HKu68cVzctg", sceUserServiceSetAccessibilityZoom);
    LIB_FUNCTION(libSceUserService, "vC-uSETCFUY", sceUserServiceSetAccountRemarks);
    LIB_FUNCTION(libSceUserService, "gBLMGhB6B9E", sceUserServiceSetAgeVerified);
    LIB_FUNCTION(libSceUserService, "7IiUdURpH0k", sceUserServiceSetAppearOfflineSetting);
    LIB_FUNCTION(libSceUserService, "b5-tnLcyUQE", sceUserServiceSetAppSortOrder);
    LIB_FUNCTION(libSceUserService, "u-E+6d9PiP8", sceUserServiceSetAutoLoginEnabled);
    LIB_FUNCTION(libSceUserService, "feqktbQD1eo", sceUserServiceSetCreatedVersion);
    LIB_FUNCTION(libSceUserService, "m8VtSd5I5og", sceUserServiceSetDiscPlayerFlag);
    LIB_FUNCTION(libSceUserService, "wV3jlvsT5jA", sceUserServiceSetEventCalendarType);
    LIB_FUNCTION(libSceUserService, "rez819wV7AU", sceUserServiceSetEventFilterTeamEvent);
    LIB_FUNCTION(libSceUserService, "uhwssTtt3yo", sceUserServiceSetEventSortEvent);
    LIB_FUNCTION(libSceUserService, "XEgdhGfqRpI", sceUserServiceSetEventSortTitle);
    LIB_FUNCTION(libSceUserService, "Ty9wanVDC9k", sceUserServiceSetEventUiFlag);
    LIB_FUNCTION(libSceUserService, "snOzH0NQyO0", sceUserServiceSetFaceRecognitionDeleteCount);
    LIB_FUNCTION(libSceUserService, "jiMNYgxzT-4", sceUserServiceSetFaceRecognitionRegisterCount);
    LIB_FUNCTION(libSceUserService, "M9noOXMhlGo", sceUserServiceSetFileBrowserFilter);
    LIB_FUNCTION(libSceUserService, "Xy4rq8gpYHU", sceUserServiceSetFileBrowserSortContent);
    LIB_FUNCTION(libSceUserService, "wN5zRLw4J6A", sceUserServiceSetFileBrowserSortTitle);
    LIB_FUNCTION(libSceUserService, "hP2q9Eb5hf0", sceUserServiceSetFileSelectorFilter);
    LIB_FUNCTION(libSceUserService, "Fl52JeSLPyw", sceUserServiceSetFileSelectorSortContent);
    LIB_FUNCTION(libSceUserService, "Llv693Nx+nU", sceUserServiceSetFileSelectorSortTitle);
    LIB_FUNCTION(libSceUserService, "MgBIXUkGtpE", sceUserServiceSetForegroundUser);
    LIB_FUNCTION(libSceUserService, "fK4AIM0knFQ", sceUserServiceSetFriendCustomListLastFocus);
    LIB_FUNCTION(libSceUserService, "5cK+UC54Oz4", sceUserServiceSetFriendFlag);
    LIB_FUNCTION(libSceUserService, "VEUKQumI5B8", sceUserServiceSetGlsAccessTokenNiconicoLive);
    LIB_FUNCTION(libSceUserService, "0D2xtHQYxII", sceUserServiceSetGlsAccessTokenTwitch);
    LIB_FUNCTION(libSceUserService, "vdBd3PMBFp4", sceUserServiceSetGlsAccessTokenUstream);
    LIB_FUNCTION(libSceUserService, "TerdSx+FXrc", sceUserServiceSetGlsAnonymousUserId);
    LIB_FUNCTION(libSceUserService, "UdZhN1nVYfw", sceUserServiceSetGlsBcTags);
    LIB_FUNCTION(libSceUserService, "hJ5gj+Pv3-M", sceUserServiceSetGlsBcTitle);
    LIB_FUNCTION(libSceUserService, "OALd6SmF220", sceUserServiceSetGlsBroadcastChannel);
    LIB_FUNCTION(libSceUserService, "ZopdvNlYFHc", sceUserServiceSetGlsBroadcastersComment);
    LIB_FUNCTION(libSceUserService, "f5DDIXCTxww", sceUserServiceSetGlsBroadcastersCommentColor);
    LIB_FUNCTION(libSceUserService, "LIBEeNNfeQo", sceUserServiceSetGlsBroadcastService);
    LIB_FUNCTION(libSceUserService, "RdAvEmks-ZE", sceUserServiceSetGlsBroadcastUiLayout);
    LIB_FUNCTION(libSceUserService, "HYMgE5B62QY", sceUserServiceSetGlsCamCrop);
    LIB_FUNCTION(libSceUserService, "N-xzO5-livc", sceUserServiceSetGlsCameraBgFilter);
    LIB_FUNCTION(libSceUserService, "GxqMYA60BII", sceUserServiceSetGlsCameraBrightness);
    LIB_FUNCTION(libSceUserService, "Di05lHWmCLU", sceUserServiceSetGlsCameraChromaKeyLevel);
    LIB_FUNCTION(libSceUserService, "gGbu3TZiXeU", sceUserServiceSetGlsCameraContrast);
    LIB_FUNCTION(libSceUserService, "8PXQIdRsZIE", sceUserServiceSetGlsCameraDepthLevel);
    LIB_FUNCTION(libSceUserService, "56bliV+tc0Y", sceUserServiceSetGlsCameraEdgeLevel);
    LIB_FUNCTION(libSceUserService, "ghjrbwjC0VE", sceUserServiceSetGlsCameraEffect);
    LIB_FUNCTION(libSceUserService, "YnBnZpr3UJg", sceUserServiceSetGlsCameraEliminationLevel);
    LIB_FUNCTION(libSceUserService, "wWZzH-BwWuA", sceUserServiceSetGlsCameraPosition);
    LIB_FUNCTION(libSceUserService, "pnHR-aj9edo", sceUserServiceSetGlsCameraReflection);
    LIB_FUNCTION(libSceUserService, "rriXMS0a7BM", sceUserServiceSetGlsCameraSize);
    LIB_FUNCTION(libSceUserService, "0e0wzFADy0I", sceUserServiceSetGlsCameraTransparency);
    LIB_FUNCTION(libSceUserService, "wQDizdO49CA", sceUserServiceSetGlsCommunityId);
    LIB_FUNCTION(libSceUserService, "t1oU0+93b+s", sceUserServiceSetGlsFloatingMessage);
    LIB_FUNCTION(libSceUserService, "bdJdX2bKo2E", sceUserServiceSetGlsHintFlag);
    LIB_FUNCTION(libSceUserService, "vRgpAhKJJ+M", sceUserServiceSetGlsInitSpectating);
    LIB_FUNCTION(libSceUserService, "EjxE+-VvuJ4", sceUserServiceSetGlsIsCameraHidden);
    LIB_FUNCTION(libSceUserService, "HfQTiMSCHJk", sceUserServiceSetGlsIsFacebookEnabled);
    LIB_FUNCTION(libSceUserService, "63t6w0MgG8I", sceUserServiceSetGlsIsMuteEnabled);
    LIB_FUNCTION(libSceUserService, "6oZ3DZGzjIE", sceUserServiceSetGlsIsRecDisabled);
    LIB_FUNCTION(libSceUserService, "AmJ3FJxT7r8", sceUserServiceSetGlsIsRecievedMessageHidden);
    LIB_FUNCTION(libSceUserService, "lsdxBeRnEes", sceUserServiceSetGlsIsTwitterEnabled);
    LIB_FUNCTION(libSceUserService, "wgVAwa31l0E", sceUserServiceSetGlsLanguageFilter);
    LIB_FUNCTION(libSceUserService, "rDkflpHzrRE", sceUserServiceSetGlsLfpsSortOrder);
    LIB_FUNCTION(libSceUserService, "qT8-eJKe+rI", sceUserServiceSetGlsLiveQuality);
    LIB_FUNCTION(libSceUserService, "hQ72M-YRb8g", sceUserServiceSetGlsLiveQuality2);
    LIB_FUNCTION(libSceUserService, "ZWAUCzgSQ2Q", sceUserServiceSetGlsLiveQuality3);
    LIB_FUNCTION(libSceUserService, "HwFpasG4+kM", sceUserServiceSetGlsLiveQuality4);
    LIB_FUNCTION(libSceUserService, "Ov8hs+c1GNY", sceUserServiceSetGlsLiveQuality5);
    LIB_FUNCTION(libSceUserService, "fm7XpsO++lk", sceUserServiceSetGlsMessageFilterLevel);
    LIB_FUNCTION(libSceUserService, "Lge4s3h8BFA", sceUserServiceSetGlsTtsFlags);
    LIB_FUNCTION(libSceUserService, "NB9-D-o3hN0", sceUserServiceSetGlsTtsPitch);
    LIB_FUNCTION(libSceUserService, "2EWfAroUQE4", sceUserServiceSetGlsTtsSpeed);
    LIB_FUNCTION(libSceUserService, "QzeIQXyavtU", sceUserServiceSetGlsTtsVolume);
    LIB_FUNCTION(libSceUserService, "WU5s+cPzO8Y", sceUserServiceSetHmuBrightness);
    LIB_FUNCTION(libSceUserService, "gQh8NaCbRqo", sceUserServiceSetHmuZoom);
    LIB_FUNCTION(libSceUserService, "7pif5RySi+s", sceUserServiceSetHoldAudioOutDevice);
    LIB_FUNCTION(libSceUserService, "8TGeI5PAabg", sceUserServiceSetImeAutoCapitalEnabled);
    LIB_FUNCTION(libSceUserService, "3fcBoTACkWY", sceUserServiceSetImeInitFlag);
    LIB_FUNCTION(libSceUserService, "Ghu0khDguq8", sceUserServiceSetImeInputType);
    LIB_FUNCTION(libSceUserService, "hjlUn9UCgXg", sceUserServiceSetImeLastUnit);
    LIB_FUNCTION(libSceUserService, "19uCF96mfos", sceUserServiceSetImePointerMode);
    LIB_FUNCTION(libSceUserService, "NiwMhCbg764", sceUserServiceSetImePredictiveTextEnabled);
    LIB_FUNCTION(libSceUserService, "AZFXXpZJEPI", sceUserServiceSetImeRunCount);
    LIB_FUNCTION(libSceUserService, "Izy+4XmTBB8", sceUserServiceSetIPDLeft);
    LIB_FUNCTION(libSceUserService, "z-lbCrpteB4", sceUserServiceSetIPDRight);
    LIB_FUNCTION(libSceUserService, "7SE4sjhlOCI", sceUserServiceSetIsFakePlus);
    LIB_FUNCTION(libSceUserService, "nNn8Gnn+E6Y", sceUserServiceSetIsQuickSignup);
    LIB_FUNCTION(libSceUserService, "AQ680L4Sr74", sceUserServiceSetIsRemotePlayAllowed);
    LIB_FUNCTION(libSceUserService, "lAR1nkEoMBo", sceUserServiceSetJapaneseInputType);
    LIB_FUNCTION(libSceUserService, "dCdhOJIOtR4", sceUserServiceSetKeyboardType);
    LIB_FUNCTION(libSceUserService, "zs4i9SEHy0g", sceUserServiceSetKeyRepeatSpeed);
    LIB_FUNCTION(libSceUserService, "FfXgMSmZLfk", sceUserServiceSetKeyRepeatStartingTime);
    LIB_FUNCTION(libSceUserService, "dlBQfiDOklQ", sceUserServiceSetLightBarBaseBrightness);
    LIB_FUNCTION(libSceUserService, "Zdd5gybtsi0", sceUserServiceSetLoginFlag);
    LIB_FUNCTION(libSceUserService, "c9U2pk4Ao9w", sceUserServiceSetMicLevel);
    LIB_FUNCTION(libSceUserService, "lg2I8bETiZo", sceUserServiceSetMouseHandType);
    LIB_FUNCTION(libSceUserService, "omf6BE2-FPo", sceUserServiceSetMousePointerSpeed);
    LIB_FUNCTION(libSceUserService, "uisYUWMn-+U", sceUserServiceSetNotificationBehavior);
    LIB_FUNCTION(libSceUserService, "X9Jgur0QtLE", sceUserServiceSetNotificationSettings);
    LIB_FUNCTION(libSceUserService, "SkE5SnCFjQk", sceUserServiceSetNpAccountUpgradeFlag);
    LIB_FUNCTION(libSceUserService, "nGacpiUONQ0", sceUserServiceSetNpAge);
    LIB_FUNCTION(libSceUserService, "om4jx+pJlQo", sceUserServiceSetNpAuthErrorFlag);
    LIB_FUNCTION(libSceUserService, "Z5t2LiajkAQ", sceUserServiceSetNpCountryCode);
    LIB_FUNCTION(libSceUserService, "cGvpAO63abg", sceUserServiceSetNpDateOfBirth);
    LIB_FUNCTION(libSceUserService, "JifncjTlXV8", sceUserServiceSetNpEnv);
    LIB_FUNCTION(libSceUserService, "D7lbcn6Uxho", sceUserServiceSetNpLanguageCode);
    LIB_FUNCTION(libSceUserService, "oHRrt1cfbBI", sceUserServiceSetNpLanguageCode2);
    LIB_FUNCTION(libSceUserService, "Zgq19lM+u2U", sceUserServiceSetNpLoginId);
    LIB_FUNCTION(libSceUserService, "8W+8vFlIPuA", sceUserServiceSetNpMAccountId);
    LIB_FUNCTION(libSceUserService, "0Xsfib8bq3M", sceUserServiceSetNpNpId);
    LIB_FUNCTION(libSceUserService, "j6FgkXhxp1Y", sceUserServiceSetNpOfflineAccountAdult);
    LIB_FUNCTION(libSceUserService, "pubVXAG+Juc", sceUserServiceSetNpOnlineId);
    LIB_FUNCTION(libSceUserService, "ng4XlNFMiCo", sceUserServiceSetNpSubAccount);
    LIB_FUNCTION(libSceUserService, "41kc2YhzZoU", sceUserServiceSetPadSpeakerVolume);
    LIB_FUNCTION(libSceUserService, "KJw6rahYNdQ", sceUserServiceSetParentalBdAge);
    LIB_FUNCTION(libSceUserService, "6jPYBCGQgiQ", sceUserServiceSetParentalBrowser);
    LIB_FUNCTION(libSceUserService, "UT8+lb5fypc", sceUserServiceSetParentalDvd);
    LIB_FUNCTION(libSceUserService, "NJpUvo+rezg", sceUserServiceSetParentalDvdRegion);
    LIB_FUNCTION(libSceUserService, "gRI+BnPA6UI", sceUserServiceSetParentalGame);
    LIB_FUNCTION(libSceUserService, "BPFs-TiU+8Q", sceUserServiceSetParentalGameAgeLevel);
    LIB_FUNCTION(libSceUserService, "mmFgyjXMQBs", sceUserServiceSetParentalMorpheus);
    LIB_FUNCTION(libSceUserService, "ZsyQjvVFHnk", sceUserServiceSetPartyMuteList);
    LIB_FUNCTION(libSceUserService, "97ZkWubtMk0", sceUserServiceSetPartyMuteListA);
    LIB_FUNCTION(libSceUserService, "IiwhRynrDnQ", sceUserServiceSetPartySettingFlags);
    LIB_FUNCTION(libSceUserService, "7LCq4lSlmw4", sceUserServiceSetPasscode);
    LIB_FUNCTION(libSceUserService, "dukLb11bY9c", sceUserServiceSetPbtcAdditionalTime);
    LIB_FUNCTION(libSceUserService, "JK0fCuBEWJM", sceUserServiceSetPbtcFlag);
    LIB_FUNCTION(libSceUserService, "RUrfnne6Dds", sceUserServiceSetPbtcFridayDuration);
    LIB_FUNCTION(libSceUserService, "YWmKJ8pWEkw", sceUserServiceSetPbtcFridayHoursEnd);
    LIB_FUNCTION(libSceUserService, "GMLAWOO7I2Y", sceUserServiceSetPbtcFridayHoursStart);
    LIB_FUNCTION(libSceUserService, "94ZcZmcnXK4", sceUserServiceSetPbtcMode);
    LIB_FUNCTION(libSceUserService, "SoxZWGb3l0U", sceUserServiceSetPbtcMondayDuration);
    LIB_FUNCTION(libSceUserService, "uBDKFasVr2c", sceUserServiceSetPbtcMondayHoursEnd);
    LIB_FUNCTION(libSceUserService, "7XIlJQQZ2fg", sceUserServiceSetPbtcMondayHoursStart);
    LIB_FUNCTION(libSceUserService, "ABoN0o46u8E", sceUserServiceSetPbtcPlayTime);
    LIB_FUNCTION(libSceUserService, "VXdkxm-AaIg", sceUserServiceSetPbtcPlayTimeLastUpdated);
    LIB_FUNCTION(libSceUserService, "RTrsbjUnFNo", sceUserServiceSetPbtcSaturdayDuration);
    LIB_FUNCTION(libSceUserService, "8wVUn7AO8mA", sceUserServiceSetPbtcSaturdayHoursEnd);
    LIB_FUNCTION(libSceUserService, "p2NKAA3BS6k", sceUserServiceSetPbtcSaturdayHoursStart);
    LIB_FUNCTION(libSceUserService, "hGnwgvLREHM", sceUserServiceSetPbtcSundayDuration);
    LIB_FUNCTION(libSceUserService, "rp4DB+ICfcg", sceUserServiceSetPbtcSundayHoursEnd);
    LIB_FUNCTION(libSceUserService, "cTpHiHGMWpk", sceUserServiceSetPbtcSundayHoursStart);
    LIB_FUNCTION(libSceUserService, "R9vnyf-B1pU", sceUserServiceSetPbtcThursdayDuration);
    LIB_FUNCTION(libSceUserService, "W3oNrewI7bc", sceUserServiceSetPbtcThursdayHoursEnd);
    LIB_FUNCTION(libSceUserService, "JO5QXiyBcjQ", sceUserServiceSetPbtcThursdayHoursStart);
    LIB_FUNCTION(libSceUserService, "YX-64Vjk5oM", sceUserServiceSetPbtcTuesdayDuration);
    LIB_FUNCTION(libSceUserService, "MtE3Me0UJKc", sceUserServiceSetPbtcTuesdayHoursEnd);
    LIB_FUNCTION(libSceUserService, "bLfjqFmN4s4", sceUserServiceSetPbtcTuesdayHoursStart);
    LIB_FUNCTION(libSceUserService, "HsjvaxD7veE", sceUserServiceSetPbtcTzOffset);
    LIB_FUNCTION(libSceUserService, "EqfGtRCryNg", sceUserServiceSetPbtcWednesdayDuration);
    LIB_FUNCTION(libSceUserService, "uZG5rmROeg4", sceUserServiceSetPbtcWednesdayHoursEnd);
    LIB_FUNCTION(libSceUserService, "dDaO7svUM8w", sceUserServiceSetPbtcWednesdayHoursStart);
    LIB_FUNCTION(libSceUserService, "pmW5v9hORos", sceUserServiceSetPlayTogetherFlags);
    LIB_FUNCTION(libSceUserService, "nCfhbtuZbk8", sceUserServiceSetPsnPasswordForDebug);
    LIB_FUNCTION(libSceUserService, "ksUJCL0Hq20", sceUserServiceSetSaveDataAutoUpload);
    LIB_FUNCTION(libSceUserService, "pfz4rzKJc6g", sceUserServiceSetSaveDataSort);
    LIB_FUNCTION(libSceUserService, "zq45SROKj9Q", sceUserServiceSetSaveDataTutorialFlag);
    LIB_FUNCTION(libSceUserService, "bFzA3t6muvU", sceUserServiceSetShareButtonAssign);
    LIB_FUNCTION(libSceUserService, "B-WW6mNtp2s", sceUserServiceSetShareDailymotionAccessToken);
    LIB_FUNCTION(libSceUserService, "OANH5P9lV4I", sceUserServiceSetShareDailymotionRefreshToken);
    LIB_FUNCTION(libSceUserService, "CMl8mUJvSf8", sceUserServiceSetSharePlayFlags);
    LIB_FUNCTION(libSceUserService, "rB70KuquYxs", sceUserServiceSetSharePlayFramerateHost);
    LIB_FUNCTION(libSceUserService, "BhRxR+R0NFA", sceUserServiceSetSharePlayResolutionHost);
    LIB_FUNCTION(libSceUserService, "EYvRF1VUpUU", sceUserServiceSetShareStatus);
    LIB_FUNCTION(libSceUserService, "II+V6wXKS-E", sceUserServiceSetShareStatus2);
    LIB_FUNCTION(libSceUserService, "5jL7UM+AdbQ", sceUserServiceSetSystemLoggerHashedAccountId);
    LIB_FUNCTION(libSceUserService, "tNZY3tIIo0M", sceUserServiceSetSystemLoggerHashedAccountIdClockType);
    LIB_FUNCTION(libSceUserService, "U07X36vgbA0", sceUserServiceSetSystemLoggerHashedAccountIdParam);
    LIB_FUNCTION(libSceUserService, "qSgs-wwrlLU", sceUserServiceSetSystemLoggerHashedAccountIdTtl);
    LIB_FUNCTION(libSceUserService, "b6+TytWccPE", sceUserServiceSetTeamShowAboutTeam);
    LIB_FUNCTION(libSceUserService, "JZ5NzN-TGIQ", sceUserServiceSetThemeBgImageDimmer);
    LIB_FUNCTION(libSceUserService, "N4qrFLcXLpY", sceUserServiceSetThemeBgImageWaveColor);
    LIB_FUNCTION(libSceUserService, "a41mGTpWvY4", sceUserServiceSetThemeBgImageZoom);
    LIB_FUNCTION(libSceUserService, "ALyjUuyowuI", sceUserServiceSetThemeEntitlementId);
    LIB_FUNCTION(libSceUserService, "jhy6fa5a4k4", sceUserServiceSetThemeHomeShareOwner);
    LIB_FUNCTION(libSceUserService, "HkuBuYhYaPg", sceUserServiceSetThemeTextShadow);
    LIB_FUNCTION(libSceUserService, "PKHZK960qZE", sceUserServiceSetThemeWaveColor);
    LIB_FUNCTION(libSceUserService, "f7VSHQHB6Ys", sceUserServiceSetTopMenuLimitItem);
    LIB_FUNCTION(libSceUserService, "Tib8zgDd+V0", sceUserServiceSetTopMenuNotificationFlag);
    LIB_FUNCTION(libSceUserService, "8Q71i3u9lN0", sceUserServiceSetTopMenuTutorialFlag);
    LIB_FUNCTION(libSceUserService, "ZfUouUx2h8w", sceUserServiceSetTraditionalChineseInputType);
    LIB_FUNCTION(libSceUserService, "IcM2f5EoRRA", sceUserServiceSetUserGroupIndex);
    LIB_FUNCTION(libSceUserService, "QfYasZZPvoQ", sceUserServiceSetUserGroupName);
    LIB_FUNCTION(libSceUserService, "Jqu2XFr5UvA", sceUserServiceSetUserName);
    LIB_FUNCTION(libSceUserService, "cBgv9pnmunI", sceUserServiceSetUserStatus);
    LIB_FUNCTION(libSceUserService, "CokWh8qGANk", sceUserServiceSetVibrationEnabled);
    LIB_FUNCTION(libSceUserService, "z1Uh28yzDzI", sceUserServiceSetVoiceRecognitionLastUsedOsk);
    LIB_FUNCTION(libSceUserService, "1JNYgwRcANI", sceUserServiceSetVoiceRecognitionTutorialState);
    LIB_FUNCTION(libSceUserService, "4nEjiZH1LKM", sceUserServiceSetVolumeForController);
    LIB_FUNCTION(libSceUserService, "bkQ7aNx62Qg", sceUserServiceSetVolumeForGenericUSB);
    LIB_FUNCTION(libSceUserService, "7EnjUtnAN+o", sceUserServiceSetVolumeForMorpheusSidetone);
    LIB_FUNCTION(libSceUserService, "WQ-l-i2gJko", sceUserServiceSetVolumeForSidetone);
    LIB_FUNCTION(libSceUserService, "bwFjS+bX9mA", sceUserServiceTerminate);
    LIB_FUNCTION(libSceUserService, "spW--yoLQ9o", sceUserServiceUnregisterEventCallback);
    LIB_FUNCTION(libSceUserService, "isbcQWjV-qU", Func_8AC6DC4168D5FEA5);
    LIB_FUNCTION(libSceUserService, "pr3J39r9ArQ", Func_A6BDC9DFDAFD02B4);
    LIB_FUNCTION(libSceUserService, "u5SR3+a0lTw", Func_BB9491DFE6B4953C);
    LIB_FUNCTION(libSceUserService, "0rgUYD57RHc", Func_D2B814603E7B4477);
    LIB_FUNCTION(libSceUserServiceForNpToolkit, "wuI7c7UNk0A", sceUserServiceRegisterEventCallback);
    LIB_FUNCTION(libSceUserServiceForNpToolkit, "spW--yoLQ9o", sceUserServiceUnregisterEventCallback);
    LIB_FUNCTION(libSceUserServiceRegisteredUserIdList, "5EiQCnL2G1Y", sceUserServiceGetRegisteredUserIdList);
};

} // namespace Libraries::UserService
