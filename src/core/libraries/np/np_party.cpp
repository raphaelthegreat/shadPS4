// SPDX-FileCopyrightText: Copyright 2025-2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include "common/logging/log.h"
#include "core/libraries/error_codes.h"
#include "core/libraries/libs.h"
#include "core/libraries/np/np_error.h"
#include "core/libraries/np/np_party.h"

namespace Libraries::Np::NpParty {

s32 PS4_SYSV_ABI sceNpPartyCheckCallback() {
    LOG_ERROR(Lib_NpParty, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpPartyCreate() {
    LOG_ERROR(Lib_NpParty, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpPartyCreateA() {
    LOG_ERROR(Lib_NpParty, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpPartyGetId() {
    LOG_ERROR(Lib_NpParty, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpPartyGetMemberInfo() {
    LOG_ERROR(Lib_NpParty, "(STUBBED) called");
    return ORBIS_NP_PARTY_ERROR_NOT_IN_PARTY;
}

s32 PS4_SYSV_ABI sceNpPartyGetMemberInfoA() {
    LOG_ERROR(Lib_NpParty, "(STUBBED) called");
    return ORBIS_NP_PARTY_ERROR_NOT_IN_PARTY;
}

s32 PS4_SYSV_ABI sceNpPartyGetMembers() {
    LOG_ERROR(Lib_NpParty, "(STUBBED) called");
    return ORBIS_NP_PARTY_ERROR_NOT_IN_PARTY;
}

s32 PS4_SYSV_ABI sceNpPartyGetMembersA() {
    LOG_ERROR(Lib_NpParty, "(STUBBED) called");
    return ORBIS_NP_PARTY_ERROR_NOT_IN_PARTY;
}

s32 PS4_SYSV_ABI sceNpPartyGetMemberSessionInfo() {
    LOG_ERROR(Lib_NpParty, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpPartyGetMemberVoiceInfo() {
    LOG_ERROR(Lib_NpParty, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpPartyGetState(OrbisNpPartyState* state) {
    LOG_ERROR(Lib_NpParty, "(STUBBED) called");
    *state = OrbisNpPartyState::NotInParty;
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpPartyGetStateAsUser() {
    LOG_ERROR(Lib_NpParty, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpPartyGetStateAsUserA() {
    LOG_ERROR(Lib_NpParty, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpPartyGetVoiceChatPriority() {
    LOG_ERROR(Lib_NpParty, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpPartyInitialize() {
    LOG_ERROR(Lib_NpParty, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpPartyJoin() {
    LOG_ERROR(Lib_NpParty, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpPartyLeave() {
    LOG_ERROR(Lib_NpParty, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpPartyRegisterHandler() {
    LOG_ERROR(Lib_NpParty, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpPartyRegisterHandlerA() {
    LOG_ERROR(Lib_NpParty, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpPartyRegisterPrivateHandler() {
    LOG_ERROR(Lib_NpParty, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpPartySendBinaryMessage() {
    LOG_ERROR(Lib_NpParty, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpPartySetVoiceChatPriority() {
    LOG_ERROR(Lib_NpParty, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpPartyShowInvitationList() {
    LOG_ERROR(Lib_NpParty, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpPartyShowInvitationListA() {
    LOG_ERROR(Lib_NpParty, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpPartyTerminate() {
    LOG_ERROR(Lib_NpParty, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpPartyUnregisterPrivateHandler() {
    LOG_ERROR(Lib_NpParty, "(STUBBED) called");
    return ORBIS_OK;
}

void RegisterLib(HleModuleDefinition& module) {
    auto& libSceNpParty = module.AddLibrary("libSceNpParty", 1, "libSceNpParty");
    auto& libSceNpPartyCompat = module.AddLibrary("libSceNpPartyCompat", 1, "libSceNpParty");
    LIB_FUNCTION(libSceNpParty, "3e4k2mzLkmc", sceNpPartyCheckCallback);
    LIB_FUNCTION(libSceNpParty, "nOZRy-slBoA", sceNpPartyCreate);
    LIB_FUNCTION(libSceNpParty, "XQSUbbnpPBA", sceNpPartyCreateA);
    LIB_FUNCTION(libSceNpParty, "DRA3ay-1DFQ", sceNpPartyGetId);
    LIB_FUNCTION(libSceNpParty, "F1P+-wpxQow", sceNpPartyGetMemberInfo);
    LIB_FUNCTION(libSceNpParty, "v2RYVGrJDkM", sceNpPartyGetMemberInfoA);
    LIB_FUNCTION(libSceNpParty, "T2UOKf00ZN0", sceNpPartyGetMembers);
    LIB_FUNCTION(libSceNpParty, "TaNw7W25QJw", sceNpPartyGetMembersA);
    LIB_FUNCTION(libSceNpParty, "4gOMfNYzllw", sceNpPartyGetMemberSessionInfo);
    LIB_FUNCTION(libSceNpParty, "EKi1jx59SP4", sceNpPartyGetMemberVoiceInfo);
    LIB_FUNCTION(libSceNpParty, "aEzKdJzATZ0", sceNpPartyGetState);
    LIB_FUNCTION(libSceNpParty, "o7grRhiGHYI", sceNpPartyGetStateAsUser);
    LIB_FUNCTION(libSceNpParty, "EjyAI+QNgFw", sceNpPartyGetStateAsUserA);
    LIB_FUNCTION(libSceNpParty, "-lc6XZnQXvM", sceNpPartyGetVoiceChatPriority);
    LIB_FUNCTION(libSceNpParty, "lhYCTQmBkds", sceNpPartyInitialize);
    LIB_FUNCTION(libSceNpParty, "RXNCDw2GDEg", sceNpPartyJoin);
    LIB_FUNCTION(libSceNpParty, "J8jAi-tfJHc", sceNpPartyLeave);
    LIB_FUNCTION(libSceNpParty, "kA88gbv71ao", sceNpPartyRegisterHandler);
    LIB_FUNCTION(libSceNpParty, "+v4fVHMwFWc", sceNpPartyRegisterHandlerA);
    LIB_FUNCTION(libSceNpParty, "zo4G5WWYpKg", sceNpPartyRegisterPrivateHandler);
    LIB_FUNCTION(libSceNpParty, "U6VdUe-PNAY", sceNpPartySendBinaryMessage);
    LIB_FUNCTION(libSceNpParty, "nazKyHygHhY", sceNpPartySetVoiceChatPriority);
    LIB_FUNCTION(libSceNpParty, "-MFiL7hEnPE", sceNpPartyShowInvitationList);
    LIB_FUNCTION(libSceNpParty, "yARHEYLajs0", sceNpPartyShowInvitationListA);
    LIB_FUNCTION(libSceNpParty, "oLYkibiHqRA", sceNpPartyTerminate);
    LIB_FUNCTION(libSceNpParty, "zQ7gIvt11Pc", sceNpPartyUnregisterPrivateHandler);
    LIB_FUNCTION(libSceNpPartyCompat, "nOZRy-slBoA", sceNpPartyCreate);
    LIB_FUNCTION(libSceNpPartyCompat, "F1P+-wpxQow", sceNpPartyGetMemberInfo);
    LIB_FUNCTION(libSceNpPartyCompat, "T2UOKf00ZN0", sceNpPartyGetMembers);
    LIB_FUNCTION(libSceNpPartyCompat, "o7grRhiGHYI", sceNpPartyGetStateAsUser);
    LIB_FUNCTION(libSceNpPartyCompat, "kA88gbv71ao", sceNpPartyRegisterHandler);
    LIB_FUNCTION(libSceNpPartyCompat, "-MFiL7hEnPE", sceNpPartyShowInvitationList);
};

} // namespace Libraries::Np::NpParty