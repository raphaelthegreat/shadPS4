// SPDX-FileCopyrightText: Copyright 2024-2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include "common/logging/log.h"
#include "core/libraries/error_codes.h"
#include "core/libraries/keyboard/keyboard.h"
#include "core/libraries/libs.h"

#include "SDL3/SDL_keyboard.h"
#include "core/emulator_settings.h"
#include "keyboard.h"

namespace Libraries::Keyboard {

s32 PS4_SYSV_ABI sceKeyboardClose() {
    LOG_ERROR(Lib_Keyboard, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceKeyboardConnectPort() {
    LOG_ERROR(Lib_Keyboard, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceKeyboardDebugGetDeviceId() {
    LOG_ERROR(Lib_Keyboard, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceKeyboardDeviceOpen() {
    LOG_ERROR(Lib_Keyboard, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceKeyboardDisconnectDevice() {
    LOG_ERROR(Lib_Keyboard, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceKeyboardDisconnectPort() {
    LOG_ERROR(Lib_Keyboard, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceKeyboardGetConnection() {
    LOG_ERROR(Lib_Keyboard, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceKeyboardGetDeviceInfo() {
    LOG_ERROR(Lib_Keyboard, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceKeyboardGetKey2Char() {
    LOG_ERROR(Lib_Keyboard, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceKeyboardInit() {
    LOG_ERROR(Lib_Keyboard, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceKeyboardMbusInit() {
    LOG_ERROR(Lib_Keyboard, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceKeyboardOpen() {
    LOG_ERROR(Lib_Keyboard, "(STUBBED) called");
    return 1;
}

s32 PS4_SYSV_ABI sceKeyboardRead() {
    LOG_ERROR(Lib_Keyboard, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceKeyboardReadState(s32 handle, OrbisKeyboardData* data) {
    LOG_DEBUG(Lib_Keyboard, "(DUMMY) called");
    if (handle != 1) {
        return ORBIS_KEYBOARD_ERROR_INVALID_HANDLE;
    }
    if (!EmulatorSettings.IsKeyboardUsedAsKeyboard()) {
        data->nkeys = 0;
        return ORBIS_OK;
    }
    static bool prev_state[SDL_SCANCODE_COUNT]{};
    s32 numkeys;
    auto buf = SDL_GetKeyboardState(&numkeys);
    int j = 0;
    for (int i = 0; i < SDL_SCANCODE_COUNT; i++) {
        if (buf[i]) {
            data->keycodes[j++] = i;
        }
    }
    data->nkeys = j;
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceKeyboardSetProcessFocus() {
    LOG_ERROR(Lib_Keyboard, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceKeyboardSetProcessPrivilege() {
    LOG_ERROR(Lib_Keyboard, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI Func_97BEA3A6D1DF8B33() {
    LOG_ERROR(Lib_Keyboard, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceDbgKeyboardClose() {
    LOG_ERROR(Lib_Keyboard, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceDbgKeyboardGetKey2Char() {
    LOG_ERROR(Lib_Keyboard, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceDbgKeyboardInit() {
    LOG_ERROR(Lib_Keyboard, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceDbgKeyboardOpen() {
    LOG_ERROR(Lib_Keyboard, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceDbgKeyboardRead() {
    LOG_ERROR(Lib_Keyboard, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceDbgKeyboardReadState() {
    LOG_ERROR(Lib_Keyboard, "(STUBBED) called");
    return ORBIS_OK;
}

bool PushSDLEvent(SDL_Event& e) {
    if (!EmulatorSettings.IsKeyboardUsedAsKeyboard()) {
        return false;
    }
    return e.type == SDL_EVENT_KEY_DOWN || e.type == SDL_EVENT_KEY_UP;
}

void RegisterLib(HleModuleDefinition& module) {

    module.AddExports("libSceKeyboard", 1, "libSceKeyboard",
                      Hle::Export::Func<&sceKeyboardClose, "0LWei+c7RNc">,
                      Hle::Export::Func<&sceKeyboardConnectPort, "cKyUWdEKBME">,
                      Hle::Export::Func<&sceKeyboardDebugGetDeviceId, "qkHOAYtCFxg">,
                      Hle::Export::Func<&sceKeyboardDeviceOpen, "0lAFLqZonXI">,
                      Hle::Export::Func<&sceKeyboardDisconnectDevice, "DhTavziiZ80">,
                      Hle::Export::Func<&sceKeyboardDisconnectPort, "Hdm6rO0xlnw">,
                      Hle::Export::Func<&sceKeyboardGetConnection, "XNArvUsT18s">,
                      Hle::Export::Func<&sceKeyboardGetDeviceInfo, "84mvEJFMYK4">,
                      Hle::Export::Func<&sceKeyboardGetKey2Char, "yO9JwdRhtSA">,
                      Hle::Export::Func<&sceKeyboardInit, "wadT3QBCGY0">,
                      Hle::Export::Func<&sceKeyboardMbusInit, "6zKouhabgjM">,
                      Hle::Export::Func<&sceKeyboardOpen, "HJ+KnEHcaxI">,
                      Hle::Export::Func<&sceKeyboardRead, "xybbGMCr738">,
                      Hle::Export::Func<&sceKeyboardReadState, "6HpE68bzX6M">,
                      Hle::Export::Func<&sceKeyboardSetProcessFocus, "jqRcNtZmLuE">,
                      Hle::Export::Func<&sceKeyboardSetProcessPrivilege, "K1A7IJp5xYc">,
                      Hle::Export::Func<&Func_97BEA3A6D1DF8B33, "l76jptHfizM">);

    module.AddExports("libSceDbgKeyboard", 1, "libSceKeyboard",
                      Hle::Export::Func<&sceDbgKeyboardClose, "FU9dBtKaM90">,
                      Hle::Export::Func<&sceDbgKeyboardGetKey2Char, "61ykjnH3AR4">,
                      Hle::Export::Func<&sceDbgKeyboardInit, "bRuUeIPXFDM">,
                      Hle::Export::Func<&sceDbgKeyboardOpen, "TESmX5D-i54">,
                      Hle::Export::Func<&sceDbgKeyboardRead, "vKbf07G7KPE">,
                      Hle::Export::Func<&sceDbgKeyboardReadState, "HJMS5pu4dvY">);
};

} // namespace Libraries::Keyboard
