// SPDX-FileCopyrightText: Copyright 2024-2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include "common/elf_info.h"
#include "common/logging/log.h"
#include "common/singleton.h"
#include "core/emulator_settings.h"
#include "core/libraries/libs.h"
#include "core/libraries/pad/pad_errors.h"
#include "core/user_settings.h"
#include "imgui/renderer/imgui_core.h"
#include "input/controller.h"
#include "pad.h"

#include <algorithm>
#include <array>
#include <optional>

namespace Libraries::Pad {

using Input::GameController;
using Input::GameControllers;
using namespace Libraries::UserService;

struct HandleKey {
    OrbisUserServiceUserId id;
    s32 device_class;
    s32 index;

    bool operator==(const HandleKey&) const = default;
};
struct HandleKeyHash {
    std::size_t operator()(const HandleKey& k) const {
        std::size_t h1 = std::hash<OrbisUserServiceUserId>{}(k.id);
        std::size_t h2 = std::hash<s32>{}(k.device_class);
        std::size_t h3 = std::hash<s32>{}(k.index);
        return h1 ^ (h2 << 1) ^ (h3 << 2);
    }
};

static bool g_initialized = false;
static u64 pad_handle_counter = 1;
static std::unordered_map<HandleKey, s32, HandleKeyHash> pad_handle_map{};
static std::unordered_map<s32, GameController*> handle_to_controller_map{};

int PS4_SYSV_ABI scePadClose(s32 handle) {
    LOG_WARNING(Lib_Pad, "called, handle: {}", handle);
    if (handle_to_controller_map.erase(handle) == 0) {
        return ORBIS_PAD_ERROR_INVALID_HANDLE;
    }
    for (auto& it : pad_handle_map) {
        if (it.second == handle) {
            pad_handle_map.erase(it.first);
            break;
        }
    }
    return ORBIS_OK;
}

int PS4_SYSV_ABI scePadConnectPort() {
    LOG_ERROR(Lib_Pad, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI scePadDeviceClassGetExtendedInformation(
    s32 handle, OrbisPadDeviceClassExtendedInformation* pExtInfo) {
    auto it = handle_to_controller_map.find(handle);
    if (it == handle_to_controller_map.end()) {
        return ORBIS_PAD_ERROR_INVALID_HANDLE;
    }
    LOG_ERROR(Lib_Pad, "(STUBBED) called");
    std::memset(pExtInfo, 0, sizeof(OrbisPadDeviceClassExtendedInformation));
    if (EmulatorSettings.IsUsingSpecialPad()) {
        pExtInfo->deviceClass = (OrbisPadDeviceClass)EmulatorSettings.GetSpecialPadClass();
    }
    return ORBIS_OK;
}

int PS4_SYSV_ABI scePadDeviceClassParseData(s32 handle, const OrbisPadData* pData,
                                            OrbisPadDeviceClassData* pDeviceClassData) {
    LOG_ERROR(Lib_Pad, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI scePadDeviceOpen() {
    LOG_ERROR(Lib_Pad, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI scePadDisableVibration() {
    LOG_ERROR(Lib_Pad, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI scePadDisconnectDevice() {
    LOG_ERROR(Lib_Pad, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI scePadDisconnectPort() {
    LOG_ERROR(Lib_Pad, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI scePadEnableAutoDetect() {
    LOG_ERROR(Lib_Pad, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI scePadEnableExtensionPort() {
    LOG_ERROR(Lib_Pad, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI scePadEnableSpecificDeviceClass() {
    LOG_ERROR(Lib_Pad, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI scePadEnableUsbConnection() {
    LOG_ERROR(Lib_Pad, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI scePadGetBluetoothAddress() {
    LOG_ERROR(Lib_Pad, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI scePadGetCapability() {
    LOG_ERROR(Lib_Pad, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI scePadGetControllerInformation(s32 handle, OrbisPadControllerInformation* pInfo) {
    LOG_DEBUG(Lib_Pad, "called handle = {}", handle);
    auto it = handle_to_controller_map.find(handle);
    if (it == handle_to_controller_map.end()) {
        return ORBIS_PAD_ERROR_INVALID_HANDLE;
    }
    const Input::State state = it->second->ReadState();

    std::memset(pInfo, 0, sizeof(OrbisPadControllerInformation));
    pInfo->touchPadInfo.pixelDensity = 1;
    pInfo->touchPadInfo.resolution.x = 1920;
    pInfo->touchPadInfo.resolution.y = 942; // DualShock 4; touch y is sent as 0..941
    pInfo->stickInfo.deadZoneLeft = 1;
    pInfo->stickInfo.deadZoneRight = 1;
    pInfo->connectionType = ORBIS_PAD_CONNECTION_TYPE_LOCAL;
    pInfo->connectedCount = state.connected_count;
    pInfo->deviceClass = OrbisPadDeviceClass::Standard;
    pInfo->connected = state.connected;
    if (state.connected) {
        pInfo->deviceClass = EmulatorSettings.IsUsingSpecialPad()
                                 ? (OrbisPadDeviceClass)EmulatorSettings.GetSpecialPadClass()
                                 : OrbisPadDeviceClass::Standard;
    }
    LOG_DEBUG(Lib_Pad, "c: {} cc: {}, ct: {}, dc: {}", pInfo->connected, pInfo->connectedCount,
              pInfo->connectionType, std::to_underlying(pInfo->deviceClass));
    return ORBIS_OK;
}

int PS4_SYSV_ABI scePadGetDataInternal() {
    LOG_ERROR(Lib_Pad, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI scePadGetDeviceId() {
    LOG_ERROR(Lib_Pad, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI scePadGetDeviceInfo() {
    LOG_ERROR(Lib_Pad, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI scePadGetExtControllerInformation(s32 handle,
                                                   OrbisPadExtendedControllerInformation* pInfo) {
    LOG_INFO(Lib_Pad, "called handle = {}", handle);
    std::memset(pInfo, 0, sizeof(OrbisPadExtendedControllerInformation));
    return scePadGetControllerInformation(handle, &pInfo->base);
}

int PS4_SYSV_ABI scePadGetExtensionUnitInfo() {
    LOG_ERROR(Lib_Pad, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI scePadGetFeatureReport() {
    LOG_ERROR(Lib_Pad, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI scePadGetHandle(Libraries::UserService::OrbisUserServiceUserId userId, s32 type,
                                 s32 index) {
    if (!g_initialized) {
        return ORBIS_PAD_ERROR_NOT_INITIALIZED;
    }
    if (userId == -1) {
        return ORBIS_PAD_ERROR_DEVICE_NO_HANDLE;
    }
    auto it = pad_handle_map.find({userId, type, index});
    if (it == pad_handle_map.end()) {
        return ORBIS_PAD_ERROR_DEVICE_NO_HANDLE;
    }
    s32 pad_handle = it->second;
    LOG_DEBUG(Lib_Pad, "called, userid: {}, out pad handle: {}", userId, pad_handle);
    return pad_handle;
}

int PS4_SYSV_ABI scePadGetIdleCount() {
    LOG_ERROR(Lib_Pad, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI scePadGetInfo(OrbisPadInfo* data) {
    LOG_WARNING(Lib_Pad, "(DUMMY) called");
    if (!data) {
        return ORBIS_PAD_ERROR_INVALID_ARG;
    }
    auto& controllers = *Common::Singleton<GameControllers>::Instance();
    auto col = controllers[0]->GetLightBarRGB();
    std::memset(data, 0, sizeof(OrbisPadInfo));
    data->unk1 = 0x1;
    data->pad_handle = 1;
    data->unk3 = 0x00000101;
    data->colour = col.r + (col.g << 8) + (col.b << 16);
    return ORBIS_OK;
}

int PS4_SYSV_ABI scePadGetInfoByPortType() {
    LOG_ERROR(Lib_Pad, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI scePadGetLicenseControllerInformation() {
    LOG_ERROR(Lib_Pad, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI scePadGetMotionSensorPosition() {
    LOG_ERROR(Lib_Pad, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI scePadGetMotionTimerUnit() {
    LOG_ERROR(Lib_Pad, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI scePadGetSphereRadius() {
    LOG_ERROR(Lib_Pad, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI scePadGetVersionInfo() {
    LOG_ERROR(Lib_Pad, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI scePadInit() {
    LOG_ERROR(Lib_Pad, "(STUBBED) called");
    g_initialized = true;
    return ORBIS_OK;
}

int PS4_SYSV_ABI scePadIsBlasterConnected() {
    LOG_ERROR(Lib_Pad, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI scePadIsDS4Connected() {
    LOG_ERROR(Lib_Pad, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI scePadIsLightBarBaseBrightnessControllable() {
    LOG_ERROR(Lib_Pad, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI scePadIsMoveConnected() {
    LOG_ERROR(Lib_Pad, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI scePadIsMoveReproductionModel() {
    LOG_ERROR(Lib_Pad, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI scePadIsValidHandle() {
    LOG_ERROR(Lib_Pad, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI scePadMbusInit() {
    LOG_ERROR(Lib_Pad, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI scePadMbusTerm() {
    LOG_ERROR(Lib_Pad, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI scePadOpen(Libraries::UserService::OrbisUserServiceUserId userId, s32 type,
                            s32 index, const OrbisPadOpenParam* pParam) {
    if (!g_initialized) {
        return ORBIS_PAD_ERROR_NOT_INITIALIZED;
    }
    if (userId < 0) {
        return ORBIS_DEVICE_SERVICE_ERROR_INVALID_USER;
    }
    if (pad_handle_map.find({userId, type, index}) != pad_handle_map.end()) {
        return ORBIS_PAD_ERROR_ALREADY_OPENED;
    }
    auto& controllers = *Common::Singleton<GameControllers>::Instance();
    if (userId == ORBIS_USER_SERVICE_USER_ID_SYSTEM) {
        if (type == ORBIS_PAD_PORT_TYPE_REMOTE_CONTROL) {
            s32 new_handle = pad_handle_counter++;
            pad_handle_map[{userId, type, index}] = new_handle;
            handle_to_controller_map[new_handle] = controllers[4];
            LOG_INFO(Lib_Pad, "Opened a TV remote device, out handle: {}", new_handle);
            return new_handle;
        }
        return ORBIS_DEVICE_SERVICE_ERROR_INVALID_USER;
    }
    if (type == ORBIS_PAD_PORT_TYPE_REMOTE_CONTROL) {
        return ORBIS_PAD_ERROR_INVALID_ARG;
    }
    auto u = UserManagement.GetUserByID(userId);
    if (!u) {
        return ORBIS_DEVICE_SERVICE_ERROR_USER_NOT_LOGIN;
    }
    s32 new_handle = pad_handle_counter++;
    pad_handle_map[{userId, type, index}] = new_handle;

    handle_to_controller_map[new_handle] =
        controllers[type == (EmulatorSettings.IsUsingSpecialPad() ? 2 : 0)
                        ? UserManagement.GetUserByID(userId)->player_index - 1
                        : 4];
    LOG_INFO(Lib_Pad,
             "called user_id = {}, type = {}, index = {}, player index = {}, out handle = {}",
             userId, type, index, u->player_index, new_handle);
    scePadResetLightBar(new_handle);
    scePadResetOrientation(new_handle);
    return new_handle;
}

int PS4_SYSV_ABI scePadOpenExt(Libraries::UserService::OrbisUserServiceUserId userId, s32 type,
                               s32 index, const OrbisPadOpenExtParam* pParam) {
    LOG_WARNING(Lib_Pad, "Redirect to scePadOpen");
    return scePadOpen(userId, type, index, nullptr);
}

int PS4_SYSV_ABI scePadOpenExt2() {
    LOG_ERROR(Lib_Pad, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI scePadOutputReport() {
    LOG_ERROR(Lib_Pad, "(STUBBED) called");
    return ORBIS_OK;
}

int ProcessStates(OrbisPadData* pData, const Input::State* states, s32 num) {
    if (num > 0 && !states[0].connected) {
        pData[0] = {};
        pData[0].orientation = {0.0f, 0.0f, 0.0f, 1.0f};
        pData[0].connected = false;
        return 1;
    }

    const bool gamepad_input_intercepted = ImGui::Core::IsGamepadInputCaptured();
    for (int i = 0; i < num; i++) {
        pData[i] = {};
        if (gamepad_input_intercepted) {
            pData[i].buttons = OrbisPadButtonDataOffset::Intercepted;
            pData[i].leftStick = {128, 128};
            pData[i].rightStick = {128, 128};
            pData[i].orientation = {0.0f, 0.0f, 0.0f, 1.0f};
            pData[i].connected = states[i].connected;
            pData[i].timestamp = states[i].time;
            pData[i].connectedCount = states[i].connected_count;
            pData[i].deviceUniqueDataLen = 0;
            continue;
        }

        pData[i].buttons = states[i].buttonsState;
        pData[i].leftStick.x = states[i].axes[static_cast<int>(Input::Axis::LeftX)];
        pData[i].leftStick.y = states[i].axes[static_cast<int>(Input::Axis::LeftY)];
        pData[i].rightStick.x = states[i].axes[static_cast<int>(Input::Axis::RightX)];
        pData[i].rightStick.y = states[i].axes[static_cast<int>(Input::Axis::RightY)];
        pData[i].analogButtons.l2 = states[i].axes[static_cast<int>(Input::Axis::TriggerLeft)];
        pData[i].analogButtons.r2 = states[i].axes[static_cast<int>(Input::Axis::TriggerRight)];
        pData[i].acceleration.x = states[i].acceleration.x * 0.098;
        pData[i].acceleration.y = states[i].acceleration.y * 0.098;
        pData[i].acceleration.z = states[i].acceleration.z * 0.098;
        pData[i].angularVelocity.x = states[i].angularVelocity.x;
        pData[i].angularVelocity.y = states[i].angularVelocity.y;
        pData[i].angularVelocity.z = states[i].angularVelocity.z;
        pData[i].orientation = states[i].orientation;
        pData[i].touchData.touchNum =
            (states[i].touchpad[0].state ? 1 : 0) + (states[i].touchpad[1].state ? 1 : 0);

        if (!states[i].touchpad[0].state && states[i].touchpad[1].state) {
            pData[i].touchData.touch[0].x = states[i].touchpad[1].x;
            pData[i].touchData.touch[0].y = states[i].touchpad[1].y;
            pData[i].touchData.touch[0].id = states[i].touchpad[1].ID;
        } else {
            pData[i].touchData.touch[0].x = states[i].touchpad[0].x;
            pData[i].touchData.touch[0].y = states[i].touchpad[0].y;
            pData[i].touchData.touch[0].id = states[i].touchpad[0].ID;
            pData[i].touchData.touch[1].x = states[i].touchpad[1].x;
            pData[i].touchData.touch[1].y = states[i].touchpad[1].y;
            pData[i].touchData.touch[1].id = states[i].touchpad[1].ID;
        }
        if (Common::ElfInfo::Instance().FirmwareVer() > Common::ElfInfo::FW_350) {
            pData[i].touchData.time_since_touch_held_down = states[i].touch_time_since_held_down;
        }
        pData[i].connected = states[i].connected;
        pData[i].timestamp = states[i].time;
        pData[i].connectedCount = states[i].connected_count;
        pData[i].deviceUniqueDataLen = 0;
    }

    return num;
}

int PS4_SYSV_ABI scePadRead(s32 handle, OrbisPadData* pData, s32 num) {
    LOG_TRACE(Lib_Pad, "called");
    if (pData == nullptr || num < 1 || num > ORBIS_PAD_MAX_DATA_NUM) {
        return ORBIS_PAD_ERROR_INVALID_ARG;
    }
    auto it = handle_to_controller_map.find(handle);
    if (it == handle_to_controller_map.end()) {
        return ORBIS_PAD_ERROR_INVALID_HANDLE;
    }
    auto& controller = *it->second;
    std::array<Input::State, ORBIS_PAD_MAX_DATA_NUM> states;
    const int ret_num = controller.ReadStates(states.data(), num);
    return ProcessStates(pData, states.data(), ret_num);
}

int PS4_SYSV_ABI scePadReadBlasterForTracker() {
    LOG_ERROR(Lib_Pad, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI scePadReadExt(s32 handle, OrbisPadData* pData, s32 num) {
    LOG_TRACE(Lib_Pad, "handle: {}, num: {}", handle, num);
    // We don't currently support extensions, pass through.
    return scePadRead(handle, pData, num);
}

int PS4_SYSV_ABI scePadReadForTracker() {
    LOG_ERROR(Lib_Pad, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI scePadReadHistory() {
    LOG_ERROR(Lib_Pad, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI scePadReadState(s32 handle, OrbisPadData* pData) {
    LOG_TRACE(Lib_Pad, "handle: {}", handle);
    const int result = scePadRead(handle, pData, 1);
    return result < 0 ? result : ORBIS_OK;
}

int PS4_SYSV_ABI scePadReadStateExt(s32 handle, OrbisPadData* pData) {
    LOG_TRACE(Lib_Pad, "handle: {}", handle);
    // We don't currently support extensions, pass through.
    return scePadReadState(handle, pData);
}

int PS4_SYSV_ABI scePadResetLightBar(s32 handle) {
    LOG_DEBUG(Lib_Pad, "called, handle: {}", handle);
    auto it = handle_to_controller_map.find(handle);
    if (it == handle_to_controller_map.end()) {
        return ORBIS_PAD_ERROR_INVALID_HANDLE;
    }
    auto& controller = *it->second;
    auto u = UserManagement.GetUserByPlayerIndex(controller.user_id);
    s32 colour_index = u ? u->user_color - 1 : 0;
    Input::Colour colour{255, 0, 0};
    if (colour_index >= 0 && colour_index <= 3) {
        colour = Input::g_user_colours[colour_index];
    } else {
        LOG_ERROR(Lib_Pad, "Invalid user colour value {} for controller {}, falling back to blue",
                  colour_index, handle);
    }
    controller.SetLightBarRGB(colour);
    return ORBIS_OK;
}

int PS4_SYSV_ABI scePadResetLightBarAll() {
    LOG_ERROR(Lib_Pad, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI scePadResetLightBarAllByPortType() {
    LOG_ERROR(Lib_Pad, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI scePadResetOrientation(s32 handle) {
    LOG_INFO(Lib_Pad, "scePadResetOrientation called handle = {}", handle);

    auto it = handle_to_controller_map.find(handle);
    if (it == handle_to_controller_map.end()) {
        return ORBIS_PAD_ERROR_INVALID_HANDLE;
    }
    auto& controller = *it->second;
    controller.ResetOrientation();

    return ORBIS_OK;
}

int PS4_SYSV_ABI scePadResetOrientationForTracker() {
    LOG_ERROR(Lib_Pad, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI scePadSetAngularVelocityBiasCorrectionState() {
    LOG_ERROR(Lib_Pad, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI scePadSetAngularVelocityDeadbandState(s32 handle, bool bEnable) {
    LOG_ERROR(Lib_Pad, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI scePadSetAutoPowerOffCount() {
    LOG_ERROR(Lib_Pad, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI scePadSetButtonRemappingInfo() {
    LOG_ERROR(Lib_Pad, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI scePadSetConnection() {
    LOG_ERROR(Lib_Pad, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI scePadSetExtensionReport() {
    LOG_ERROR(Lib_Pad, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI scePadSetFeatureReport() {
    LOG_ERROR(Lib_Pad, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI scePadSetForceIntercepted() {
    LOG_ERROR(Lib_Pad, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI scePadSetLightBar(s32 handle, const OrbisPadLightBarParam* pParam) {
    auto it = handle_to_controller_map.find(handle);
    if (it == handle_to_controller_map.end()) {
        return ORBIS_PAD_ERROR_INVALID_HANDLE;
    }
    auto& controller = *it->second;
    if (pParam != nullptr) {
        LOG_DEBUG(Lib_Pad, "called handle = {} rgb = {} {} {}", handle, pParam->r, pParam->g,
                  pParam->b);

        if (pParam->r < 0xD && pParam->g < 0xD && pParam->b < 0xD) {
            LOG_TRACE(Lib_Pad, "Invalid lightbar setting");
            return ORBIS_PAD_ERROR_INVALID_LIGHTBAR_SETTING;
        }

        auto& controllers = *Common::Singleton<GameControllers>::Instance();
        controller.SetLightBarRGB(pParam->r, pParam->g, pParam->b);
        return ORBIS_OK;
    }
    return ORBIS_PAD_ERROR_INVALID_ARG;
}

int PS4_SYSV_ABI scePadSetLightBarBaseBrightness() {
    LOG_ERROR(Lib_Pad, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI scePadSetLightBarBlinking() {
    LOG_ERROR(Lib_Pad, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI scePadSetLightBarForTracker(s32 handle, const OrbisPadLightBarParam* pParam) {
    LOG_INFO(Lib_Pad, "called, r: {} g: {} b: {}", pParam->r, pParam->g, pParam->b);
    auto it = handle_to_controller_map.find(handle);
    if (it == handle_to_controller_map.end()) {
        return ORBIS_PAD_ERROR_INVALID_HANDLE;
    }
    auto& controller = *it->second;
    controller.SetLightBarRGB(pParam->r, pParam->g, pParam->b);
    return ORBIS_OK;
}

int PS4_SYSV_ABI scePadSetLoginUserNumber() {
    LOG_ERROR(Lib_Pad, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI scePadSetMotionSensorState(s32 handle, bool bEnable) {
    LOG_ERROR(Lib_Pad, "(STUBBED) called");
    return ORBIS_OK;
    // it's already handled by the SDL backend and will be on no matter what
    // (assuming the controller supports it)
}

int PS4_SYSV_ABI scePadSetProcessFocus() {
    LOG_ERROR(Lib_Pad, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI scePadSetProcessPrivilege() {
    LOG_ERROR(Lib_Pad, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI scePadSetProcessPrivilegeOfButtonRemapping() {
    LOG_ERROR(Lib_Pad, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI scePadSetShareButtonMaskForRemotePlay() {
    LOG_ERROR(Lib_Pad, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI scePadSetTiltCorrectionState(s32 handle, bool bEnable) {
    LOG_ERROR(Lib_Pad, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI scePadSetUserColor() {
    LOG_ERROR(Lib_Pad, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI scePadSetVibration(s32 handle, const OrbisPadVibrationParam* pParam) {
    auto it = handle_to_controller_map.find(handle);
    if (it == handle_to_controller_map.end()) {
        return ORBIS_PAD_ERROR_INVALID_HANDLE;
    }
    auto& controller = *it->second;
    if (pParam != nullptr) {
        LOG_DEBUG(Lib_Pad, "scePadSetVibration called handle = {} data = {} , {}", handle,
                  pParam->smallMotor, pParam->largeMotor);
        controller.SetVibration(pParam->smallMotor, pParam->largeMotor);
        return ORBIS_OK;
    }
    return ORBIS_PAD_ERROR_INVALID_ARG;
}

int PS4_SYSV_ABI scePadSetVibrationForce() {
    LOG_ERROR(Lib_Pad, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI scePadSetVrTrackingMode() {
    LOG_ERROR(Lib_Pad, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI scePadShareOutputData() {
    LOG_ERROR(Lib_Pad, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI scePadStartRecording() {
    LOG_ERROR(Lib_Pad, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI scePadStopRecording() {
    LOG_ERROR(Lib_Pad, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI scePadSwitchConnection() {
    LOG_ERROR(Lib_Pad, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI scePadVertualDeviceAddDevice() {
    LOG_ERROR(Lib_Pad, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI scePadVirtualDeviceAddDevice() {
    LOG_ERROR(Lib_Pad, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI scePadVirtualDeviceDeleteDevice() {
    LOG_ERROR(Lib_Pad, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI scePadVirtualDeviceDisableButtonRemapping() {
    LOG_ERROR(Lib_Pad, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI scePadVirtualDeviceGetRemoteSetting() {
    LOG_ERROR(Lib_Pad, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI scePadVirtualDeviceInsertData() {
    LOG_ERROR(Lib_Pad, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI Func_298D21481F94C9FA() {
    LOG_ERROR(Lib_Pad, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI Func_51E514BCD3A05CA5() {
    LOG_ERROR(Lib_Pad, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI Func_89C9237E393DA243() {
    LOG_ERROR(Lib_Pad, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI Func_EF103E845B6F0420() {
    LOG_ERROR(Lib_Pad, "(STUBBED) called");
    return ORBIS_OK;
}

void RegisterLib(HleModuleDefinition& module) {
    module.AddLibrary("libScePad", 1, "libScePad");
    Common::Singleton<GameControllers>::Instance()->TryOpenSDLControllers();

    module.AddExports(
        "libScePad", 1, "libScePad", Hle::Export::Func<&scePadClose, "6ncge5+l5Qs">,
        Hle::Export::Func<&scePadConnectPort, "kazv1NzSB8c">,
        Hle::Export::Func<&scePadDeviceClassGetExtendedInformation, "AcslpN1jHR8">,
        Hle::Export::Func<&scePadDeviceClassParseData, "IHPqcbc0zCA">,
        Hle::Export::Func<&scePadDeviceOpen, "d7bXuEBycDI">,
        Hle::Export::Func<&scePadDisableVibration, "0aziJjRZxqQ">,
        Hle::Export::Func<&scePadDisconnectDevice, "pnZXireDoeI">,
        Hle::Export::Func<&scePadDisconnectPort, "9ez71nWSvD0">,
        Hle::Export::Func<&scePadEnableAutoDetect, "77ooWxGOIVs">,
        Hle::Export::Func<&scePadEnableExtensionPort, "+cE4Jx431wc">,
        Hle::Export::Func<&scePadEnableSpecificDeviceClass, "E1KEw5XMGQQ">,
        Hle::Export::Func<&scePadEnableUsbConnection, "DD-KiRLBqkQ">,
        Hle::Export::Func<&scePadGetBluetoothAddress, "Q66U8FdrMaw">,
        Hle::Export::Func<&scePadGetCapability, "qtasqbvwgV4">,
        Hle::Export::Func<&scePadGetControllerInformation, "gjP9-KQzoUk">,
        Hle::Export::Func<&scePadGetDataInternal, "Uq6LgTJEmQs">,
        Hle::Export::Func<&scePadGetDeviceId, "hDgisSGkOgw">,
        Hle::Export::Func<&scePadGetDeviceInfo, "4rS5zG7RFaM">,
        Hle::Export::Func<&scePadGetExtControllerInformation, "hGbf2QTBmqc">,
        Hle::Export::Func<&scePadGetExtensionUnitInfo, "1DmZjZAuzEM">,
        Hle::Export::Func<&scePadGetFeatureReport, "PZSoY8j0Pko">,
        Hle::Export::Func<&scePadGetHandle, "u1GRHp+oWoY">,
        Hle::Export::Func<&scePadGetIdleCount, "kiA9bZhbnAg">,
        Hle::Export::Func<&scePadGetInfo, "1Odcw19nADw">,
        Hle::Export::Func<&scePadGetInfoByPortType, "4x5Im8pr0-4">,
        Hle::Export::Func<&scePadGetLicenseControllerInformation, "vegw8qax5MI">,
        Hle::Export::Func<&scePadGetMotionSensorPosition, "WPIB7zBWxVE">,
        Hle::Export::Func<&scePadGetMotionTimerUnit, "k4+nDV9vbT0">,
        Hle::Export::Func<&scePadGetSphereRadius, "do-JDWX+zRs">,
        Hle::Export::Func<&scePadGetVersionInfo, "QuOaoOcSOw0">,
        Hle::Export::Func<&scePadInit, "hv1luiJrqQM">,
        Hle::Export::Func<&scePadIsBlasterConnected, "bi0WNvZ1nug">,
        Hle::Export::Func<&scePadIsDS4Connected, "mEC+xJKyIjQ">,
        Hle::Export::Func<&scePadIsLightBarBaseBrightnessControllable, "d2Qk-i8wGak">,
        Hle::Export::Func<&scePadIsMoveConnected, "4y9RNPSBsqg">,
        Hle::Export::Func<&scePadIsMoveReproductionModel, "9e56uLgk5y0">,
        Hle::Export::Func<&scePadIsValidHandle, "pFTi-yOrVeQ">,
        Hle::Export::Func<&scePadMbusInit, "CfwUlQtCFi4">,
        Hle::Export::Func<&scePadMbusTerm, "s7CvzS+9ZIs">,
        Hle::Export::Func<&scePadOpen, "xk0AcarP3V4">,
        Hle::Export::Func<&scePadOpenExt, "WFIiSfXGUq8">,
        Hle::Export::Func<&scePadOpenExt2, "71E9e6n+2R8">,
        Hle::Export::Func<&scePadOutputReport, "DrUu8cPrje8">,
        Hle::Export::Func<&scePadRead, "q1cHNfGycLI">,
        Hle::Export::Func<&scePadReadBlasterForTracker, "fm1r2vv5+OU">,
        Hle::Export::Func<&scePadReadExt, "QjwkT2Ycmew">,
        Hle::Export::Func<&scePadReadForTracker, "2NhkFTRnXHk">,
        Hle::Export::Func<&scePadReadHistory, "3u4M8ck9vJM">,
        Hle::Export::Func<&scePadReadState, "YndgXqQVV7c">,
        Hle::Export::Func<&scePadReadStateExt, "5Wf4q349s+Q">,
        Hle::Export::Func<&scePadResetLightBar, "DscD1i9HX1w">,
        Hle::Export::Func<&scePadResetLightBarAll, "+4c9xRLmiXQ">,
        Hle::Export::Func<&scePadResetLightBarAllByPortType, "+Yp6+orqf1M">,
        Hle::Export::Func<&scePadResetOrientation, "rIZnR6eSpvk">,
        Hle::Export::Func<&scePadResetOrientationForTracker, "jbAqAvLEP4A">,
        Hle::Export::Func<&scePadSetAngularVelocityBiasCorrectionState, "KLmYx9ij2h0">,
        Hle::Export::Func<&scePadSetAngularVelocityDeadbandState, "r44mAxdSG+U">,
        Hle::Export::Func<&scePadSetAutoPowerOffCount, "ew647HuKi2Y">,
        Hle::Export::Func<&scePadSetButtonRemappingInfo, "MbTt1EHYCTg">,
        Hle::Export::Func<&scePadSetConnection, "MLA06oNfF+4">,
        Hle::Export::Func<&scePadSetExtensionReport, "bsbHFI0bl5s">,
        Hle::Export::Func<&scePadSetFeatureReport, "xqgVCEflEDY">,
        Hle::Export::Func<&scePadSetForceIntercepted, "lrjFx4xWnY8">,
        Hle::Export::Func<&scePadSetLightBar, "RR4novUEENY">);

    module.AddExports("libScePad", 1, "libScePad",
                      Hle::Export::Func<&scePadSetLightBarBaseBrightness, "dhQXEvmrVNQ">,
                      Hle::Export::Func<&scePadSetLightBarBlinking, "etaQhgPHDRY">,
                      Hle::Export::Func<&scePadSetLightBarForTracker, "iHuOWdvQVpg">,
                      Hle::Export::Func<&scePadSetLoginUserNumber, "o-6Y99a8dKU">,
                      Hle::Export::Func<&scePadSetMotionSensorState, "clVvL4ZDntw">,
                      Hle::Export::Func<&scePadSetProcessFocus, "flYYxek1wy8">,
                      Hle::Export::Func<&scePadSetProcessPrivilege, "DmBx8K+jDWw">,
                      Hle::Export::Func<&scePadSetProcessPrivilegeOfButtonRemapping, "FbxEpTRDou8">,
                      Hle::Export::Func<&scePadSetShareButtonMaskForRemotePlay, "yah8Bk4TcYY">,
                      Hle::Export::Func<&scePadSetTiltCorrectionState, "vDLMoJLde8I">,
                      Hle::Export::Func<&scePadSetUserColor, "z+GEemoTxOo">,
                      Hle::Export::Func<&scePadSetVibration, "yFVnOdGxvZY">,
                      Hle::Export::Func<&scePadSetVibrationForce, "8BOObG94-tc">,
                      Hle::Export::Func<&scePadSetVrTrackingMode, "--jrY4SHfm8">,
                      Hle::Export::Func<&scePadShareOutputData, "zFJ35q3RVnY">,
                      Hle::Export::Func<&scePadStartRecording, "80XdmVYsNPA">,
                      Hle::Export::Func<&scePadStopRecording, "gAHvg6JPIic">,
                      Hle::Export::Func<&scePadSwitchConnection, "Oi7FzRWFr0Y">,
                      Hle::Export::Func<&scePadVertualDeviceAddDevice, "0MB5x-ieRGI">,
                      Hle::Export::Func<&scePadVirtualDeviceAddDevice, "N7tpsjWQ87s">,
                      Hle::Export::Func<&scePadVirtualDeviceDeleteDevice, "PFec14-UhEQ">,
                      Hle::Export::Func<&scePadVirtualDeviceDisableButtonRemapping, "pjPCronWdxI">,
                      Hle::Export::Func<&scePadVirtualDeviceGetRemoteSetting, "LKXfw7VJYqg">,
                      Hle::Export::Func<&scePadVirtualDeviceInsertData, "IWOyO5jKuZg">,
                      Hle::Export::Func<&Func_298D21481F94C9FA, "KY0hSB+Uyfo">,
                      Hle::Export::Func<&Func_51E514BCD3A05CA5, "UeUUvNOgXKU">,
                      Hle::Export::Func<&Func_89C9237E393DA243, "ickjfjk9okM">,
                      Hle::Export::Func<&Func_EF103E845B6F0420, "7xA+hFtvBCA">);
};

} // namespace Libraries::Pad
