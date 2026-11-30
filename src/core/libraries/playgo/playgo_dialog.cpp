// SPDX-FileCopyrightText: Copyright 2024 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include "common/assert.h"
#include "common/logging/log.h"
#include "core/libraries/libs.h"
#include "core/libraries/playgo/playgo_dialog.h"
#include "core/libraries/system/commondialog.h"

namespace Libraries::PlayGo::Dialog {

using CommonDialog::Error;
using CommonDialog::Result;
using CommonDialog::Status;

Error PS4_SYSV_ABI scePlayGoDialogClose() {
    LOG_ERROR(Lib_PlayGoDialog, "(DUMMY) called");
    return Error::OK;
}

Error PS4_SYSV_ABI scePlayGoDialogGetResult(OrbisPlayGoDialogResult* result) {
    LOG_ERROR(Lib_PlayGoDialog, "(DUMMY) called");
    if (result == nullptr) {
        return Error::ARG_NULL;
    }
    // Result value 3 allows games to proceed.
    result->result = static_cast<Result>(3);
    return Error::OK;
}

Status PS4_SYSV_ABI scePlayGoDialogGetStatus() {
    LOG_ERROR(Lib_PlayGoDialog, "(DUMMY) called");
    return Status::NONE;
}

Error PS4_SYSV_ABI scePlayGoDialogInitialize() {
    LOG_ERROR(Lib_PlayGoDialog, "(DUMMY) called");
    return Error::OK;
}

Error PS4_SYSV_ABI scePlayGoDialogOpen(const OrbisPlayGoDialogParam* param) {
    LOG_ERROR(Lib_PlayGoDialog, "(DUMMY) called");
    if (param == nullptr) {
        return Error::ARG_NULL;
    }
    ASSERT(param->size == sizeof(OrbisPlayGoDialogParam));
    ASSERT(param->baseParam.size == sizeof(CommonDialog::BaseParam));
    return Error::OK;
}

Error PS4_SYSV_ABI scePlayGoDialogTerminate() {
    LOG_ERROR(Lib_PlayGoDialog, "(DUMMY) called");
    return Error::OK;
}

Status PS4_SYSV_ABI scePlayGoDialogUpdateStatus() {
    LOG_ERROR(Lib_PlayGoDialog, "(DUMMY) called");
    return Status::NONE;
}

void RegisterLib(HleModuleDefinition& module) {
    module.AddExports("libScePlayGoDialog", 1, "libScePlayGoDialog",
                      Hle::Export::Func<&scePlayGoDialogClose, "fbigNQiZpm0">,
                      Hle::Export::Func<&scePlayGoDialogGetResult, "wx9TDplJKB4">,
                      Hle::Export::Func<&scePlayGoDialogGetStatus, "NOAMxY2EGS0">,
                      Hle::Export::Func<&scePlayGoDialogInitialize, "fECamTJKpsM">,
                      Hle::Export::Func<&scePlayGoDialogOpen, "kHd72ukqbxw">,
                      Hle::Export::Func<&scePlayGoDialogTerminate, "okgIGdr5Iz0">,
                      Hle::Export::Func<&scePlayGoDialogUpdateStatus, "Yb60K7BST48">);
};

} // namespace Libraries::PlayGo::Dialog
