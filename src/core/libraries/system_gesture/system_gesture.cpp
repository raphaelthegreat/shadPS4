// SPDX-FileCopyrightText: Copyright 2025 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include "common/logging/log.h"
#include "common/singleton.h"
#include "core/libraries/libs.h"
#include "core/libraries/pad/pad.h"
#include "core/libraries/pad/pad_errors.h"
#include "input/controller.h"
#include "system_gesture.h"

namespace Libraries::SystemGesture {

using Input::GameController;

int PS4_SYSV_ABI sceSystemGestureAppendTouchRecognizer() {
    LOG_ERROR(Lib_SystemGesture, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemGestureClose() {
    LOG_ERROR(Lib_SystemGesture, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemGestureCreateTouchRecognizer() {
    LOG_ERROR(Lib_SystemGesture, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemGestureFinalizePrimitiveTouchRecognizer() {
    LOG_ERROR(Lib_SystemGesture, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemGestureGetPrimitiveTouchEventByIndex() {
    LOG_ERROR(Lib_SystemGesture, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemGestureGetPrimitiveTouchEventByPrimitiveID() {
    LOG_ERROR(Lib_SystemGesture, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemGestureGetPrimitiveTouchEvents() {
    LOG_ERROR(Lib_SystemGesture, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemGestureGetPrimitiveTouchEventsCount() {
    LOG_ERROR(Lib_SystemGesture, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemGestureGetTouchEventByEventID() {
    LOG_ERROR(Lib_SystemGesture, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemGestureGetTouchEventByIndex() {
    LOG_ERROR(Lib_SystemGesture, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemGestureGetTouchEvents() {
    LOG_ERROR(Lib_SystemGesture, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemGestureGetTouchEventsCount() {
    LOG_ERROR(Lib_SystemGesture, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemGestureGetTouchRecognizerInformation() {
    LOG_ERROR(Lib_SystemGesture, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemGestureInitializePrimitiveTouchRecognizer() {
    LOG_ERROR(Lib_SystemGesture, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemGestureOpen() {
    LOG_ERROR(Lib_SystemGesture, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemGestureRemoveTouchRecognizer() {
    LOG_ERROR(Lib_SystemGesture, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemGestureResetPrimitiveTouchRecognizer() {
    LOG_ERROR(Lib_SystemGesture, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemGestureResetTouchRecognizer() {
    LOG_ERROR(Lib_SystemGesture, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemGestureUpdateAllTouchRecognizer() {
    LOG_ERROR(Lib_SystemGesture, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemGestureUpdatePrimitiveTouchRecognizer() {
    LOG_ERROR(Lib_SystemGesture, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemGestureUpdateTouchRecognizer() {
    LOG_ERROR(Lib_SystemGesture, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSystemGestureUpdateTouchRecognizerRectangle() {
    LOG_ERROR(Lib_SystemGesture, "(STUBBED) called");
    return ORBIS_OK;
}

void RegisterLib(HleModuleDefinition& module) {
    auto& libSceSystemGesture = module.AddLibrary("libSceSystemGesture", 1, "libSceSystemGesture");
    LIB_FUNCTION(libSceSystemGesture, "1MMK0W-kMgA", sceSystemGestureAppendTouchRecognizer);
    LIB_FUNCTION(libSceSystemGesture, "j4yXIA2jJ68", sceSystemGestureClose);
    LIB_FUNCTION(libSceSystemGesture, "FWF8zkhr854", sceSystemGestureCreateTouchRecognizer);
    LIB_FUNCTION(libSceSystemGesture, "3QYCmMlOlCY", sceSystemGestureFinalizePrimitiveTouchRecognizer);
    LIB_FUNCTION(libSceSystemGesture, "KAeP0+cQPVU", sceSystemGestureGetPrimitiveTouchEventByIndex);
    LIB_FUNCTION(libSceSystemGesture, "yBaQ0h9m1NM", sceSystemGestureGetPrimitiveTouchEventByPrimitiveID);
    LIB_FUNCTION(libSceSystemGesture, "L8YmemOeSNY", sceSystemGestureGetPrimitiveTouchEvents);
    LIB_FUNCTION(libSceSystemGesture, "JhwByySf9FY", sceSystemGestureGetPrimitiveTouchEventsCount);
    LIB_FUNCTION(libSceSystemGesture, "lpsXm7tzeoc", sceSystemGestureGetTouchEventByEventID);
    LIB_FUNCTION(libSceSystemGesture, "TSKvgSz5ChU", sceSystemGestureGetTouchEventByIndex);
    LIB_FUNCTION(libSceSystemGesture, "fLTseA7XiWY", sceSystemGestureGetTouchEvents);
    LIB_FUNCTION(libSceSystemGesture, "h8uongcBNVs", sceSystemGestureGetTouchEventsCount);
    LIB_FUNCTION(libSceSystemGesture, "0KrW5eMnrwY", sceSystemGestureGetTouchRecognizerInformation);
    LIB_FUNCTION(libSceSystemGesture, "3pcAvmwKCvM", sceSystemGestureInitializePrimitiveTouchRecognizer);
    LIB_FUNCTION(libSceSystemGesture, "qpo-mEOwje0", sceSystemGestureOpen);
    LIB_FUNCTION(libSceSystemGesture, "ELvBVG-LKT0", sceSystemGestureRemoveTouchRecognizer);
    LIB_FUNCTION(libSceSystemGesture, "o11J529VaAE", sceSystemGestureResetPrimitiveTouchRecognizer);
    LIB_FUNCTION(libSceSystemGesture, "oBuH3zFWYIg", sceSystemGestureResetTouchRecognizer);
    LIB_FUNCTION(libSceSystemGesture, "wPJGwI2RM2I", sceSystemGestureUpdateAllTouchRecognizer);
    LIB_FUNCTION(libSceSystemGesture, "GgFMb22sbbI", sceSystemGestureUpdatePrimitiveTouchRecognizer);
    LIB_FUNCTION(libSceSystemGesture, "j4h82CQWENo", sceSystemGestureUpdateTouchRecognizer);
    LIB_FUNCTION(libSceSystemGesture, "4WOA1eTx3V8", sceSystemGestureUpdateTouchRecognizerRectangle);
}

} // namespace Libraries::SystemGesture
