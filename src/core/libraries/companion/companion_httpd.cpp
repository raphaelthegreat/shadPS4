// SPDX-FileCopyrightText: Copyright 2024-2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include "common/logging/log.h"
#include "companion_error.h"
#include "core/libraries/companion/companion_httpd.h"
#include "core/libraries/error_codes.h"
#include "core/libraries/libs.h"

namespace Libraries::CompanionHttpd {

s32 PS4_SYSV_ABI sceCompanionHttpdAddHeader(const char* key, const char* value,
                                            OrbisCompanionHttpdResponse* response) {
    LOG_ERROR(Lib_CompanionHttpd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI
sceCompanionHttpdGet2ndScreenStatus(Libraries::UserService::OrbisUserServiceUserId userId) {
    LOG_ERROR(Lib_CompanionHttpd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceCompanionHttpdGetEvent(OrbisCompanionHttpdEvent* pEvent) {
    pEvent->event = ORBIS_COMPANION_HTTPD_EVENT_DISCONNECT; // disconnected
    LOG_DEBUG(Lib_CompanionHttpd, "device disconnected");
    return ORBIS_COMPANION_HTTPD_ERROR_NO_EVENT; // No events to obtain
}

s32 PS4_SYSV_ABI
sceCompanionHttpdGetUserId(u32 addr, Libraries::UserService::OrbisUserServiceUserId* userId) {
    LOG_ERROR(Lib_CompanionHttpd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceCompanionHttpdInitialize() {
    LOG_ERROR(Lib_CompanionHttpd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceCompanionHttpdInitialize2() {
    LOG_ERROR(Lib_CompanionHttpd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceCompanionHttpdOptParamInitialize() {
    LOG_ERROR(Lib_CompanionHttpd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceCompanionHttpdRegisterRequestBodyReceptionCallback(
    OrbisCompanionHttpdRequestBodyReceptionCallback function, void* param) {
    LOG_ERROR(Lib_CompanionHttpd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI
sceCompanionHttpdRegisterRequestCallback(OrbisCompanionHttpdRequestCallback function, void* param) {
    LOG_ERROR(Lib_CompanionHttpd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceCompanionHttpdRegisterRequestCallback2(
    OrbisCompanionHttpdRequestCallback function, void* param) {
    LOG_ERROR(Lib_CompanionHttpd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceCompanionHttpdSetBody(const char* body, u64 bodySize,
                                          OrbisCompanionHttpdResponse* response) {
    LOG_ERROR(Lib_CompanionHttpd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceCompanionHttpdSetStatus(s32 status, OrbisCompanionHttpdResponse* response) {
    LOG_ERROR(Lib_CompanionHttpd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceCompanionHttpdStart() {
    LOG_ERROR(Lib_CompanionHttpd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceCompanionHttpdStop() {
    LOG_ERROR(Lib_CompanionHttpd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceCompanionHttpdTerminate() {
    LOG_ERROR(Lib_CompanionHttpd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceCompanionHttpdUnregisterRequestBodyReceptionCallback() {
    LOG_ERROR(Lib_CompanionHttpd, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceCompanionHttpdUnregisterRequestCallback() {
    LOG_ERROR(Lib_CompanionHttpd, "(STUBBED) called");
    return ORBIS_OK;
}

void RegisterLib(HleModuleDefinition& module) {
    module.AddExports(
        "libSceCompanionHttpd", 1, "libSceCompanionHttpd",
        Hle::Export::Func<&sceCompanionHttpdAddHeader, "8pWltDG7h6A">,
        Hle::Export::Func<&sceCompanionHttpdGet2ndScreenStatus, "B-QBMeFdNgY">,
        Hle::Export::Func<&sceCompanionHttpdGetEvent, "Vku4big+IYM">,
        Hle::Export::Func<&sceCompanionHttpdGetUserId, "0SySxcuVNG0">,
        Hle::Export::Func<&sceCompanionHttpdInitialize, "ykNpWs3ktLY">,
        Hle::Export::Func<&sceCompanionHttpdInitialize2, "OA6FbORefbo">,
        Hle::Export::Func<&sceCompanionHttpdOptParamInitialize, "r-2-a0c7Kfc">,
        Hle::Export::Func<&sceCompanionHttpdRegisterRequestBodyReceptionCallback, "fHNmij7kAUM">,
        Hle::Export::Func<&sceCompanionHttpdRegisterRequestCallback, "OaWw+IVEdbI">,
        Hle::Export::Func<&sceCompanionHttpdRegisterRequestCallback2, "-0c9TCTwnGs">,
        Hle::Export::Func<&sceCompanionHttpdSetBody, "h3OvVxzX4qM">,
        Hle::Export::Func<&sceCompanionHttpdSetStatus, "w7oz0AWHpT4">,
        Hle::Export::Func<&sceCompanionHttpdStart, "k7F0FcDM-Xc">,
        Hle::Export::Func<&sceCompanionHttpdStop, "0SCgzfVQHpo">,
        Hle::Export::Func<&sceCompanionHttpdTerminate, "+-du9tWgE9s">,
        Hle::Export::Func<&sceCompanionHttpdUnregisterRequestBodyReceptionCallback, "ZSHiUfYK+QI">,
        Hle::Export::Func<&sceCompanionHttpdUnregisterRequestCallback, "xweOi2QT-BE">);
};

} // namespace Libraries::CompanionHttpd