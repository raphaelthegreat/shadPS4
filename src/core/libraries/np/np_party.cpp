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
    module.AddExports("libSceNpParty", 1, "libSceNpParty",
                      Hle::Export::Func<&sceNpPartyCheckCallback, "3e4k2mzLkmc">,
                      Hle::Export::Func<&sceNpPartyCreate, "nOZRy-slBoA">,
                      Hle::Export::Func<&sceNpPartyCreateA, "XQSUbbnpPBA">,
                      Hle::Export::Func<&sceNpPartyGetId, "DRA3ay-1DFQ">,
                      Hle::Export::Func<&sceNpPartyGetMemberInfo, "F1P+-wpxQow">,
                      Hle::Export::Func<&sceNpPartyGetMemberInfoA, "v2RYVGrJDkM">,
                      Hle::Export::Func<&sceNpPartyGetMembers, "T2UOKf00ZN0">,
                      Hle::Export::Func<&sceNpPartyGetMembersA, "TaNw7W25QJw">,
                      Hle::Export::Func<&sceNpPartyGetMemberSessionInfo, "4gOMfNYzllw">,
                      Hle::Export::Func<&sceNpPartyGetMemberVoiceInfo, "EKi1jx59SP4">,
                      Hle::Export::Func<&sceNpPartyGetState, "aEzKdJzATZ0">,
                      Hle::Export::Func<&sceNpPartyGetStateAsUser, "o7grRhiGHYI">,
                      Hle::Export::Func<&sceNpPartyGetStateAsUserA, "EjyAI+QNgFw">,
                      Hle::Export::Func<&sceNpPartyGetVoiceChatPriority, "-lc6XZnQXvM">,
                      Hle::Export::Func<&sceNpPartyInitialize, "lhYCTQmBkds">,
                      Hle::Export::Func<&sceNpPartyJoin, "RXNCDw2GDEg">,
                      Hle::Export::Func<&sceNpPartyLeave, "J8jAi-tfJHc">,
                      Hle::Export::Func<&sceNpPartyRegisterHandler, "kA88gbv71ao">,
                      Hle::Export::Func<&sceNpPartyRegisterHandlerA, "+v4fVHMwFWc">,
                      Hle::Export::Func<&sceNpPartyRegisterPrivateHandler, "zo4G5WWYpKg">,
                      Hle::Export::Func<&sceNpPartySendBinaryMessage, "U6VdUe-PNAY">,
                      Hle::Export::Func<&sceNpPartySetVoiceChatPriority, "nazKyHygHhY">,
                      Hle::Export::Func<&sceNpPartyShowInvitationList, "-MFiL7hEnPE">,
                      Hle::Export::Func<&sceNpPartyShowInvitationListA, "yARHEYLajs0">,
                      Hle::Export::Func<&sceNpPartyTerminate, "oLYkibiHqRA">,
                      Hle::Export::Func<&sceNpPartyUnregisterPrivateHandler, "zQ7gIvt11Pc">);

    module.AddExports("libSceNpPartyCompat", 1, "libSceNpParty",
                      Hle::Export::Func<&sceNpPartyCreate, "nOZRy-slBoA">,
                      Hle::Export::Func<&sceNpPartyGetMemberInfo, "F1P+-wpxQow">,
                      Hle::Export::Func<&sceNpPartyGetMembers, "T2UOKf00ZN0">,
                      Hle::Export::Func<&sceNpPartyGetStateAsUser, "o7grRhiGHYI">,
                      Hle::Export::Func<&sceNpPartyRegisterHandler, "kA88gbv71ao">,
                      Hle::Export::Func<&sceNpPartyShowInvitationList, "-MFiL7hEnPE">);
};

} // namespace Libraries::Np::NpParty