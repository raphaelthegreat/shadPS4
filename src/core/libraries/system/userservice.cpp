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
    g_shadnet_enabled = EmulatorSettings.IsShadNetEnabled();
    module.AddExports("libSceUserServiceForShellCore", 1, "libSceUserService",
                      Hle::Export::Func<&sceUserServiceInitializeForShellCore, "Psl9mfs3duM">,
                      Hle::Export::Func<&sceUserServiceTerminateForShellCore, "CydP+QtA0KI">);

    module.AddExports(
        "libSceUserService", 1, "libSceUserService",
        Hle::Export::Func<&sceUserServiceDestroyUser, "GC18r56Bp7Y">,
        Hle::Export::Func<&sceUserServiceGetAccessibilityKeyremapData, "g6ojqW3c8Z4">,
        Hle::Export::Func<&sceUserServiceGetAccessibilityKeyremapEnable, "xrtki9sUopg">,
        Hle::Export::Func<&sceUserServiceGetAccessibilityPressAndHoldDelay, "ZKJtxdgvzwg">,
        Hle::Export::Func<&sceUserServiceGetAccessibilityVibration, "qWYHOFwqCxY">,
        Hle::Export::Func<&sceUserServiceGetAccessibilityZoom, "1zDEFUmBdoo">,
        Hle::Export::Func<&sceUserServiceGetAccessibilityZoomEnabled, "hD-H81EN9Vg">,
        Hle::Export::Func<&sceUserServiceGetAccountRemarks, "7zu3F7ykVeo">,
        Hle::Export::Func<&sceUserServiceGetAgeVerified, "oJzfZxZchX4">,
        Hle::Export::Func<&sceUserServiceGetAppearOfflineSetting, "6r4hDyrRUGg">,
        Hle::Export::Func<&sceUserServiceGetAppSortOrder, "PhXZbj4wVhE">,
        Hle::Export::Func<&sceUserServiceGetAutoLoginEnabled, "nqDEnj7M0QE">,
        Hle::Export::Func<&sceUserServiceGetCreatedVersion, "WGXOvoUwrOs">,
        Hle::Export::Func<&sceUserServiceGetCurrentUserGroupIndex, "5G-MA1x5utw">,
        Hle::Export::Func<&sceUserServiceGetDefaultNewUserGroupName, "1U5cFdTdso0">,
        Hle::Export::Func<&sceUserServiceGetDeletedUserInfo, "NiTGNLkBc-Q">,
        Hle::Export::Func<&sceUserServiceGetDiscPlayerFlag, "RdpmnHZ3Q9M">,
        Hle::Export::Func<&sceUserServiceGetEvent, "yH17Q6NWtVg">,
        Hle::Export::Func<&sceUserServiceGetEventCalendarType, "zs60MvClEkc">,
        Hle::Export::Func<&sceUserServiceGetEventFilterTeamEvent, "TwELPoqW8tA">,
        Hle::Export::Func<&sceUserServiceGetEventSortEvent, "ygVuZ1Hb-nc">,
        Hle::Export::Func<&sceUserServiceGetEventSortTitle, "aaC3005VtY4">,
        Hle::Export::Func<&sceUserServiceGetEventUiFlag, "kUaJUV1b+PM">,
        Hle::Export::Func<&sceUserServiceGetEventVsh, "3wTtZ3c2+0A">,
        Hle::Export::Func<&sceUserServiceGetFaceRecognitionDeleteCount, "uRU0lQe+9xY">,
        Hle::Export::Func<&sceUserServiceGetFaceRecognitionRegisterCount, "fbCC0yo2pVQ">,
        Hle::Export::Func<&sceUserServiceGetFileBrowserFilter, "k-7kxXGr+r0">,
        Hle::Export::Func<&sceUserServiceGetFileBrowserSortContent, "fCBpPJbELDk">,
        Hle::Export::Func<&sceUserServiceGetFileBrowserSortTitle, "UYR9fcPXDUE">,
        Hle::Export::Func<&sceUserServiceGetFileSelectorFilter, "FsOBy3JfbrM">,
        Hle::Export::Func<&sceUserServiceGetFileSelectorSortContent, "IAB7wscPwio">,
        Hle::Export::Func<&sceUserServiceGetFileSelectorSortTitle, "6Et3d4p1u8c">,
        Hle::Export::Func<&sceUserServiceGetForegroundUser, "eNb53LQJmIM">,
        Hle::Export::Func<&sceUserServiceGetFriendCustomListLastFocus, "eMGF77hKF6U">,
        Hle::Export::Func<&sceUserServiceGetFriendFlag, "wBGmrRTUC14">,
        Hle::Export::Func<&sceUserServiceGetGlsAccessTokenNiconicoLive, "64PEUYPuK98">,
        Hle::Export::Func<&sceUserServiceGetGlsAccessTokenTwitch, "8Y+aDvVGLiw">,
        Hle::Export::Func<&sceUserServiceGetGlsAccessTokenUstream, "V7ZG7V+dd08">,
        Hle::Export::Func<&sceUserServiceGetGlsAnonymousUserId, "QqZ1A3vukFM">,
        Hle::Export::Func<&sceUserServiceGetGlsBcTags, "FP4TKrdRXXM">,
        Hle::Export::Func<&sceUserServiceGetGlsBcTitle, "yX-TpbFAYxo">,
        Hle::Export::Func<&sceUserServiceGetGlsBroadcastChannel, "Mm4+PSflHbM">,
        Hle::Export::Func<&sceUserServiceGetGlsBroadcastersComment, "NpEYVDOyjRk">,
        Hle::Export::Func<&sceUserServiceGetGlsBroadcastersCommentColor, "WvM21J1SI0U">,
        Hle::Export::Func<&sceUserServiceGetGlsBroadcastService, "HxNRiCWfVFw">,
        Hle::Export::Func<&sceUserServiceGetGlsBroadcastUiLayout, "6ZQ4kfhM37c">,
        Hle::Export::Func<&sceUserServiceGetGlsCamCrop, "YmmFiEoegko">,
        Hle::Export::Func<&sceUserServiceGetGlsCameraBgFilter, "Y5U66nk0bUc">,
        Hle::Export::Func<&sceUserServiceGetGlsCameraBrightness, "LbQ-jU9jOsk">,
        Hle::Export::Func<&sceUserServiceGetGlsCameraChromaKeyLevel, "91kOKRnkrhE">,
        Hle::Export::Func<&sceUserServiceGetGlsCameraContrast, "1ppzHkQhiNs">,
        Hle::Export::Func<&sceUserServiceGetGlsCameraDepthLevel, "jIe8ZED06XI">,
        Hle::Export::Func<&sceUserServiceGetGlsCameraEdgeLevel, "0H51EFxR3mc">,
        Hle::Export::Func<&sceUserServiceGetGlsCameraEffect, "rLEw4n5yI40">,
        Hle::Export::Func<&sceUserServiceGetGlsCameraEliminationLevel, "+Prbx5iagl0">,
        Hle::Export::Func<&sceUserServiceGetGlsCameraPosition, "F0wuEvioQd4">,
        Hle::Export::Func<&sceUserServiceGetGlsCameraReflection, "GkcHilidQHk">,
        Hle::Export::Func<&sceUserServiceGetGlsCameraSize, "zBLxX8JRMoo">,
        Hle::Export::Func<&sceUserServiceGetGlsCameraTransparency, "O1nURsxyYmk">,
        Hle::Export::Func<&sceUserServiceGetGlsCommunityId, "4TOEFdmFVcI">,
        Hle::Export::Func<&sceUserServiceGetGlsFloatingMessage, "+29DSndZ9Oc">,
        Hle::Export::Func<&sceUserServiceGetGlsHintFlag, "ki81gh1yZDM">,
        Hle::Export::Func<&sceUserServiceGetGlsInitSpectating, "zR+J2PPJgSU">,
        Hle::Export::Func<&sceUserServiceGetGlsIsCameraHidden, "8IqdtMmc5Uc">);

    module.AddExports(
        "libSceUserService", 1, "libSceUserService",
        Hle::Export::Func<&sceUserServiceGetGlsIsFacebookEnabled, "f5lAVp0sFNo">,
        Hle::Export::Func<&sceUserServiceGetGlsIsMuteEnabled, "W3neFYAvZss">,
        Hle::Export::Func<&sceUserServiceGetGlsIsRecDisabled, "4IXuUaBxzEg">,
        Hle::Export::Func<&sceUserServiceGetGlsIsRecievedMessageHidden, "hyW5w855fk4">,
        Hle::Export::Func<&sceUserServiceGetGlsIsTwitterEnabled, "Xp9Px0V0tas">,
        Hle::Export::Func<&sceUserServiceGetGlsLanguageFilter, "uMkqgm70thg">,
        Hle::Export::Func<&sceUserServiceGetGlsLfpsSortOrder, "LyXzCtzleAQ">,
        Hle::Export::Func<&sceUserServiceGetGlsLiveQuality, "CvwCMJtzp1I">,
        Hle::Export::Func<&sceUserServiceGetGlsLiveQuality2, "Z+dzNaClq7w">,
        Hle::Export::Func<&sceUserServiceGetGlsLiveQuality3, "X5On-7hVCs0">,
        Hle::Export::Func<&sceUserServiceGetGlsLiveQuality4, "+qAE4tRMrXk">,
        Hle::Export::Func<&sceUserServiceGetGlsLiveQuality5, "4ys00CRU6V8">,
        Hle::Export::Func<&sceUserServiceGetGlsMessageFilterLevel, "75cwn1y2ffk">,
        Hle::Export::Func<&sceUserServiceGetGlsTtsFlags, "+NVJMeISrM4">,
        Hle::Export::Func<&sceUserServiceGetGlsTtsPitch, "eQrBbMmZ1Ss">,
        Hle::Export::Func<&sceUserServiceGetGlsTtsSpeed, "BCDA6jn4HVY">,
        Hle::Export::Func<&sceUserServiceGetGlsTtsVolume, "SBurFYk7M74">,
        Hle::Export::Func<&sceUserServiceGetHmuBrightness, "YVzw4T1fnS4">,
        Hle::Export::Func<&sceUserServiceGetHmuZoom, "O8ONJV3b8jg">,
        Hle::Export::Func<&sceUserServiceGetHoldAudioOutDevice, "VjLkKY0CQew">,
        Hle::Export::Func<&sceUserServiceGetHomeDirectory, "J-KEr4gUEvQ">,
        Hle::Export::Func<&sceUserServiceGetImeAutoCapitalEnabled, "yLNm3n7fgpw">,
        Hle::Export::Func<&sceUserServiceGetImeInitFlag, "gnViUj0ab8U">,
        Hle::Export::Func<&sceUserServiceGetImeInputType, "zru8Zhuy1UY">,
        Hle::Export::Func<&sceUserServiceGetImeLastUnit, "2-b8QbU+HNc">,
        Hle::Export::Func<&sceUserServiceGetImePointerMode, "NNblpSGxrY8">,
        Hle::Export::Func<&sceUserServiceGetImePredictiveTextEnabled, "YUhBM-ASEcA">,
        Hle::Export::Func<&sceUserServiceGetImeRunCount, "IWEla-izyTs">,
        Hle::Export::Func<&sceUserServiceGetInitialUser, "CdWp0oHWGr0">,
        Hle::Export::Func<&sceUserServiceGetIPDLeft, "PQlF4cjUz9U">,
        Hle::Export::Func<&sceUserServiceGetIPDRight, "UDx67PTzB20">,
        Hle::Export::Func<&sceUserServiceGetIsFakePlus, "IKk3EGj+xRI">,
        Hle::Export::Func<&sceUserServiceGetIsQuickSignup, "MzVmbq2IVCo">,
        Hle::Export::Func<&sceUserServiceGetIsRemotePlayAllowed, "Lgi5A4fQwHc">,
        Hle::Export::Func<&sceUserServiceGetJapaneseInputType, "u-dCVE6fQAU">,
        Hle::Export::Func<&sceUserServiceGetKeyboardType, "Ta52bXx5Tek">,
        Hle::Export::Func<&sceUserServiceGetKeyRepeatSpeed, "XUT7ad-BUMc">,
        Hle::Export::Func<&sceUserServiceGetKeyRepeatStartingTime, "iWpzXixD0UE">,
        Hle::Export::Func<&sceUserServiceGetKratosPrimaryUser, "uAPBw-7641s">,
        Hle::Export::Func<&sceUserServiceGetLastLoginOrder, "4nUbGGBcGco">,
        Hle::Export::Func<&sceUserServiceGetLightBarBaseBrightness, "q+7UTGELzj4">,
        Hle::Export::Func<&sceUserServiceGetLoginFlag, "QNk7qD4dlD4">,
        Hle::Export::Func<&sceUserServiceGetLoginUserIdList, "fPhymKNvK-A">,
        Hle::Export::Func<&sceUserServiceGetMicLevel, "YfDgKz5SolU">,
        Hle::Export::Func<&sceUserServiceGetMouseHandType, "sukPd-xBDjM">,
        Hle::Export::Func<&sceUserServiceGetMousePointerSpeed, "Y5zgw69ndoE">,
        Hle::Export::Func<&sceUserServiceGetNotificationBehavior, "3oqgIFPVkV8">,
        Hle::Export::Func<&sceUserServiceGetNotificationSettings, "5iqtUryI-hI">,
        Hle::Export::Func<&sceUserServiceGetNpAccountId, "6dfDreosXGY">,
        Hle::Export::Func<&sceUserServiceGetNpAccountUpgradeFlag, "Veo1PbQZzG4">,
        Hle::Export::Func<&sceUserServiceGetNpAge, "OySMIASmH0Y">,
        Hle::Export::Func<&sceUserServiceGetNpAuthErrorFlag, "nlOWAiRyxkA">,
        Hle::Export::Func<&sceUserServiceGetNpCountryCode, "8vhI2SwEfes">,
        Hle::Export::Func<&sceUserServiceGetNpDateOfBirth, "YyC7QCLoSxY">,
        Hle::Export::Func<&sceUserServiceGetNpEnv, "-YcNkLzNGmY">,
        Hle::Export::Func<&sceUserServiceGetNpLanguageCode, "J4ten1IOe5w">,
        Hle::Export::Func<&sceUserServiceGetNpLanguageCode2, "ruF+U6DexT4">,
        Hle::Export::Func<&sceUserServiceGetNpLoginId, "W5RgPUuv35Y">,
        Hle::Export::Func<&sceUserServiceGetNpMAccountId, "j-CnRJn3K+Q">,
        Hle::Export::Func<&sceUserServiceGetNpNpId, "5Ds-y6A1nAI">,
        Hle::Export::Func<&sceUserServiceGetNpOfflineAccountAdult, "auc64RJAcus">,
        Hle::Export::Func<&sceUserServiceGetNpOfflineAccountId, "fEy0EW0AR18">,
        Hle::Export::Func<&sceUserServiceGetNpOnlineId, "if-BeWwY0aU">,
        Hle::Export::Func<&sceUserServiceGetNpSubAccount, "wCGnkXhpRL4">);

    module.AddExports(
        "libSceUserService", 1, "libSceUserService",
        Hle::Export::Func<&sceUserServiceGetPadSpeakerVolume, "zNvCnHpkPmM">,
        Hle::Export::Func<&sceUserServiceGetParentalBdAge, "lXKtAHMrwig">,
        Hle::Export::Func<&sceUserServiceGetParentalBrowser, "t04S4aC0LCM">,
        Hle::Export::Func<&sceUserServiceGetParentalDvd, "5vtFYXFJ7OU">,
        Hle::Export::Func<&sceUserServiceGetParentalDvdRegion, "d9DOmIk9-y4">,
        Hle::Export::Func<&sceUserServiceGetParentalGame, "OdiXSuoIK7c">,
        Hle::Export::Func<&sceUserServiceGetParentalGameAgeLevel, "oXARzvLAiyc">,
        Hle::Export::Func<&sceUserServiceGetParentalMorpheus, "yXvfR+AcgaY">,
        Hle::Export::Func<&sceUserServiceGetPartyMuteList, "UeIv6aNXlOw">,
        Hle::Export::Func<&sceUserServiceGetPartyMuteListA, "aq1jwlgyOV4">,
        Hle::Export::Func<&sceUserServiceGetPartySettingFlags, "yARnQeWzhdM">,
        Hle::Export::Func<&sceUserServiceGetPasscode, "X5rJZNDZ2Ss">,
        Hle::Export::Func<&sceUserServiceGetPbtcAdditionalTime, "m1h-E6BU6CA">,
        Hle::Export::Func<&sceUserServiceGetPbtcFlag, "HsOlaoGngDc">,
        Hle::Export::Func<&sceUserServiceGetPbtcFridayDuration, "3DuTkVXaj9Y">,
        Hle::Export::Func<&sceUserServiceGetPbtcFridayHoursEnd, "5dM-i0Ox2d8">,
        Hle::Export::Func<&sceUserServiceGetPbtcFridayHoursStart, "vcd5Kfs1QeA">,
        Hle::Export::Func<&sceUserServiceGetPbtcMode, "Q5Um9Yri-VA">,
        Hle::Export::Func<&sceUserServiceGetPbtcMondayDuration, "NnvYm9PFJiw">,
        Hle::Export::Func<&sceUserServiceGetPbtcMondayHoursEnd, "42K0F17ml9c">,
        Hle::Export::Func<&sceUserServiceGetPbtcMondayHoursStart, "WunW7G5bHYo">,
        Hle::Export::Func<&sceUserServiceGetPbtcPlayTime, "JrFGcFUL0lg">,
        Hle::Export::Func<&sceUserServiceGetPbtcPlayTimeLastUpdated, "R6ldE-2ON1w">,
        Hle::Export::Func<&sceUserServiceGetPbtcSaturdayDuration, "DembpCGx9DU">,
        Hle::Export::Func<&sceUserServiceGetPbtcSaturdayHoursEnd, "Cf8NftzheE4">,
        Hle::Export::Func<&sceUserServiceGetPbtcSaturdayHoursStart, "+1qj-S-k6m0">,
        Hle::Export::Func<&sceUserServiceGetPbtcSundayDuration, "JVMIyR8vDec">,
        Hle::Export::Func<&sceUserServiceGetPbtcSundayHoursEnd, "J+bKHRzY4nw">,
        Hle::Export::Func<&sceUserServiceGetPbtcSundayHoursStart, "J+cECJ7CBFM">,
        Hle::Export::Func<&sceUserServiceGetPbtcThursdayDuration, "z-hJNdfLRN0">,
        Hle::Export::Func<&sceUserServiceGetPbtcThursdayHoursEnd, "BkOBCo0sdLM">,
        Hle::Export::Func<&sceUserServiceGetPbtcThursdayHoursStart, "T70Qyzo51uw">,
        Hle::Export::Func<&sceUserServiceGetPbtcTuesdayDuration, "UPDgXiV1Zp0">,
        Hle::Export::Func<&sceUserServiceGetPbtcTuesdayHoursEnd, "Kpds+6CpTus">,
        Hle::Export::Func<&sceUserServiceGetPbtcTuesdayHoursStart, "azCh0Ibz8ls">,
        Hle::Export::Func<&sceUserServiceGetPbtcTzOffset, "NjEMsEjXlTY">,
        Hle::Export::Func<&sceUserServiceGetPbtcWednesdayDuration, "VwF4r--aouQ">,
        Hle::Export::Func<&sceUserServiceGetPbtcWednesdayHoursEnd, "nxGZSi5FEwc">,
        Hle::Export::Func<&sceUserServiceGetPbtcWednesdayHoursStart, "7Wes8MVwuoM">,
        Hle::Export::Func<&sceUserServiceGetPlayTogetherFlags, "yAWUqugjPvE">,
        Hle::Export::Func<&sceUserServiceGetPsnPasswordForDebug, "VSQR9qYpaCM">,
        Hle::Export::Func<&sceUserServiceGetRegisteredHomeUserIdList, "OVdVBcejvmQ">,
        Hle::Export::Func<&sceUserServiceGetRegisteredUserIdList, "5EiQCnL2G1Y">,
        Hle::Export::Func<&sceUserServiceGetSaveDataAutoUpload, "UxrSdH6jA3E">,
        Hle::Export::Func<&sceUserServiceGetSaveDataSort, "pVsEKLk5bIA">,
        Hle::Export::Func<&sceUserServiceGetSaveDataTutorialFlag, "88+nqBN-SQM">,
        Hle::Export::Func<&sceUserServiceGetSecureHomeDirectory, "xzQVBcKYoI8">,
        Hle::Export::Func<&sceUserServiceGetShareButtonAssign, "zsJcWtE81Rk">,
        Hle::Export::Func<&sceUserServiceGetShareDailymotionAccessToken, "NjhK36GfEGQ">,
        Hle::Export::Func<&sceUserServiceGetShareDailymotionRefreshToken, "t-I2Lbj8a+0">,
        Hle::Export::Func<&sceUserServiceGetSharePlayFlags, "lrPF-kNBPro">,
        Hle::Export::Func<&sceUserServiceGetSharePlayFramerateHost, "eC88db1i-f8">,
        Hle::Export::Func<&sceUserServiceGetSharePlayResolutionHost, "ttiSviAPLXI">,
        Hle::Export::Func<&sceUserServiceGetShareStatus, "YnXM2saZkl4">,
        Hle::Export::Func<&sceUserServiceGetShareStatus2, "wMtSHLNAVj0">,
        Hle::Export::Func<&sceUserServiceGetSystemLoggerHashedAccountId, "8no2rlDjl7o">,
        Hle::Export::Func<&sceUserServiceGetSystemLoggerHashedAccountIdClockType, "vW2qWKYmlvw">,
        Hle::Export::Func<&sceUserServiceGetSystemLoggerHashedAccountIdParam, "Zr4h+Bbx0do">,
        Hle::Export::Func<&sceUserServiceGetSystemLoggerHashedAccountIdTtl, "cf9BIMy4muY">,
        Hle::Export::Func<&sceUserServiceGetTeamShowAboutTeam, "AGDKupLjTZM">,
        Hle::Export::Func<&sceUserServiceGetThemeBgImageDimmer, "EZJecX+WvJc">,
        Hle::Export::Func<&sceUserServiceGetThemeBgImageWaveColor, "POVfvCDcVUw">,
        Hle::Export::Func<&sceUserServiceGetThemeBgImageZoom, "qI2HG1pV+OA">,
        Hle::Export::Func<&sceUserServiceGetThemeEntitlementId, "x6m8P9DBPSc">);

    module.AddExports(
        "libSceUserService", 1, "libSceUserService",
        Hle::Export::Func<&sceUserServiceGetThemeHomeShareOwner, "K8Nh6fhmYkc">,
        Hle::Export::Func<&sceUserServiceGetThemeTextShadow, "EgEPXDie5XQ">,
        Hle::Export::Func<&sceUserServiceGetThemeWaveColor, "WaHZGp0Vn2k">,
        Hle::Export::Func<&sceUserServiceGetTopMenuLimitItem, "IxCpDYsiTX0">,
        Hle::Export::Func<&sceUserServiceGetTopMenuNotificationFlag, "SykFcJEGvz4">,
        Hle::Export::Func<&sceUserServiceGetTopMenuTutorialFlag, "MG+ObGDYePw">,
        Hle::Export::Func<&sceUserServiceGetTraditionalChineseInputType, "oXVAQutr3Ns">,
        Hle::Export::Func<&sceUserServiceGetUserColor, "lUoqwTQu4Go">,
        Hle::Export::Func<&sceUserServiceGetUserGroupName, "1+nxJ4awLH8">,
        Hle::Export::Func<&sceUserServiceGetUserGroupNameList, "ga2z3AAn8XI">,
        Hle::Export::Func<&sceUserServiceGetUserGroupNum, "xzdhJrL3Hns">,
        Hle::Export::Func<&sceUserServiceGetUserName, "1xxcMiGu2fo">,
        Hle::Export::Func<&sceUserServiceGetUserStatus, "RJX7T4sjNgI">,
        Hle::Export::Func<&sceUserServiceGetVibrationEnabled, "O0mtfoE5Cek">,
        Hle::Export::Func<&sceUserServiceGetVoiceRecognitionLastUsedOsk, "T4L2vVa0zuA">,
        Hle::Export::Func<&sceUserServiceGetVoiceRecognitionTutorialState, "-jRGLt2Dbe4">,
        Hle::Export::Func<&sceUserServiceGetVolumeForController, "ld396XJQPgM">,
        Hle::Export::Func<&sceUserServiceGetVolumeForGenericUSB, "TEsQ0HWJ8R4">,
        Hle::Export::Func<&sceUserServiceGetVolumeForMorpheusSidetone, "r2QuHIT8u9I">,
        Hle::Export::Func<&sceUserServiceGetVolumeForSidetone, "3UZADLBXpiA">,
        Hle::Export::Func<&sceUserServiceInitialize, "j3YMu1MVNNo">,
        Hle::Export::Func<&sceUserServiceInitialize2, "az-0R6eviZ0">,
        Hle::Export::Func<&sceUserServiceIsGuestUser, "FnWkLNOmJXw">,
        Hle::Export::Func<&sceUserServiceIsKratosPrimaryUser, "mNnB2PWMSgw">,
        Hle::Export::Func<&sceUserServiceIsKratosUser, "pZL154KvMjU">,
        Hle::Export::Func<&sceUserServiceIsLoggedIn, "MZxH8029+Wg">,
        Hle::Export::Func<&sceUserServiceIsLoggedInWithoutLock, "hTdcWcUUcrk">,
        Hle::Export::Func<&sceUserServiceIsSharePlayClientUser, "-7XgCmEwKrs">,
        Hle::Export::Func<&sceUserServiceIsUserStorageAccountBound, "TLrDgrPYTDo">,
        Hle::Export::Func<&sceUserServiceLogin, "uvVR70ZxFrQ">,
        Hle::Export::Func<&sceUserServiceLogout, "3T9y5xDcfOk">,
        Hle::Export::Func<&sceUserServiceRegisterEventCallback, "wuI7c7UNk0A">,
        Hle::Export::Func<&sceUserServiceSetAccessibilityKeyremapData, "SfGVfyEN8iw">,
        Hle::Export::Func<&sceUserServiceSetAccessibilityKeyremapEnable, "ZP0ti1CRxNA">,
        Hle::Export::Func<&sceUserServiceSetAccessibilityZoom, "HKu68cVzctg">,
        Hle::Export::Func<&sceUserServiceSetAccountRemarks, "vC-uSETCFUY">,
        Hle::Export::Func<&sceUserServiceSetAgeVerified, "gBLMGhB6B9E">,
        Hle::Export::Func<&sceUserServiceSetAppearOfflineSetting, "7IiUdURpH0k">,
        Hle::Export::Func<&sceUserServiceSetAppSortOrder, "b5-tnLcyUQE">,
        Hle::Export::Func<&sceUserServiceSetAutoLoginEnabled, "u-E+6d9PiP8">,
        Hle::Export::Func<&sceUserServiceSetCreatedVersion, "feqktbQD1eo">,
        Hle::Export::Func<&sceUserServiceSetDiscPlayerFlag, "m8VtSd5I5og">,
        Hle::Export::Func<&sceUserServiceSetEventCalendarType, "wV3jlvsT5jA">,
        Hle::Export::Func<&sceUserServiceSetEventFilterTeamEvent, "rez819wV7AU">,
        Hle::Export::Func<&sceUserServiceSetEventSortEvent, "uhwssTtt3yo">,
        Hle::Export::Func<&sceUserServiceSetEventSortTitle, "XEgdhGfqRpI">,
        Hle::Export::Func<&sceUserServiceSetEventUiFlag, "Ty9wanVDC9k">,
        Hle::Export::Func<&sceUserServiceSetFaceRecognitionDeleteCount, "snOzH0NQyO0">,
        Hle::Export::Func<&sceUserServiceSetFaceRecognitionRegisterCount, "jiMNYgxzT-4">,
        Hle::Export::Func<&sceUserServiceSetFileBrowserFilter, "M9noOXMhlGo">,
        Hle::Export::Func<&sceUserServiceSetFileBrowserSortContent, "Xy4rq8gpYHU">,
        Hle::Export::Func<&sceUserServiceSetFileBrowserSortTitle, "wN5zRLw4J6A">,
        Hle::Export::Func<&sceUserServiceSetFileSelectorFilter, "hP2q9Eb5hf0">,
        Hle::Export::Func<&sceUserServiceSetFileSelectorSortContent, "Fl52JeSLPyw">,
        Hle::Export::Func<&sceUserServiceSetFileSelectorSortTitle, "Llv693Nx+nU">,
        Hle::Export::Func<&sceUserServiceSetForegroundUser, "MgBIXUkGtpE">,
        Hle::Export::Func<&sceUserServiceSetFriendCustomListLastFocus, "fK4AIM0knFQ">,
        Hle::Export::Func<&sceUserServiceSetFriendFlag, "5cK+UC54Oz4">,
        Hle::Export::Func<&sceUserServiceSetGlsAccessTokenNiconicoLive, "VEUKQumI5B8">,
        Hle::Export::Func<&sceUserServiceSetGlsAccessTokenTwitch, "0D2xtHQYxII">,
        Hle::Export::Func<&sceUserServiceSetGlsAccessTokenUstream, "vdBd3PMBFp4">,
        Hle::Export::Func<&sceUserServiceSetGlsAnonymousUserId, "TerdSx+FXrc">,
        Hle::Export::Func<&sceUserServiceSetGlsBcTags, "UdZhN1nVYfw">,
        Hle::Export::Func<&sceUserServiceSetGlsBcTitle, "hJ5gj+Pv3-M">);

    module.AddExports(
        "libSceUserService", 1, "libSceUserService",
        Hle::Export::Func<&sceUserServiceSetGlsBroadcastChannel, "OALd6SmF220">,
        Hle::Export::Func<&sceUserServiceSetGlsBroadcastersComment, "ZopdvNlYFHc">,
        Hle::Export::Func<&sceUserServiceSetGlsBroadcastersCommentColor, "f5DDIXCTxww">,
        Hle::Export::Func<&sceUserServiceSetGlsBroadcastService, "LIBEeNNfeQo">,
        Hle::Export::Func<&sceUserServiceSetGlsBroadcastUiLayout, "RdAvEmks-ZE">,
        Hle::Export::Func<&sceUserServiceSetGlsCamCrop, "HYMgE5B62QY">,
        Hle::Export::Func<&sceUserServiceSetGlsCameraBgFilter, "N-xzO5-livc">,
        Hle::Export::Func<&sceUserServiceSetGlsCameraBrightness, "GxqMYA60BII">,
        Hle::Export::Func<&sceUserServiceSetGlsCameraChromaKeyLevel, "Di05lHWmCLU">,
        Hle::Export::Func<&sceUserServiceSetGlsCameraContrast, "gGbu3TZiXeU">,
        Hle::Export::Func<&sceUserServiceSetGlsCameraDepthLevel, "8PXQIdRsZIE">,
        Hle::Export::Func<&sceUserServiceSetGlsCameraEdgeLevel, "56bliV+tc0Y">,
        Hle::Export::Func<&sceUserServiceSetGlsCameraEffect, "ghjrbwjC0VE">,
        Hle::Export::Func<&sceUserServiceSetGlsCameraEliminationLevel, "YnBnZpr3UJg">,
        Hle::Export::Func<&sceUserServiceSetGlsCameraPosition, "wWZzH-BwWuA">,
        Hle::Export::Func<&sceUserServiceSetGlsCameraReflection, "pnHR-aj9edo">,
        Hle::Export::Func<&sceUserServiceSetGlsCameraSize, "rriXMS0a7BM">,
        Hle::Export::Func<&sceUserServiceSetGlsCameraTransparency, "0e0wzFADy0I">,
        Hle::Export::Func<&sceUserServiceSetGlsCommunityId, "wQDizdO49CA">,
        Hle::Export::Func<&sceUserServiceSetGlsFloatingMessage, "t1oU0+93b+s">,
        Hle::Export::Func<&sceUserServiceSetGlsHintFlag, "bdJdX2bKo2E">,
        Hle::Export::Func<&sceUserServiceSetGlsInitSpectating, "vRgpAhKJJ+M">,
        Hle::Export::Func<&sceUserServiceSetGlsIsCameraHidden, "EjxE+-VvuJ4">,
        Hle::Export::Func<&sceUserServiceSetGlsIsFacebookEnabled, "HfQTiMSCHJk">,
        Hle::Export::Func<&sceUserServiceSetGlsIsMuteEnabled, "63t6w0MgG8I">,
        Hle::Export::Func<&sceUserServiceSetGlsIsRecDisabled, "6oZ3DZGzjIE">,
        Hle::Export::Func<&sceUserServiceSetGlsIsRecievedMessageHidden, "AmJ3FJxT7r8">,
        Hle::Export::Func<&sceUserServiceSetGlsIsTwitterEnabled, "lsdxBeRnEes">,
        Hle::Export::Func<&sceUserServiceSetGlsLanguageFilter, "wgVAwa31l0E">,
        Hle::Export::Func<&sceUserServiceSetGlsLfpsSortOrder, "rDkflpHzrRE">,
        Hle::Export::Func<&sceUserServiceSetGlsLiveQuality, "qT8-eJKe+rI">,
        Hle::Export::Func<&sceUserServiceSetGlsLiveQuality2, "hQ72M-YRb8g">,
        Hle::Export::Func<&sceUserServiceSetGlsLiveQuality3, "ZWAUCzgSQ2Q">,
        Hle::Export::Func<&sceUserServiceSetGlsLiveQuality4, "HwFpasG4+kM">,
        Hle::Export::Func<&sceUserServiceSetGlsLiveQuality5, "Ov8hs+c1GNY">,
        Hle::Export::Func<&sceUserServiceSetGlsMessageFilterLevel, "fm7XpsO++lk">,
        Hle::Export::Func<&sceUserServiceSetGlsTtsFlags, "Lge4s3h8BFA">,
        Hle::Export::Func<&sceUserServiceSetGlsTtsPitch, "NB9-D-o3hN0">,
        Hle::Export::Func<&sceUserServiceSetGlsTtsSpeed, "2EWfAroUQE4">,
        Hle::Export::Func<&sceUserServiceSetGlsTtsVolume, "QzeIQXyavtU">,
        Hle::Export::Func<&sceUserServiceSetHmuBrightness, "WU5s+cPzO8Y">,
        Hle::Export::Func<&sceUserServiceSetHmuZoom, "gQh8NaCbRqo">,
        Hle::Export::Func<&sceUserServiceSetHoldAudioOutDevice, "7pif5RySi+s">,
        Hle::Export::Func<&sceUserServiceSetImeAutoCapitalEnabled, "8TGeI5PAabg">,
        Hle::Export::Func<&sceUserServiceSetImeInitFlag, "3fcBoTACkWY">,
        Hle::Export::Func<&sceUserServiceSetImeInputType, "Ghu0khDguq8">,
        Hle::Export::Func<&sceUserServiceSetImeLastUnit, "hjlUn9UCgXg">,
        Hle::Export::Func<&sceUserServiceSetImePointerMode, "19uCF96mfos">,
        Hle::Export::Func<&sceUserServiceSetImePredictiveTextEnabled, "NiwMhCbg764">,
        Hle::Export::Func<&sceUserServiceSetImeRunCount, "AZFXXpZJEPI">,
        Hle::Export::Func<&sceUserServiceSetIPDLeft, "Izy+4XmTBB8">,
        Hle::Export::Func<&sceUserServiceSetIPDRight, "z-lbCrpteB4">,
        Hle::Export::Func<&sceUserServiceSetIsFakePlus, "7SE4sjhlOCI">,
        Hle::Export::Func<&sceUserServiceSetIsQuickSignup, "nNn8Gnn+E6Y">,
        Hle::Export::Func<&sceUserServiceSetIsRemotePlayAllowed, "AQ680L4Sr74">,
        Hle::Export::Func<&sceUserServiceSetJapaneseInputType, "lAR1nkEoMBo">,
        Hle::Export::Func<&sceUserServiceSetKeyboardType, "dCdhOJIOtR4">,
        Hle::Export::Func<&sceUserServiceSetKeyRepeatSpeed, "zs4i9SEHy0g">,
        Hle::Export::Func<&sceUserServiceSetKeyRepeatStartingTime, "FfXgMSmZLfk">,
        Hle::Export::Func<&sceUserServiceSetLightBarBaseBrightness, "dlBQfiDOklQ">,
        Hle::Export::Func<&sceUserServiceSetLoginFlag, "Zdd5gybtsi0">,
        Hle::Export::Func<&sceUserServiceSetMicLevel, "c9U2pk4Ao9w">,
        Hle::Export::Func<&sceUserServiceSetMouseHandType, "lg2I8bETiZo">,
        Hle::Export::Func<&sceUserServiceSetMousePointerSpeed, "omf6BE2-FPo">);

    module.AddExports(
        "libSceUserService", 1, "libSceUserService",
        Hle::Export::Func<&sceUserServiceSetNotificationBehavior, "uisYUWMn-+U">,
        Hle::Export::Func<&sceUserServiceSetNotificationSettings, "X9Jgur0QtLE">,
        Hle::Export::Func<&sceUserServiceSetNpAccountUpgradeFlag, "SkE5SnCFjQk">,
        Hle::Export::Func<&sceUserServiceSetNpAge, "nGacpiUONQ0">,
        Hle::Export::Func<&sceUserServiceSetNpAuthErrorFlag, "om4jx+pJlQo">,
        Hle::Export::Func<&sceUserServiceSetNpCountryCode, "Z5t2LiajkAQ">,
        Hle::Export::Func<&sceUserServiceSetNpDateOfBirth, "cGvpAO63abg">,
        Hle::Export::Func<&sceUserServiceSetNpEnv, "JifncjTlXV8">,
        Hle::Export::Func<&sceUserServiceSetNpLanguageCode, "D7lbcn6Uxho">,
        Hle::Export::Func<&sceUserServiceSetNpLanguageCode2, "oHRrt1cfbBI">,
        Hle::Export::Func<&sceUserServiceSetNpLoginId, "Zgq19lM+u2U">,
        Hle::Export::Func<&sceUserServiceSetNpMAccountId, "8W+8vFlIPuA">,
        Hle::Export::Func<&sceUserServiceSetNpNpId, "0Xsfib8bq3M">,
        Hle::Export::Func<&sceUserServiceSetNpOfflineAccountAdult, "j6FgkXhxp1Y">,
        Hle::Export::Func<&sceUserServiceSetNpOnlineId, "pubVXAG+Juc">,
        Hle::Export::Func<&sceUserServiceSetNpSubAccount, "ng4XlNFMiCo">,
        Hle::Export::Func<&sceUserServiceSetPadSpeakerVolume, "41kc2YhzZoU">,
        Hle::Export::Func<&sceUserServiceSetParentalBdAge, "KJw6rahYNdQ">,
        Hle::Export::Func<&sceUserServiceSetParentalBrowser, "6jPYBCGQgiQ">,
        Hle::Export::Func<&sceUserServiceSetParentalDvd, "UT8+lb5fypc">,
        Hle::Export::Func<&sceUserServiceSetParentalDvdRegion, "NJpUvo+rezg">,
        Hle::Export::Func<&sceUserServiceSetParentalGame, "gRI+BnPA6UI">,
        Hle::Export::Func<&sceUserServiceSetParentalGameAgeLevel, "BPFs-TiU+8Q">,
        Hle::Export::Func<&sceUserServiceSetParentalMorpheus, "mmFgyjXMQBs">,
        Hle::Export::Func<&sceUserServiceSetPartyMuteList, "ZsyQjvVFHnk">,
        Hle::Export::Func<&sceUserServiceSetPartyMuteListA, "97ZkWubtMk0">,
        Hle::Export::Func<&sceUserServiceSetPartySettingFlags, "IiwhRynrDnQ">,
        Hle::Export::Func<&sceUserServiceSetPasscode, "7LCq4lSlmw4">,
        Hle::Export::Func<&sceUserServiceSetPbtcAdditionalTime, "dukLb11bY9c">,
        Hle::Export::Func<&sceUserServiceSetPbtcFlag, "JK0fCuBEWJM">,
        Hle::Export::Func<&sceUserServiceSetPbtcFridayDuration, "RUrfnne6Dds">,
        Hle::Export::Func<&sceUserServiceSetPbtcFridayHoursEnd, "YWmKJ8pWEkw">,
        Hle::Export::Func<&sceUserServiceSetPbtcFridayHoursStart, "GMLAWOO7I2Y">,
        Hle::Export::Func<&sceUserServiceSetPbtcMode, "94ZcZmcnXK4">,
        Hle::Export::Func<&sceUserServiceSetPbtcMondayDuration, "SoxZWGb3l0U">,
        Hle::Export::Func<&sceUserServiceSetPbtcMondayHoursEnd, "uBDKFasVr2c">,
        Hle::Export::Func<&sceUserServiceSetPbtcMondayHoursStart, "7XIlJQQZ2fg">,
        Hle::Export::Func<&sceUserServiceSetPbtcPlayTime, "ABoN0o46u8E">,
        Hle::Export::Func<&sceUserServiceSetPbtcPlayTimeLastUpdated, "VXdkxm-AaIg">,
        Hle::Export::Func<&sceUserServiceSetPbtcSaturdayDuration, "RTrsbjUnFNo">,
        Hle::Export::Func<&sceUserServiceSetPbtcSaturdayHoursEnd, "8wVUn7AO8mA">,
        Hle::Export::Func<&sceUserServiceSetPbtcSaturdayHoursStart, "p2NKAA3BS6k">,
        Hle::Export::Func<&sceUserServiceSetPbtcSundayDuration, "hGnwgvLREHM">,
        Hle::Export::Func<&sceUserServiceSetPbtcSundayHoursEnd, "rp4DB+ICfcg">,
        Hle::Export::Func<&sceUserServiceSetPbtcSundayHoursStart, "cTpHiHGMWpk">,
        Hle::Export::Func<&sceUserServiceSetPbtcThursdayDuration, "R9vnyf-B1pU">,
        Hle::Export::Func<&sceUserServiceSetPbtcThursdayHoursEnd, "W3oNrewI7bc">,
        Hle::Export::Func<&sceUserServiceSetPbtcThursdayHoursStart, "JO5QXiyBcjQ">,
        Hle::Export::Func<&sceUserServiceSetPbtcTuesdayDuration, "YX-64Vjk5oM">,
        Hle::Export::Func<&sceUserServiceSetPbtcTuesdayHoursEnd, "MtE3Me0UJKc">,
        Hle::Export::Func<&sceUserServiceSetPbtcTuesdayHoursStart, "bLfjqFmN4s4">,
        Hle::Export::Func<&sceUserServiceSetPbtcTzOffset, "HsjvaxD7veE">,
        Hle::Export::Func<&sceUserServiceSetPbtcWednesdayDuration, "EqfGtRCryNg">,
        Hle::Export::Func<&sceUserServiceSetPbtcWednesdayHoursEnd, "uZG5rmROeg4">,
        Hle::Export::Func<&sceUserServiceSetPbtcWednesdayHoursStart, "dDaO7svUM8w">,
        Hle::Export::Func<&sceUserServiceSetPlayTogetherFlags, "pmW5v9hORos">,
        Hle::Export::Func<&sceUserServiceSetPsnPasswordForDebug, "nCfhbtuZbk8">,
        Hle::Export::Func<&sceUserServiceSetSaveDataAutoUpload, "ksUJCL0Hq20">,
        Hle::Export::Func<&sceUserServiceSetSaveDataSort, "pfz4rzKJc6g">,
        Hle::Export::Func<&sceUserServiceSetSaveDataTutorialFlag, "zq45SROKj9Q">,
        Hle::Export::Func<&sceUserServiceSetShareButtonAssign, "bFzA3t6muvU">,
        Hle::Export::Func<&sceUserServiceSetShareDailymotionAccessToken, "B-WW6mNtp2s">,
        Hle::Export::Func<&sceUserServiceSetShareDailymotionRefreshToken, "OANH5P9lV4I">,
        Hle::Export::Func<&sceUserServiceSetSharePlayFlags, "CMl8mUJvSf8">);

    module.AddExports(
        "libSceUserService", 1, "libSceUserService",
        Hle::Export::Func<&sceUserServiceSetSharePlayFramerateHost, "rB70KuquYxs">,
        Hle::Export::Func<&sceUserServiceSetSharePlayResolutionHost, "BhRxR+R0NFA">,
        Hle::Export::Func<&sceUserServiceSetShareStatus, "EYvRF1VUpUU">,
        Hle::Export::Func<&sceUserServiceSetShareStatus2, "II+V6wXKS-E">,
        Hle::Export::Func<&sceUserServiceSetSystemLoggerHashedAccountId, "5jL7UM+AdbQ">,
        Hle::Export::Func<&sceUserServiceSetSystemLoggerHashedAccountIdClockType, "tNZY3tIIo0M">,
        Hle::Export::Func<&sceUserServiceSetSystemLoggerHashedAccountIdParam, "U07X36vgbA0">,
        Hle::Export::Func<&sceUserServiceSetSystemLoggerHashedAccountIdTtl, "qSgs-wwrlLU">,
        Hle::Export::Func<&sceUserServiceSetTeamShowAboutTeam, "b6+TytWccPE">,
        Hle::Export::Func<&sceUserServiceSetThemeBgImageDimmer, "JZ5NzN-TGIQ">,
        Hle::Export::Func<&sceUserServiceSetThemeBgImageWaveColor, "N4qrFLcXLpY">,
        Hle::Export::Func<&sceUserServiceSetThemeBgImageZoom, "a41mGTpWvY4">,
        Hle::Export::Func<&sceUserServiceSetThemeEntitlementId, "ALyjUuyowuI">,
        Hle::Export::Func<&sceUserServiceSetThemeHomeShareOwner, "jhy6fa5a4k4">,
        Hle::Export::Func<&sceUserServiceSetThemeTextShadow, "HkuBuYhYaPg">,
        Hle::Export::Func<&sceUserServiceSetThemeWaveColor, "PKHZK960qZE">,
        Hle::Export::Func<&sceUserServiceSetTopMenuLimitItem, "f7VSHQHB6Ys">,
        Hle::Export::Func<&sceUserServiceSetTopMenuNotificationFlag, "Tib8zgDd+V0">,
        Hle::Export::Func<&sceUserServiceSetTopMenuTutorialFlag, "8Q71i3u9lN0">,
        Hle::Export::Func<&sceUserServiceSetTraditionalChineseInputType, "ZfUouUx2h8w">,
        Hle::Export::Func<&sceUserServiceSetUserGroupIndex, "IcM2f5EoRRA">,
        Hle::Export::Func<&sceUserServiceSetUserGroupName, "QfYasZZPvoQ">,
        Hle::Export::Func<&sceUserServiceSetUserName, "Jqu2XFr5UvA">,
        Hle::Export::Func<&sceUserServiceSetUserStatus, "cBgv9pnmunI">,
        Hle::Export::Func<&sceUserServiceSetVibrationEnabled, "CokWh8qGANk">,
        Hle::Export::Func<&sceUserServiceSetVoiceRecognitionLastUsedOsk, "z1Uh28yzDzI">,
        Hle::Export::Func<&sceUserServiceSetVoiceRecognitionTutorialState, "1JNYgwRcANI">,
        Hle::Export::Func<&sceUserServiceSetVolumeForController, "4nEjiZH1LKM">,
        Hle::Export::Func<&sceUserServiceSetVolumeForGenericUSB, "bkQ7aNx62Qg">,
        Hle::Export::Func<&sceUserServiceSetVolumeForMorpheusSidetone, "7EnjUtnAN+o">,
        Hle::Export::Func<&sceUserServiceSetVolumeForSidetone, "WQ-l-i2gJko">,
        Hle::Export::Func<&sceUserServiceTerminate, "bwFjS+bX9mA">,
        Hle::Export::Func<&sceUserServiceUnregisterEventCallback, "spW--yoLQ9o">,
        Hle::Export::Func<&Func_8AC6DC4168D5FEA5, "isbcQWjV-qU">,
        Hle::Export::Func<&Func_A6BDC9DFDAFD02B4, "pr3J39r9ArQ">,
        Hle::Export::Func<&Func_BB9491DFE6B4953C, "u5SR3+a0lTw">,
        Hle::Export::Func<&Func_D2B814603E7B4477, "0rgUYD57RHc">);

    module.AddExports("libSceUserServiceForNpToolkit", 1, "libSceUserService",
                      Hle::Export::Func<&sceUserServiceRegisterEventCallback, "wuI7c7UNk0A">,
                      Hle::Export::Func<&sceUserServiceUnregisterEventCallback, "spW--yoLQ9o">);

    module.AddExports("libSceUserServiceRegisteredUserIdList", 1, "libSceUserService",
                      Hle::Export::Func<&sceUserServiceGetRegisteredUserIdList, "5EiQCnL2G1Y">);
};

} // namespace Libraries::UserService
