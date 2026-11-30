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
    module.AddExports(
        "libSceSystemGesture", 1, "libSceSystemGesture",
        Hle::Export::Func<&sceSystemGestureAppendTouchRecognizer, "1MMK0W-kMgA">,
        Hle::Export::Func<&sceSystemGestureClose, "j4yXIA2jJ68">,
        Hle::Export::Func<&sceSystemGestureCreateTouchRecognizer, "FWF8zkhr854">,
        Hle::Export::Func<&sceSystemGestureFinalizePrimitiveTouchRecognizer, "3QYCmMlOlCY">,
        Hle::Export::Func<&sceSystemGestureGetPrimitiveTouchEventByIndex, "KAeP0+cQPVU">,
        Hle::Export::Func<&sceSystemGestureGetPrimitiveTouchEventByPrimitiveID, "yBaQ0h9m1NM">,
        Hle::Export::Func<&sceSystemGestureGetPrimitiveTouchEvents, "L8YmemOeSNY">,
        Hle::Export::Func<&sceSystemGestureGetPrimitiveTouchEventsCount, "JhwByySf9FY">,
        Hle::Export::Func<&sceSystemGestureGetTouchEventByEventID, "lpsXm7tzeoc">,
        Hle::Export::Func<&sceSystemGestureGetTouchEventByIndex, "TSKvgSz5ChU">,
        Hle::Export::Func<&sceSystemGestureGetTouchEvents, "fLTseA7XiWY">,
        Hle::Export::Func<&sceSystemGestureGetTouchEventsCount, "h8uongcBNVs">,
        Hle::Export::Func<&sceSystemGestureGetTouchRecognizerInformation, "0KrW5eMnrwY">,
        Hle::Export::Func<&sceSystemGestureInitializePrimitiveTouchRecognizer, "3pcAvmwKCvM">,
        Hle::Export::Func<&sceSystemGestureOpen, "qpo-mEOwje0">,
        Hle::Export::Func<&sceSystemGestureRemoveTouchRecognizer, "ELvBVG-LKT0">,
        Hle::Export::Func<&sceSystemGestureResetPrimitiveTouchRecognizer, "o11J529VaAE">,
        Hle::Export::Func<&sceSystemGestureResetTouchRecognizer, "oBuH3zFWYIg">,
        Hle::Export::Func<&sceSystemGestureUpdateAllTouchRecognizer, "wPJGwI2RM2I">,
        Hle::Export::Func<&sceSystemGestureUpdatePrimitiveTouchRecognizer, "GgFMb22sbbI">,
        Hle::Export::Func<&sceSystemGestureUpdateTouchRecognizer, "j4h82CQWENo">,
        Hle::Export::Func<&sceSystemGestureUpdateTouchRecognizerRectangle, "4WOA1eTx3V8">);
}

} // namespace Libraries::SystemGesture
