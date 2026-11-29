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
    auto& libSceCompanionHttpd = module.AddLibrary("libSceCompanionHttpd", 1, "libSceCompanionHttpd");
    LIB_FUNCTION(libSceCompanionHttpd, "8pWltDG7h6A", sceCompanionHttpdAddHeader);
    LIB_FUNCTION(libSceCompanionHttpd, "B-QBMeFdNgY", sceCompanionHttpdGet2ndScreenStatus);
    LIB_FUNCTION(libSceCompanionHttpd, "Vku4big+IYM", sceCompanionHttpdGetEvent);
    LIB_FUNCTION(libSceCompanionHttpd, "0SySxcuVNG0", sceCompanionHttpdGetUserId);
    LIB_FUNCTION(libSceCompanionHttpd, "ykNpWs3ktLY", sceCompanionHttpdInitialize);
    LIB_FUNCTION(libSceCompanionHttpd, "OA6FbORefbo", sceCompanionHttpdInitialize2);
    LIB_FUNCTION(libSceCompanionHttpd, "r-2-a0c7Kfc", sceCompanionHttpdOptParamInitialize);
    LIB_FUNCTION(libSceCompanionHttpd, "fHNmij7kAUM", sceCompanionHttpdRegisterRequestBodyReceptionCallback);
    LIB_FUNCTION(libSceCompanionHttpd, "OaWw+IVEdbI", sceCompanionHttpdRegisterRequestCallback);
    LIB_FUNCTION(libSceCompanionHttpd, "-0c9TCTwnGs", sceCompanionHttpdRegisterRequestCallback2);
    LIB_FUNCTION(libSceCompanionHttpd, "h3OvVxzX4qM", sceCompanionHttpdSetBody);
    LIB_FUNCTION(libSceCompanionHttpd, "w7oz0AWHpT4", sceCompanionHttpdSetStatus);
    LIB_FUNCTION(libSceCompanionHttpd, "k7F0FcDM-Xc", sceCompanionHttpdStart);
    LIB_FUNCTION(libSceCompanionHttpd, "0SCgzfVQHpo", sceCompanionHttpdStop);
    LIB_FUNCTION(libSceCompanionHttpd, "+-du9tWgE9s", sceCompanionHttpdTerminate);
    LIB_FUNCTION(libSceCompanionHttpd, "ZSHiUfYK+QI", sceCompanionHttpdUnregisterRequestBodyReceptionCallback);
    LIB_FUNCTION(libSceCompanionHttpd, "xweOi2QT-BE", sceCompanionHttpdUnregisterRequestCallback);
};

} // namespace Libraries::CompanionHttpd