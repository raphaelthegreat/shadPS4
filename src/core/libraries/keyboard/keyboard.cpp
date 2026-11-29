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
    auto& libSceKeyboard = module.AddLibrary("libSceKeyboard", 1, "libSceKeyboard");
    auto& libSceDbgKeyboard = module.AddLibrary("libSceDbgKeyboard", 1, "libSceKeyboard");


    LIB_FUNCTION(libSceKeyboard, "0LWei+c7RNc", sceKeyboardClose);
    LIB_FUNCTION(libSceKeyboard, "cKyUWdEKBME", sceKeyboardConnectPort);
    LIB_FUNCTION(libSceKeyboard, "qkHOAYtCFxg", sceKeyboardDebugGetDeviceId);
    LIB_FUNCTION(libSceKeyboard, "0lAFLqZonXI", sceKeyboardDeviceOpen);
    LIB_FUNCTION(libSceKeyboard, "DhTavziiZ80", sceKeyboardDisconnectDevice);
    LIB_FUNCTION(libSceKeyboard, "Hdm6rO0xlnw", sceKeyboardDisconnectPort);
    LIB_FUNCTION(libSceKeyboard, "XNArvUsT18s", sceKeyboardGetConnection);
    LIB_FUNCTION(libSceKeyboard, "84mvEJFMYK4", sceKeyboardGetDeviceInfo);
    LIB_FUNCTION(libSceKeyboard, "yO9JwdRhtSA", sceKeyboardGetKey2Char);
    LIB_FUNCTION(libSceKeyboard, "wadT3QBCGY0", sceKeyboardInit);
    LIB_FUNCTION(libSceKeyboard, "6zKouhabgjM", sceKeyboardMbusInit);
    LIB_FUNCTION(libSceKeyboard, "HJ+KnEHcaxI", sceKeyboardOpen);
    LIB_FUNCTION(libSceKeyboard, "xybbGMCr738", sceKeyboardRead);
    LIB_FUNCTION(libSceKeyboard, "6HpE68bzX6M", sceKeyboardReadState);
    LIB_FUNCTION(libSceKeyboard, "jqRcNtZmLuE", sceKeyboardSetProcessFocus);
    LIB_FUNCTION(libSceKeyboard, "K1A7IJp5xYc", sceKeyboardSetProcessPrivilege);
    LIB_FUNCTION(libSceKeyboard, "l76jptHfizM", Func_97BEA3A6D1DF8B33);
    LIB_FUNCTION(libSceDbgKeyboard, "FU9dBtKaM90", sceDbgKeyboardClose);
    LIB_FUNCTION(libSceDbgKeyboard, "61ykjnH3AR4", sceDbgKeyboardGetKey2Char);
    LIB_FUNCTION(libSceDbgKeyboard, "bRuUeIPXFDM", sceDbgKeyboardInit);
    LIB_FUNCTION(libSceDbgKeyboard, "TESmX5D-i54", sceDbgKeyboardOpen);
    LIB_FUNCTION(libSceDbgKeyboard, "vKbf07G7KPE", sceDbgKeyboardRead);
    LIB_FUNCTION(libSceDbgKeyboard, "HJMS5pu4dvY", sceDbgKeyboardReadState);
};

} // namespace Libraries::Keyboard
