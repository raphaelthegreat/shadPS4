// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include <chrono>
#include <cstdint>
#include <cstring>
#include <memory>
#include <fmt/format.h>
#include "common/elf_info.h"
#include "common/logging/log.h"
#include "core/emulator_settings.h"
#include "core/libraries/error_codes.h"
#include "core/libraries/libs.h"
#include "core/libraries/net/net.h"
#include "core/libraries/np/np_handler/np_handler.h"
#include "core/libraries/np/np_manager.h"
#include "core/libraries/np/np_matching2/np_matching2.h"
#include "core/libraries/np/np_matching2/np_matching2_internal.h"
#include "core/libraries/np/np_matching2/np_matching2_mm.h"
#include "core/libraries/np/np_matching2/np_matching2_signaling.h"
#include "core/libraries/np/np_types.h"
#include "core/libraries/np/signaling_handler.h"
#include "core/libraries/system/userservice.h"

namespace Libraries::Np::NpMatching2 {

int PS4_SYSV_ABI sceNpMatching2CreateContext(const OrbisNpMatching2CreateContextParameter* param,
                                             OrbisNpMatching2ContextId* ctxId) {
    LOG_INFO(Lib_NpMatching2, "called, npId = {}, serviceLabel = {}, size = {}",
             param->npId->handle.data, param->serviceLabel, param->size);

    if (!IsInitialized()) {
        LOG_ERROR(Lib_NpMatching2, "not initialized");
        return ORBIS_NP_MATCHING2_ERROR_NOT_INITIALIZED;
    }
    if (!param || param->size != 0x28 || !ctxId) {
        LOG_ERROR(Lib_NpMatching2, "param null, invalid size, or ctxId null");
        return ORBIS_NP_MATCHING2_ERROR_INVALID_ARGUMENT;
    }

    const int rc = NpHandler::GetInstance().GetMatching2ContextManager().CreateContext(
        param->npId, param->serviceLabel, ctxId);
    if (rc == ORBIS_OK) {
        SignalingHandler::AddContextRef();
    }
    return rc;
}

int PS4_SYSV_ABI sceNpMatching2CreateContextA(const OrbisNpMatching2CreateContextParameterA* param,
                                              OrbisNpMatching2ContextId* ctxId) {
    LOG_INFO(Lib_NpMatching2, "called, userId = {}, serviceLabel = {}, size = {}", param->userId,
             param->serviceLabel, param->size);

    if (!IsInitialized()) {
        LOG_ERROR(Lib_NpMatching2, "not initialized");
        return ORBIS_NP_MATCHING2_ERROR_NOT_INITIALIZED;
    }
    if (!param || param->size != 0x10 || !ctxId) {
        LOG_ERROR(Lib_NpMatching2, "param null, invalid size, or ctxId null");
        return ORBIS_NP_MATCHING2_ERROR_INVALID_ARGUMENT;
    }

    const Libraries::Np::OrbisNpId np_id =
        Libraries::Np::NpHandler::GetInstance().GetNpId(param->userId);

    const int rc = NpHandler::GetInstance().GetMatching2ContextManager().CreateContext(
        &np_id, param->serviceLabel, ctxId, true);
    if (rc == ORBIS_OK) {
        SignalingHandler::AddContextRef();
    }
    return rc;
}

int PS4_SYSV_ABI sceNpMatching2CreateJoinRoom(OrbisNpMatching2ContextId ctxId,
                                              OrbisNpMatching2CreateJoinRoomRequest* request,
                                              OrbisNpMatching2RequestOptParam* requestOpt,
                                              OrbisNpMatching2RequestId* requestId) {
    LOG_INFO(Lib_NpMatching2, "called, ctxId = {}", ctxId);
    if (!IsInitialized()) {
        LOG_ERROR(Lib_NpMatching2, "not initialized");
        return ORBIS_NP_MATCHING2_ERROR_NOT_INITIALIZED;
    }
    if (!request || !requestId) {
        LOG_ERROR(Lib_NpMatching2, "request or requestId null");
        return ORBIS_NP_MATCHING2_ERROR_INVALID_ARGUMENT;
    }
    auto ctx = NpHandler::GetInstance().GetMatching2ContextManager().Get(ctxId);
    if (!ctx) {
        LOG_ERROR(Lib_NpMatching2, "invalid context id");
        return ORBIS_NP_MATCHING2_ERROR_INVALID_CONTEXT_ID;
    }

    StoreRequestCallback(ctx, requestOpt);
    const OrbisNpMatching2RequestId reqId = AllocRequestId();
    *requestId = reqId;
    const DispatchHold dispatch_hold;
    MmCreateJoinRoom(ctxId, reqId, *request);
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNpMatching2JoinRoom(OrbisNpMatching2ContextId ctxId,
                                        OrbisNpMatching2JoinRoomRequest* request,
                                        OrbisNpMatching2RequestOptParam* requestOpt,
                                        OrbisNpMatching2RequestId* requestId) {
    LOG_INFO(Lib_NpMatching2, "called, ctxId = {}", ctxId);
    if (!IsInitialized()) {
        LOG_ERROR(Lib_NpMatching2, "not initialized");
        return ORBIS_NP_MATCHING2_ERROR_NOT_INITIALIZED;
    }
    if (!request || !requestId) {
        LOG_ERROR(Lib_NpMatching2, "request or requestId null");
        return ORBIS_NP_MATCHING2_ERROR_INVALID_ARGUMENT;
    }
    auto ctx = NpHandler::GetInstance().GetMatching2ContextManager().Get(ctxId);
    if (!ctx) {
        LOG_ERROR(Lib_NpMatching2, "invalid context id");
        return ORBIS_NP_MATCHING2_ERROR_INVALID_CONTEXT_ID;
    }

    StoreRequestCallback(ctx, requestOpt);
    const OrbisNpMatching2RequestId reqId = AllocRequestId();
    *requestId = reqId;
    const DispatchHold dispatch_hold;
    MmJoinRoom(ctxId, reqId, *request);
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNpMatching2CreateJoinRoomA(OrbisNpMatching2ContextId ctxId,
                                               OrbisNpMatching2CreateJoinRoomRequestA* request,
                                               OrbisNpMatching2RequestOptParam* requestOpt,
                                               OrbisNpMatching2RequestId* requestId) {
    LOG_INFO(Lib_NpMatching2, "called, ctxId = {}, requestOpt = {}", ctxId, fmt::ptr(requestOpt));

    if (!IsInitialized()) {
        LOG_ERROR(Lib_NpMatching2, "not initialized");
        return ORBIS_NP_MATCHING2_ERROR_NOT_INITIALIZED;
    }
    if (!request || !requestId) {
        LOG_ERROR(Lib_NpMatching2, "request or requestId null");
        return ORBIS_NP_MATCHING2_ERROR_INVALID_ARGUMENT;
    }

    auto ctx = NpHandler::GetInstance().GetMatching2ContextManager().Get(ctxId);
    if (!ctx) {
        LOG_ERROR(Lib_NpMatching2, "invalid context id");
        return ORBIS_NP_MATCHING2_ERROR_INVALID_CONTEXT_ID;
    }

    StoreRequestCallback(ctx, requestOpt);
    const OrbisNpMatching2RequestId reqId = AllocRequestId();
    *requestId = reqId;
    const DispatchHold dispatch_hold;
    MmCreateJoinRoomA(ctxId, reqId, *request);
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNpMatching2RegisterContextCallback(OrbisNpMatching2ContextCallback callback,
                                                       void* userdata) {
    LOG_INFO(Lib_NpMatching2, "called, userdata = {}", userdata);

    if (!IsInitialized()) {
        LOG_ERROR(Lib_NpMatching2, "not initialized");
        return ORBIS_NP_MATCHING2_ERROR_NOT_INITIALIZED;
    }

    NpHandler::GetInstance().GetMatching2ContextManager().ApplyContextCallback(callback, userdata);
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNpMatching2RegisterLobbyEventCallback(
    OrbisNpMatching2ContextId ctxId, OrbisNpMatching2LobbyEventCallback callback, void* userdata) {
    LOG_INFO(Lib_NpMatching2, "called, ctxId = {}, userdata = {}", ctxId, userdata);

    if (!IsInitialized()) {
        LOG_ERROR(Lib_NpMatching2, "not initialized");
        return ORBIS_NP_MATCHING2_ERROR_NOT_INITIALIZED;
    }
    auto ctx = NpHandler::GetInstance().GetMatching2ContextManager().Get(ctxId);
    if (!ctx) {
        LOG_ERROR(Lib_NpMatching2, "invalid context id");
        return ORBIS_NP_MATCHING2_ERROR_INVALID_CONTEXT_ID;
    }

    ctx->lobby_event_callback = callback;
    ctx->lobby_event_callback_arg = userdata;
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNpMatching2RegisterRoomEventCallback(OrbisNpMatching2ContextId ctxId,
                                                         OrbisNpMatching2RoomEventCallback callback,
                                                         void* userdata) {
    LOG_INFO(Lib_NpMatching2, "called, ctxId = {}, userdata = {}", ctxId, userdata);

    if (!IsInitialized()) {
        LOG_ERROR(Lib_NpMatching2, "not initialized");
        return ORBIS_NP_MATCHING2_ERROR_NOT_INITIALIZED;
    }
    auto ctx = NpHandler::GetInstance().GetMatching2ContextManager().Get(ctxId);
    if (!ctx) {
        LOG_ERROR(Lib_NpMatching2, "invalid context id");
        return ORBIS_NP_MATCHING2_ERROR_INVALID_CONTEXT_ID;
    }

    ctx->room_event_callback = callback;
    ctx->room_event_callback_arg = userdata;
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNpMatching2RegisterSignalingCallback(OrbisNpMatching2ContextId ctxId,
                                                         OrbisNpMatching2SignalingCallback callback,
                                                         void* userdata) {
    LOG_INFO(Lib_NpMatching2, "called, ctxId = {}, userdata = {}", ctxId, userdata);

    if (!IsInitialized()) {
        LOG_ERROR(Lib_NpMatching2, "not initialized");
        return ORBIS_NP_MATCHING2_ERROR_NOT_INITIALIZED;
    }
    auto ctx = NpHandler::GetInstance().GetMatching2ContextManager().Get(ctxId);
    if (!ctx) {
        LOG_ERROR(Lib_NpMatching2, "invalid context id");
        return ORBIS_NP_MATCHING2_ERROR_INVALID_CONTEXT_ID;
    }

    ctx->signaling_callback = callback;
    ctx->signaling_callback_arg = userdata;
    SignalingHandler::StartMatching2(*ctx);
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNpMatching2ContextStart(OrbisNpMatching2ContextId ctxId, u64 timeout) {
    LOG_INFO(Lib_NpMatching2, "called, ctxId = {}, timeout = {}", ctxId, timeout);

    if (!IsInitialized()) {
        LOG_ERROR(Lib_NpMatching2, "not initialized");
        return ORBIS_NP_MATCHING2_ERROR_NOT_INITIALIZED;
    }
    if (!EmulatorSettings.IsConnectedToNetwork() || !EmulatorSettings.IsShadNetEnabled()) {
        // error confirmed with a real console disconnected from the internet
        constexpr int ORBIS_NET_ERROR_RESOLVER_ETIMEDOUT = 0x804101e2;
        LOG_ERROR(Lib_NpMatching2, "not connected to network");
        return ORBIS_NET_ERROR_RESOLVER_ETIMEDOUT;
    }

    const s32 rc = NpHandler::GetInstance().GetMatching2ContextManager().Start(ctxId);
    if (rc != ORBIS_OK) {
        return rc;
    }

    const DispatchHold dispatch_hold;
    MmContextStart(ctxId);
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNpMatching2ContextStop(OrbisNpMatching2ContextId ctxId) {
    LOG_INFO(Lib_NpMatching2, "called, ctxId = {}", ctxId);

    if (!IsInitialized()) {
        LOG_ERROR(Lib_NpMatching2, "not initialized");
        return ORBIS_NP_MATCHING2_ERROR_NOT_INITIALIZED;
    }

    const s32 rc = NpHandler::GetInstance().GetMatching2ContextManager().Stop(ctxId);
    if (rc != ORBIS_OK) {
        return rc;
    }
    auto ctx = NpHandler::GetInstance().GetMatching2ContextManager().Get(ctxId);
    if (ctx && ctx->signaling_callback) {
        SignalingHandler::StopMatching2(*ctx,
                                        ORBIS_NP_MATCHING2_SIGNALING_ERROR_TERMINATED_BY_MYSELF);
    }

    const DispatchHold dispatch_hold;
    const s32 submit_rc = MmContextStop(ctxId);
    if (submit_rc != ORBIS_OK) {
        NpHandler::GetInstance().GetMatching2ContextManager().CompleteStop(ctxId, ctx);
        return submit_rc;
    }
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNpMatching2Initialize(OrbisNpMatching2InitializeParameter* param) {
    LOG_INFO(Lib_NpMatching2, "called");

    if (IsInitialized()) {
        LOG_ERROR(Lib_NpMatching2, "already initialized");
        return ORBIS_NP_MATCHING2_ERROR_ALREADY_INITIALIZED;
    }

    if (!param || (param->size != 0x30 && param->size != 0x28)) {
        LOG_ERROR(Lib_NpMatching2, "param null or invalid size");
        return ORBIS_NP_MATCHING2_ERROR_INVALID_ARGUMENT;
    }

    LOG_INFO(Lib_NpMatching2, "poolSize={:#x} stackSize={:#x} priority={} size={:#x}",
             param->poolSize, param->stackSize, param->priority, param->size);
    if (param->size == 0x30) {
        LOG_INFO(Lib_NpMatching2, "sslPoolSize={:#x}", param->sslPoolSize);
    }

    InitEventDispatcher();

    SetInitialized(true);

    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNpMatching2Terminate() {
    LOG_INFO(Lib_NpMatching2, "called");

    if (!IsInitialized()) {
        LOG_ERROR(Lib_NpMatching2, "not initialized");
        return ORBIS_NP_MATCHING2_ERROR_NOT_INITIALIZED;
    }

    SetInitialized(false);

    TermEventDispatcher();
    NpHandler::GetInstance().GetMatching2ContextManager().Reset();
    {
        auto& state = NpHandler::GetInstance().GetMatching2State();
        std::lock_guard lock(state.mutex);
        state.next_request_id = 1;
    }
    SignalingHandler::ReleaseContextRef();

    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNpMatching2SetDefaultRequestOptParam(
    OrbisNpMatching2ContextId ctxId, OrbisNpMatching2RequestOptParam* requestOpt) {
    LOG_INFO(Lib_NpMatching2, "called, ctxId = {}", ctxId);

    if (!IsInitialized()) {
        LOG_ERROR(Lib_NpMatching2, "not initialized");
        return ORBIS_NP_MATCHING2_ERROR_NOT_INITIALIZED;
    }
    if (!requestOpt) {
        LOG_ERROR(Lib_NpMatching2, "requestOpt null");
        return ORBIS_NP_MATCHING2_ERROR_INVALID_ARGUMENT;
    }
    auto ctx = NpHandler::GetInstance().GetMatching2ContextManager().Get(ctxId);
    if (!ctx) {
        LOG_ERROR(Lib_NpMatching2, "invalid context id");
        return ORBIS_NP_MATCHING2_ERROR_INVALID_CONTEXT_ID;
    }

    LOG_INFO(Lib_NpMatching2, "ctx={} opt={} callback={:#x} arg={} timeout={} appId={}", ctxId,
             fmt::ptr(requestOpt), reinterpret_cast<std::uintptr_t>(requestOpt->callback),
             fmt::ptr(requestOpt->arg), requestOpt->timeout, requestOpt->appId);

    ctx->default_request_callback = requestOpt->callback;
    ctx->default_request_callback_arg = requestOpt->arg;

    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNpMatching2GetServerId(OrbisNpMatching2ContextId ctxId,
                                           OrbisNpMatching2ServerId* serverId) {
    LOG_INFO(Lib_NpMatching2, "called, ctxId = {}", ctxId);

    if (!IsInitialized()) {
        LOG_ERROR(Lib_NpMatching2, "not initialized");
        return ORBIS_NP_MATCHING2_ERROR_NOT_INITIALIZED;
    }
    if (!serverId) {
        LOG_ERROR(Lib_NpMatching2, "serverId null");
        return ORBIS_NP_MATCHING2_ERROR_INVALID_ARGUMENT;
    }
    auto ctx = NpHandler::GetInstance().GetMatching2ContextManager().Get(ctxId);
    if (!ctx) {
        LOG_ERROR(Lib_NpMatching2, "invalid context id");
        return ORBIS_NP_MATCHING2_ERROR_INVALID_CONTEXT_ID;
    }

    *serverId = 1;

    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNpMatching2GetWorldInfoList(OrbisNpMatching2ContextId ctxId,
                                                OrbisNpMatching2GetWorldInfoListRequest* request,
                                                OrbisNpMatching2RequestOptParam* requestOpt,
                                                OrbisNpMatching2RequestId* requestId) {
    LOG_INFO(Lib_NpMatching2, "called, ctxId = {}, request.serverId = {}, requestOpt = {}", ctxId,
             request ? request->serverId : 0xFFFF, fmt::ptr(requestOpt));

    if (!IsInitialized()) {
        LOG_ERROR(Lib_NpMatching2, "not initialized");
        return ORBIS_NP_MATCHING2_ERROR_NOT_INITIALIZED;
    }
    if (!request || !requestId) {
        LOG_ERROR(Lib_NpMatching2, "request or requestId null");
        return ORBIS_NP_MATCHING2_ERROR_INVALID_ARGUMENT;
    }

    auto ctx = NpHandler::GetInstance().GetMatching2ContextManager().Get(ctxId);
    if (!ctx) {
        LOG_ERROR(Lib_NpMatching2, "invalid context id");
        return ORBIS_NP_MATCHING2_ERROR_INVALID_CONTEXT_ID;
    }

    StoreRequestCallback(ctx, requestOpt);
    const OrbisNpMatching2RequestId reqId = AllocRequestId();
    *requestId = reqId;
    const DispatchHold dispatch_hold;
    MmGetWorldInfoList(ctxId, reqId, *request);
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNpMatching2LeaveRoom(OrbisNpMatching2ContextId ctxId,
                                         OrbisNpMatching2LeaveRoomRequest* request,
                                         OrbisNpMatching2RequestOptParam* requestOpt,
                                         OrbisNpMatching2RequestId* requestId) {
    LOG_INFO(Lib_NpMatching2, "called, ctxId = {}, requestOpt = {}", ctxId, fmt::ptr(requestOpt));

    if (!IsInitialized()) {
        LOG_ERROR(Lib_NpMatching2, "not initialized");
        return ORBIS_NP_MATCHING2_ERROR_NOT_INITIALIZED;
    }
    if (!request || !requestId) {
        LOG_ERROR(Lib_NpMatching2, "request or requestId null");
        return ORBIS_NP_MATCHING2_ERROR_INVALID_ARGUMENT;
    }
    auto ctx = NpHandler::GetInstance().GetMatching2ContextManager().Get(ctxId);
    if (!ctx) {
        LOG_ERROR(Lib_NpMatching2, "invalid context id");
        return ORBIS_NP_MATCHING2_ERROR_INVALID_CONTEXT_ID;
    }

    StoreRequestCallback(ctx, requestOpt);
    const OrbisNpMatching2RequestId reqId = AllocRequestId();
    *requestId = reqId;
    const DispatchHold dispatch_hold;
    MmLeaveRoom(ctxId, reqId, *request);
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNpMatching2SearchRoom(OrbisNpMatching2ContextId ctxId,
                                          OrbisNpMatching2SearchRoomRequest* request,
                                          OrbisNpMatching2RequestOptParam* requestOpt,
                                          OrbisNpMatching2RequestId* requestId) {
    LOG_INFO(Lib_NpMatching2, "called, ctxId = {}, requestOpt = {}", ctxId, fmt::ptr(requestOpt));

    if (!IsInitialized()) {
        LOG_ERROR(Lib_NpMatching2, "not initialized");
        return ORBIS_NP_MATCHING2_ERROR_NOT_INITIALIZED;
    }
    if (!request || !requestId) {
        LOG_ERROR(Lib_NpMatching2, "request or requestId null");
        return ORBIS_NP_MATCHING2_ERROR_INVALID_ARGUMENT;
    }

    auto ctx = NpHandler::GetInstance().GetMatching2ContextManager().Get(ctxId);
    if (!ctx) {
        LOG_ERROR(Lib_NpMatching2, "invalid context id");
        return ORBIS_NP_MATCHING2_ERROR_INVALID_CONTEXT_ID;
    }

    StoreRequestCallback(ctx, requestOpt);
    const OrbisNpMatching2RequestId reqId = AllocRequestId();
    *requestId = reqId;
    const DispatchHold dispatch_hold;
    MmSearchRoom(ctxId, reqId, *request, ctx->a_variant);
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNpMatching2SetUserInfo(OrbisNpMatching2ContextId ctxId,
                                           OrbisNpMatching2SetUserInfoRequest* request,
                                           OrbisNpMatching2RequestOptParam* requestOpt,
                                           OrbisNpMatching2RequestId* requestId) {
    LOG_INFO(Lib_NpMatching2, "called, ctxId = {}, requestOpt = {}", ctxId, fmt::ptr(requestOpt));

    if (!IsInitialized()) {
        LOG_ERROR(Lib_NpMatching2, "not initialized");
        return ORBIS_NP_MATCHING2_ERROR_NOT_INITIALIZED;
    }
    if (!request || !requestId) {
        LOG_ERROR(Lib_NpMatching2, "request or requestId null");
        return ORBIS_NP_MATCHING2_ERROR_INVALID_ARGUMENT;
    }

    auto ctx = NpHandler::GetInstance().GetMatching2ContextManager().Get(ctxId);
    if (!ctx) {
        LOG_ERROR(Lib_NpMatching2, "invalid context id");
        return ORBIS_NP_MATCHING2_ERROR_INVALID_CONTEXT_ID;
    }

    StoreRequestCallback(ctx, requestOpt);
    const OrbisNpMatching2RequestId reqId = AllocRequestId();
    *requestId = reqId;
    const DispatchHold dispatch_hold;
    MmSetUserInfo(ctxId, reqId, *request);
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNpMatching2SendRoomMessage(OrbisNpMatching2ContextId ctxId, void* request,
                                               OrbisNpMatching2RequestOptParam* requestOpt,
                                               OrbisNpMatching2RequestId* requestId) {
    LOG_INFO(Lib_NpMatching2, "called, ctxId = {}, requestOpt = {}", ctxId, fmt::ptr(requestOpt));

    if (!IsInitialized()) {
        LOG_ERROR(Lib_NpMatching2, "not initialized");
        return ORBIS_NP_MATCHING2_ERROR_NOT_INITIALIZED;
    }
    if (!request || !requestId) {
        LOG_ERROR(Lib_NpMatching2, "request or requestId null");
        return ORBIS_NP_MATCHING2_ERROR_INVALID_ARGUMENT;
    }

    auto ctx = NpHandler::GetInstance().GetMatching2ContextManager().Get(ctxId);
    if (!ctx) {
        LOG_ERROR(Lib_NpMatching2, "invalid context id");
        return ORBIS_NP_MATCHING2_ERROR_INVALID_CONTEXT_ID;
    }

    StoreRequestCallback(ctx, requestOpt);
    const OrbisNpMatching2RequestId reqId = AllocRequestId();
    *requestId = reqId;
    const DispatchHold dispatch_hold;
    return MmSendRoomMessage(ctxId, reqId,
                             *static_cast<OrbisNpMatching2SendRoomMessageRequest*>(request));
}

int PS4_SYSV_ABI sceNpMatching2SetRoomDataExternal(
    OrbisNpMatching2ContextId ctxId, OrbisNpMatching2SetRoomDataExternalRequest* request,
    OrbisNpMatching2RequestOptParam* requestOpt, OrbisNpMatching2RequestId* requestId) {
    LOG_INFO(Lib_NpMatching2, "called, ctxId = {}, request = {}, requestOpt = {}, caller = {}",
             ctxId, fmt::ptr(request), fmt::ptr(requestOpt),
             fmt::ptr(reinterpret_cast<void*>(Core::g_guest_caller_address)));

    if (!IsInitialized()) {
        LOG_ERROR(Lib_NpMatching2, "not initialized");
        return ORBIS_NP_MATCHING2_ERROR_NOT_INITIALIZED;
    }
    if (!request || !requestId) {
        LOG_ERROR(Lib_NpMatching2, "request or requestId null");
        return ORBIS_NP_MATCHING2_ERROR_INVALID_ARGUMENT;
    }

    auto ctx = NpHandler::GetInstance().GetMatching2ContextManager().Get(ctxId);
    if (!ctx) {
        LOG_ERROR(Lib_NpMatching2, "invalid context id");
        return ORBIS_NP_MATCHING2_ERROR_INVALID_CONTEXT_ID;
    }

    StoreRequestCallback(ctx, requestOpt);
    const OrbisNpMatching2RequestId reqId = AllocRequestId();
    *requestId = reqId;
    const DispatchHold dispatch_hold;
    MmSetRoomDataExternal(ctxId, reqId, *request);
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNpMatching2SetRoomDataInternal(
    OrbisNpMatching2ContextId ctxId, OrbisNpMatching2SetRoomDataInternalRequest* request,
    OrbisNpMatching2RequestOptParam* requestOpt, OrbisNpMatching2RequestId* requestId) {
    LOG_INFO(Lib_NpMatching2, "called, ctxId = {}, request = {}, requestOpt = {}, caller = {}",
             ctxId, fmt::ptr(request), fmt::ptr(requestOpt),
             fmt::ptr(reinterpret_cast<void*>(Core::g_guest_caller_address)));

    if (!IsInitialized()) {
        LOG_ERROR(Lib_NpMatching2, "not initialized");
        return ORBIS_NP_MATCHING2_ERROR_NOT_INITIALIZED;
    }
    if (!request || !requestId) {
        LOG_ERROR(Lib_NpMatching2, "request or requestId null");
        return ORBIS_NP_MATCHING2_ERROR_INVALID_ARGUMENT;
    }

    auto ctx = NpHandler::GetInstance().GetMatching2ContextManager().Get(ctxId);
    if (!ctx) {
        LOG_ERROR(Lib_NpMatching2, "invalid context id");
        return ORBIS_NP_MATCHING2_ERROR_INVALID_CONTEXT_ID;
    }

    StoreRequestCallback(ctx, requestOpt);
    const OrbisNpMatching2RequestId reqId = AllocRequestId();
    *requestId = reqId;
    const DispatchHold dispatch_hold;
    MmSetRoomDataInternal(ctxId, reqId, *request);
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpMatching2SignalingGetConnectionStatus(OrbisNpMatching2ContextId ctxId,
                                                            OrbisNpMatching2RoomId roomId,
                                                            OrbisNpMatching2RoomMemberId memberId,
                                                            s32* connStatus, void* peerAddr,
                                                            u16* peerPort) {
    LOG_INFO(Lib_NpMatching2, "called, ctxId = {}, roomId = {}, memberId = {}", ctxId, roomId,
             memberId);

    if (!IsInitialized()) {
        LOG_ERROR(Lib_NpMatching2, "not initialized");
        return ORBIS_NP_MATCHING2_ERROR_NOT_INITIALIZED;
    }

    auto ctx = NpHandler::GetInstance().GetMatching2ContextManager().Get(ctxId);
    if (!ctx) {
        LOG_ERROR(Lib_NpMatching2, "invalid context id");
        return ORBIS_NP_MATCHING2_ERROR_INVALID_CONTEXT_ID;
    }

    constexpr s32 kInactive = 0;
    constexpr s32 kPending = 1;
    constexpr s32 kActive = 2;
    auto cache = NpHandler::GetInstance().LockMatching2Cache(ctx->ctx_id);
    const auto room_it = cache->rooms.find(roomId);
    const bool in_room = room_it != cache->rooms.end() &&
                         room_it->second.members.find(memberId) != room_it->second.members.end();

    if (!in_room) {
        if (connStatus) {
            *connStatus = kInactive;
        }
        LOG_INFO(Lib_NpMatching2, "member={} is not in room={}, status=inactive", memberId, roomId);
        return ORBIS_OK;
    }

    auto peer_it = cache->peers.find(memberId);
    if (peer_it == cache->peers.end()) {
        PeerInfo pi{};
        pi.member_id = memberId;
        pi.status = kPending;
        const auto member_it = room_it->second.members.find(memberId);
        if (member_it != room_it->second.members.end()) {
            pi.addr = member_it->second.addr;
            pi.port = member_it->second.port;
            pi.online_id = member_it->second.np_id.handle;
        }
        peer_it = cache->peers.emplace(memberId, pi).first;
    }

    const s32 status = peer_it->second.status == kActive ? kActive : kPending;
    if (connStatus) {
        *connStatus = status;
    }
    if (peerAddr) {
        *reinterpret_cast<u32*>(peerAddr) = peer_it->second.addr;
    }
    if (peerPort) {
        *peerPort = peer_it->second.port;
    }

    LOG_INFO(Lib_NpMatching2, "member={} is in room={}, status={} addr={:#x}:{}", memberId, roomId,
             status, peer_it->second.addr, Libraries::Net::sceNetNtohs(peer_it->second.port));
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNpMatching2AbortContextStart(OrbisNpMatching2ContextId ctxId) {
    LOG_INFO(Lib_NpMatching2, "called, ctxId = {}", ctxId);
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNpMatching2DestroyContext(OrbisNpMatching2ContextId ctxId) {
    LOG_INFO(Lib_NpMatching2, "called, ctxId = {}", ctxId);

    if (!IsInitialized()) {
        LOG_ERROR(Lib_NpMatching2, "not initialized");
        return ORBIS_NP_MATCHING2_ERROR_NOT_INITIALIZED;
    }
    if (!NpHandler::GetInstance().GetMatching2ContextManager().Destroy(ctxId)) {
        LOG_ERROR(Lib_NpMatching2, "invalid context id");
        return ORBIS_NP_MATCHING2_ERROR_INVALID_CONTEXT_ID;
    }
    SignalingHandler::ReleaseContextRef();
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNpMatching2RegisterLobbyMessageCallback(
    OrbisNpMatching2ContextId ctxId, OrbisNpMatching2LobbyMessageCallback callback,
    void* userdata) {
    LOG_INFO(Lib_NpMatching2, "called, ctxId = {}, userdata = {}", ctxId, userdata);

    if (!IsInitialized()) {
        LOG_ERROR(Lib_NpMatching2, "not initialized");
        return ORBIS_NP_MATCHING2_ERROR_NOT_INITIALIZED;
    }
    auto ctx = NpHandler::GetInstance().GetMatching2ContextManager().Get(ctxId);
    if (!ctx) {
        LOG_ERROR(Lib_NpMatching2, "invalid context id");
        return ORBIS_NP_MATCHING2_ERROR_INVALID_CONTEXT_ID;
    }

    ctx->lobby_message_callback = callback;
    ctx->lobby_message_callback_arg = userdata;
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNpMatching2RegisterRoomMessageCallback(
    OrbisNpMatching2ContextId ctxId, OrbisNpMatching2RoomMessageCallback callback, void* userdata) {
    LOG_INFO(Lib_NpMatching2, "called, ctxId = {}, callback = {}, userdata = {}", ctxId,
             fmt::ptr(callback), userdata);

    if (!IsInitialized()) {
        LOG_ERROR(Lib_NpMatching2, "not initialized");
        return ORBIS_NP_MATCHING2_ERROR_NOT_INITIALIZED;
    }
    auto ctx = NpHandler::GetInstance().GetMatching2ContextManager().Get(ctxId);
    if (!ctx) {
        LOG_ERROR(Lib_NpMatching2, "invalid context id");
        return ORBIS_NP_MATCHING2_ERROR_INVALID_CONTEXT_ID;
    }

    ctx->room_message_callback = callback;
    ctx->room_message_callback_arg = userdata;
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNpMatching2GetMemoryInfo() {
    LOG_INFO(Lib_NpMatching2, "called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNpMatching2GetSslMemoryInfo() {
    LOG_INFO(Lib_NpMatching2, "called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNpMatching2GetRoomMemberIdListLocal() {
    LOG_INFO(Lib_NpMatching2, "called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNpMatching2GetRoomPasswordLocal() {
    LOG_INFO(Lib_NpMatching2, "called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNpMatching2GetSignalingOptParamLocal() {
    LOG_INFO(Lib_NpMatching2, "called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNpMatching2GetLobbyInfoList() {
    LOG_INFO(Lib_NpMatching2, "called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNpMatching2GetLobbyMemberDataInternal() {
    LOG_INFO(Lib_NpMatching2, "called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNpMatching2GetLobbyMemberDataInternalList() {
    LOG_INFO(Lib_NpMatching2, "called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNpMatching2GetRoomDataExternalList(
    OrbisNpMatching2ContextId ctxId, OrbisNpMatching2GetRoomDataExternalListRequest* request,
    OrbisNpMatching2RequestOptParam* requestOpt, OrbisNpMatching2RequestId* requestId) {
    LOG_INFO(Lib_NpMatching2, "called, ctxId = {}, requestOpt = {}", ctxId, fmt::ptr(requestOpt));

    if (!IsInitialized()) {
        LOG_ERROR(Lib_NpMatching2, "not initialized");
        return ORBIS_NP_MATCHING2_ERROR_NOT_INITIALIZED;
    }
    if (!request || !requestId) {
        LOG_ERROR(Lib_NpMatching2, "request or requestId null");
        return ORBIS_NP_MATCHING2_ERROR_INVALID_ARGUMENT;
    }

    auto ctx = NpHandler::GetInstance().GetMatching2ContextManager().Get(ctxId);
    if (!ctx) {
        LOG_ERROR(Lib_NpMatching2, "invalid context id");
        return ORBIS_NP_MATCHING2_ERROR_INVALID_CONTEXT_ID;
    }

    StoreRequestCallback(ctx, requestOpt);
    const OrbisNpMatching2RequestId reqId = AllocRequestId();
    *requestId = reqId;
    const DispatchHold dispatch_hold;
    MmGetRoomDataExternalList(ctxId, reqId, *request, ctx->a_variant);
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNpMatching2GetRoomDataInternal(
    OrbisNpMatching2ContextId ctxId, OrbisNpMatching2GetRoomDataInternalRequest* request,
    OrbisNpMatching2RequestOptParam* requestOpt, OrbisNpMatching2RequestId* requestId) {
    LOG_INFO(Lib_NpMatching2, "called, ctxId = {}, requestOpt = {}", ctxId, fmt::ptr(requestOpt));

    if (!IsInitialized()) {
        LOG_ERROR(Lib_NpMatching2, "not initialized");
        return ORBIS_NP_MATCHING2_ERROR_NOT_INITIALIZED;
    }
    if (!request || !requestId) {
        LOG_ERROR(Lib_NpMatching2, "request or requestId null");
        return ORBIS_NP_MATCHING2_ERROR_INVALID_ARGUMENT;
    }

    auto ctx = NpHandler::GetInstance().GetMatching2ContextManager().Get(ctxId);
    if (!ctx) {
        LOG_ERROR(Lib_NpMatching2, "invalid context id");
        return ORBIS_NP_MATCHING2_ERROR_INVALID_CONTEXT_ID;
    }

    StoreRequestCallback(ctx, requestOpt);
    const OrbisNpMatching2RequestId reqId = AllocRequestId();
    *requestId = reqId;

    auto request_payload_owner = std::make_shared<CallbackPayload>();
    void* request_data =
        BuildGetRoomDataInternalPayload(*ctx, *request_payload_owner, request->roomId);

    PendingEvent ev{};
    ev.type = PendingEvent::REQUEST_CB;
    ev.ctx_id = ctxId;
    ev.context_owner = ctx;
    ev.fire_at = std::chrono::steady_clock::now();
    ev.req_id = reqId;
    ev.req_event = ORBIS_NP_MATCHING2_REQUEST_EVENT_GET_ROOM_DATA_INTERNAL;
    ev.error_code = 0;
    const RequestCallbackInfo request_cb = ConsumeRequestCallback(ctx);
    ev.request_cb = request_cb.callback;
    ev.request_cb_arg = request_cb.arg;
    ev.request_data = request_data;
    ev.payload_owner = std::move(request_payload_owner);
    ScheduleEvent(std::move(ev));
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNpMatching2GetRoomMemberDataExternalList(
    OrbisNpMatching2ContextId ctxId, OrbisNpMatching2GetRoomMemberDataExternalListRequest* request,
    OrbisNpMatching2RequestOptParam* requestOpt, OrbisNpMatching2RequestId* requestId) {
    LOG_INFO(Lib_NpMatching2, "called, ctxId = {}, requestOpt = {}", ctxId, fmt::ptr(requestOpt));

    if (!IsInitialized()) {
        LOG_ERROR(Lib_NpMatching2, "not initialized");
        return ORBIS_NP_MATCHING2_ERROR_NOT_INITIALIZED;
    }
    if (!request || !requestId) {
        LOG_ERROR(Lib_NpMatching2, "request or requestId null");
        return ORBIS_NP_MATCHING2_ERROR_INVALID_ARGUMENT;
    }

    auto ctx = NpHandler::GetInstance().GetMatching2ContextManager().Get(ctxId);
    if (!ctx) {
        LOG_ERROR(Lib_NpMatching2, "invalid context id");
        return ORBIS_NP_MATCHING2_ERROR_INVALID_CONTEXT_ID;
    }

    StoreRequestCallback(ctx, requestOpt);
    const OrbisNpMatching2RequestId reqId = AllocRequestId();
    *requestId = reqId;
    const DispatchHold dispatch_hold;
    MmGetRoomMemberDataExternalList(ctxId, reqId, *request, ctx->a_variant);
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNpMatching2GetRoomMemberDataInternal(
    OrbisNpMatching2ContextId ctxId,
    const OrbisNpMatching2GetRoomMemberDataInternalRequest* request,
    const OrbisNpMatching2RequestOptParam* requestOpt, OrbisNpMatching2RequestId* requestId) {
    LOG_INFO(Lib_NpMatching2, "called, ctxId = {}, requestOpt = {}", ctxId, fmt::ptr(requestOpt));

    if (!IsInitialized()) {
        LOG_ERROR(Lib_NpMatching2, "not initialized");
        return ORBIS_NP_MATCHING2_ERROR_NOT_INITIALIZED;
    }
    if (!request || !requestId || (request->attrIdNum > 0 && !request->attrId)) {
        LOG_ERROR(Lib_NpMatching2, "request or requestId null");
        return ORBIS_NP_MATCHING2_ERROR_INVALID_ARGUMENT;
    }

    auto ctx = NpHandler::GetInstance().GetMatching2ContextManager().Get(ctxId);
    if (!ctx) {
        LOG_ERROR(Lib_NpMatching2, "invalid context id");
        return ORBIS_NP_MATCHING2_ERROR_INVALID_CONTEXT_ID;
    }

    StoreRequestCallback(ctx, requestOpt);
    const OrbisNpMatching2RequestId reqId = AllocRequestId();
    *requestId = reqId;

    auto request_payload_owner = std::make_shared<CallbackPayload>();
    void* request_data =
        BuildGetRoomMemberDataInternalPayload(*ctx, *request_payload_owner, *request);

    PendingEvent ev{};
    ev.type = PendingEvent::REQUEST_CB;
    ev.ctx_id = ctxId;
    ev.context_owner = ctx;
    ev.fire_at = std::chrono::steady_clock::now();
    ev.req_id = reqId;
    const bool use_a_event =
        ctx->a_variant && Common::ElfInfo::Instance().CompiledSdkVer() >= Common::ElfInfo::FW_400;
    ev.req_event = use_a_event ? ORBIS_NP_MATCHING2_REQUEST_EVENT_GET_ROOM_MEMBER_DATA_INTERNAL_A
                               : ORBIS_NP_MATCHING2_REQUEST_EVENT_GET_ROOM_MEMBER_DATA_INTERNAL;
    ev.error_code = 0;
    const RequestCallbackInfo request_cb = ConsumeRequestCallback(ctx);
    ev.request_cb = request_cb.callback;
    ev.request_cb_arg = request_cb.arg;
    ev.request_data = request_data;
    ev.payload_owner = std::move(request_payload_owner);
    ScheduleEvent(std::move(ev));
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNpMatching2GetUserInfoListA(OrbisNpMatching2ContextId ctxId,
                                                OrbisNpMatching2GetUserInfoListRequest* request,
                                                OrbisNpMatching2RequestOptParam* requestOpt,
                                                OrbisNpMatching2RequestId* requestId) {
    LOG_INFO(Lib_NpMatching2, "called, ctxId = {}, requestOpt = {}", ctxId, fmt::ptr(requestOpt));

    if (!IsInitialized()) {
        LOG_ERROR(Lib_NpMatching2, "not initialized");
        return ORBIS_NP_MATCHING2_ERROR_NOT_INITIALIZED;
    }
    if (!request || !requestId) {
        LOG_ERROR(Lib_NpMatching2, "request or requestId null");
        return ORBIS_NP_MATCHING2_ERROR_INVALID_ARGUMENT;
    }

    auto ctx = NpHandler::GetInstance().GetMatching2ContextManager().Get(ctxId);
    if (!ctx) {
        LOG_ERROR(Lib_NpMatching2, "invalid context id");
        return ORBIS_NP_MATCHING2_ERROR_INVALID_CONTEXT_ID;
    }

    StoreRequestCallback(ctx, requestOpt);
    const OrbisNpMatching2RequestId reqId = AllocRequestId();
    *requestId = reqId;
    const DispatchHold dispatch_hold;
    MmGetUserInfoList(ctxId, reqId, *request, true);
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNpMatching2GetUserInfoList(OrbisNpMatching2ContextId ctxId,
                                               OrbisNpMatching2GetUserInfoListRequest* request,
                                               OrbisNpMatching2RequestOptParam* requestOpt,
                                               OrbisNpMatching2RequestId* requestId) {
    LOG_INFO(Lib_NpMatching2, "called, ctxId = {}, requestOpt = {}", ctxId, fmt::ptr(requestOpt));

    if (!IsInitialized()) {
        LOG_ERROR(Lib_NpMatching2, "not initialized");
        return ORBIS_NP_MATCHING2_ERROR_NOT_INITIALIZED;
    }
    if (!request || !requestId) {
        LOG_ERROR(Lib_NpMatching2, "request or requestId null");
        return ORBIS_NP_MATCHING2_ERROR_INVALID_ARGUMENT;
    }

    auto ctx = NpHandler::GetInstance().GetMatching2ContextManager().Get(ctxId);
    if (!ctx) {
        LOG_ERROR(Lib_NpMatching2, "invalid context id");
        return ORBIS_NP_MATCHING2_ERROR_INVALID_CONTEXT_ID;
    }

    StoreRequestCallback(ctx, requestOpt);
    const OrbisNpMatching2RequestId reqId = AllocRequestId();
    *requestId = reqId;
    const DispatchHold dispatch_hold;
    MmGetUserInfoList(ctxId, reqId, *request, ctx->a_variant);
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNpMatching2GrantRoomOwner(OrbisNpMatching2ContextId ctxId, void* reqParam,
                                              void* optParam, s32* reqId) {
    LOG_INFO(Lib_NpMatching2, "called, ctxId = {}", ctxId);
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNpMatching2JoinLobby(OrbisNpMatching2ContextId ctxId, void* reqParam,
                                         void* optParam, s32* reqId) {
    LOG_INFO(Lib_NpMatching2, "called, ctxId = {}", ctxId);
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNpMatching2JoinRoomA(OrbisNpMatching2ContextId ctxId,
                                         OrbisNpMatching2JoinRoomRequestA* request,
                                         OrbisNpMatching2RequestOptParam* requestOpt,
                                         OrbisNpMatching2RequestId* requestId) {
    LOG_INFO(Lib_NpMatching2, "called, ctxId = {}, requestOpt = {}", ctxId, fmt::ptr(requestOpt));
    if (!IsInitialized()) {
        LOG_ERROR(Lib_NpMatching2, "not initialized");
        return ORBIS_NP_MATCHING2_ERROR_NOT_INITIALIZED;
    }
    if (!request || !requestId) {
        LOG_ERROR(Lib_NpMatching2, "request or requestId null");
        return ORBIS_NP_MATCHING2_ERROR_INVALID_ARGUMENT;
    }
    auto ctx = NpHandler::GetInstance().GetMatching2ContextManager().Get(ctxId);
    if (!ctx) {
        LOG_ERROR(Lib_NpMatching2, "invalid context id");
        return ORBIS_NP_MATCHING2_ERROR_INVALID_CONTEXT_ID;
    }

    StoreRequestCallback(ctx, requestOpt);
    const OrbisNpMatching2RequestId reqId = AllocRequestId();
    *requestId = reqId;
    const DispatchHold dispatch_hold;
    MmJoinRoomA(ctxId, reqId, *request);
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNpMatching2KickoutRoomMember(OrbisNpMatching2ContextId ctxId,
                                                 OrbisNpMatching2KickoutRoomMemberRequest* request,
                                                 OrbisNpMatching2RequestOptParam* requestOpt,
                                                 OrbisNpMatching2RequestId* requestId) {
    LOG_INFO(Lib_NpMatching2, "called, ctxId = {}, requestOpt = {}", ctxId, fmt::ptr(requestOpt));

    if (!IsInitialized()) {
        LOG_ERROR(Lib_NpMatching2, "not initialized");
        return ORBIS_NP_MATCHING2_ERROR_NOT_INITIALIZED;
    }
    if (!request || !requestId) {
        LOG_ERROR(Lib_NpMatching2, "request or requestId null");
        return ORBIS_NP_MATCHING2_ERROR_INVALID_ARGUMENT;
    }

    auto ctx = NpHandler::GetInstance().GetMatching2ContextManager().Get(ctxId);
    if (!ctx) {
        LOG_ERROR(Lib_NpMatching2, "invalid context id");
        return ORBIS_NP_MATCHING2_ERROR_INVALID_CONTEXT_ID;
    }

    StoreRequestCallback(ctx, requestOpt);
    const OrbisNpMatching2RequestId reqId = AllocRequestId();
    *requestId = reqId;
    const DispatchHold dispatch_hold;
    MmKickoutRoomMember(ctxId, reqId, *request);
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNpMatching2LeaveLobby() {
    LOG_INFO(Lib_NpMatching2, "called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNpMatching2SendLobbyChatMessage() {
    LOG_INFO(Lib_NpMatching2, "called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNpMatching2SendRoomChatMessage(OrbisNpMatching2ContextId ctxId, void* reqParam,
                                                   void* optParam, s32* reqId) {
    LOG_INFO(Lib_NpMatching2, "called, ctxId = {}", ctxId);
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNpMatching2SetLobbyMemberDataInternal() {
    LOG_INFO(Lib_NpMatching2, "called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNpMatching2SetRoomMemberDataInternal(
    OrbisNpMatching2ContextId ctxId,
    const OrbisNpMatching2SetRoomMemberDataInternalRequest* request,
    const OrbisNpMatching2RequestOptParam* requestOpt, OrbisNpMatching2RequestId* requestId) {
    LOG_INFO(Lib_NpMatching2, "called, ctxId = {}, requestOpt = {}", ctxId, fmt::ptr(requestOpt));

    if (!IsInitialized()) {
        LOG_ERROR(Lib_NpMatching2, "not initialized");
        return ORBIS_NP_MATCHING2_ERROR_NOT_INITIALIZED;
    }
    if (!request || !requestId ||
        (request->roomMemberBinAttrInternalNum > 0 && !request->roomMemberBinAttrInternal)) {
        LOG_ERROR(Lib_NpMatching2, "request or requestId null");
        return ORBIS_NP_MATCHING2_ERROR_INVALID_ARGUMENT;
    }

    auto ctx = NpHandler::GetInstance().GetMatching2ContextManager().Get(ctxId);
    if (!ctx) {
        LOG_ERROR(Lib_NpMatching2, "invalid context id");
        return ORBIS_NP_MATCHING2_ERROR_INVALID_CONTEXT_ID;
    }

    StoreRequestCallback(ctx, requestOpt);
    const OrbisNpMatching2RequestId reqId = AllocRequestId();
    *requestId = reqId;
    const DispatchHold dispatch_hold;
    MmSetRoomMemberDataInternal(ctxId, reqId, *request);
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNpMatching2SetSignalingOptParam() {
    LOG_INFO(Lib_NpMatching2, "called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNpMatching2SignalingGetPeerNetInfo() {
    LOG_INFO(Lib_NpMatching2, "called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNpMatching2SignalingGetPingInfo(OrbisNpMatching2ContextId ctxId,
                                                    const void* reqParam, const void* optParam,
                                                    s32* reqId) {
    LOG_INFO(Lib_NpMatching2, "called, ctxId = {}", ctxId);
    if (!IsInitialized()) {
        LOG_ERROR(Lib_NpMatching2, "not initialized");
        return ORBIS_NP_MATCHING2_ERROR_NOT_INITIALIZED;
    }
    if (!reqParam || !reqId) {
        LOG_ERROR(Lib_NpMatching2, "request or requestId null");
        return ORBIS_NP_MATCHING2_ERROR_INVALID_ARGUMENT;
    }

    auto ctx = NpHandler::GetInstance().GetMatching2ContextManager().Get(ctxId);
    if (!ctx) {
        LOG_ERROR(Lib_NpMatching2, "invalid context id");
        return ORBIS_NP_MATCHING2_ERROR_INVALID_CONTEXT_ID;
    }

    const auto* request = static_cast<const OrbisNpMatching2SignalingGetPingInfoRequest*>(reqParam);
    StoreRequestCallback(ctx, static_cast<const OrbisNpMatching2RequestOptParam*>(optParam));
    const OrbisNpMatching2RequestId request_id = AllocRequestId();
    *reqId = request_id;

    auto request_payload_owner = std::make_shared<CallbackPayload>();
    void* request_data =
        BuildSignalingGetPingInfoPayload(*ctx, *request_payload_owner, request->roomId);

    PendingEvent ev{};
    ev.type = PendingEvent::REQUEST_CB;
    ev.ctx_id = ctxId;
    ev.context_owner = ctx;
    ev.fire_at = std::chrono::steady_clock::now();
    ev.req_id = request_id;
    ev.req_event = ORBIS_NP_MATCHING2_REQUEST_EVENT_SIGNALING_GET_PING_INFO;
    ev.error_code = ORBIS_OK;
    const RequestCallbackInfo request_cb = ConsumeRequestCallback(ctx);
    ev.request_cb = request_cb.callback;
    ev.request_cb_arg = request_cb.arg;
    ev.request_data = request_data;
    ev.payload_owner = std::move(request_payload_owner);
    ScheduleEvent(std::move(ev));
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNpMatching2SignalingCancelPeerNetInfo() {
    LOG_INFO(Lib_NpMatching2, "called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNpMatching2SignalingGetConnectionInfoA(OrbisNpMatching2ContextId ctxId,
                                                           OrbisNpMatching2RoomId roomId,
                                                           OrbisNpMatching2RoomMemberId memberId,
                                                           u32 infoType, void* connInfo) {
    LOG_INFO(Lib_NpMatching2, "called, ctxId = {}, roomId = {}, memberId = {}", ctxId, roomId,
             memberId);
    if (!IsInitialized()) {
        LOG_ERROR(Lib_NpMatching2, "not initialized");
        return ORBIS_NP_MATCHING2_ERROR_NOT_INITIALIZED;
    }
    auto ctx = NpHandler::GetInstance().GetMatching2ContextManager().Get(ctxId);
    if (!ctx) {
        LOG_ERROR(Lib_NpMatching2, "invalid context id");
        return ORBIS_NP_MATCHING2_ERROR_INVALID_CONTEXT_ID;
    }

    return FillMatching2ConnectionInfo(*ctx, roomId, memberId, infoType, connInfo, true);
}

int PS4_SYSV_ABI sceNpMatching2SignalingGetConnectionInfo(OrbisNpMatching2ContextId ctxId,
                                                          OrbisNpMatching2RoomId roomId,
                                                          OrbisNpMatching2RoomMemberId memberId,
                                                          u32 infoType, void* connInfo) {
    LOG_INFO(Lib_NpMatching2, "called, ctxId = {}, roomId = {}, memberId = {}", ctxId, roomId,
             memberId);
    if (!IsInitialized()) {
        LOG_ERROR(Lib_NpMatching2, "not initialized");
        return ORBIS_NP_MATCHING2_ERROR_NOT_INITIALIZED;
    }
    auto ctx = NpHandler::GetInstance().GetMatching2ContextManager().Get(ctxId);
    if (!ctx) {
        LOG_ERROR(Lib_NpMatching2, "invalid context id");
        return ORBIS_NP_MATCHING2_ERROR_INVALID_CONTEXT_ID;
    }

    return FillMatching2ConnectionInfo(*ctx, roomId, memberId, infoType, connInfo, false);
}

int PS4_SYSV_ABI sceNpMatching2SignalingGetLocalNetInfo(void* info) {
    LOG_INFO(Lib_NpMatching2, "called");
    if (!IsInitialized()) {
        LOG_ERROR(Lib_NpMatching2, "not initialized");
        return ORBIS_NP_MATCHING2_ERROR_NOT_INITIALIZED;
    }
    return FillMatching2LocalNetInfo(info);
}

int PS4_SYSV_ABI sceNpMatching2SignalingGetPeerNetInfoResult() {
    LOG_INFO(Lib_NpMatching2, "called");
    return ORBIS_OK;
}

void RegisterLib(HleModuleDefinition& module) {
    auto& libSceNpMatching2 = module.AddLibrary("libSceNpMatching2", 1, "libSceNpMatching2");
    LIB_FUNCTION(libSceNpMatching2, "10t3e5+JPnU", sceNpMatching2Initialize);
    LIB_FUNCTION(libSceNpMatching2, "Mqp3lJ+sjy4", sceNpMatching2Terminate);
    LIB_FUNCTION(libSceNpMatching2, "YfmpW719rMo", sceNpMatching2CreateContext);
    LIB_FUNCTION(libSceNpMatching2, "ajvzc8e2upo", sceNpMatching2CreateContextA);
    LIB_FUNCTION(libSceNpMatching2, "V6KSpKv9XJE", sceNpMatching2CreateJoinRoomA);
    LIB_FUNCTION(libSceNpMatching2, "zCWZmXXN600", sceNpMatching2CreateJoinRoom);
    LIB_FUNCTION(libSceNpMatching2, "CSIMDsVjs-g", sceNpMatching2JoinRoom);
    LIB_FUNCTION(libSceNpMatching2, "fQQfP87I7hs", sceNpMatching2RegisterContextCallback);
    LIB_FUNCTION(libSceNpMatching2, "4Nj7u5B5yCA", sceNpMatching2RegisterLobbyEventCallback);
    LIB_FUNCTION(libSceNpMatching2, "p+2EnxmaAMM", sceNpMatching2RegisterRoomEventCallback);
    LIB_FUNCTION(libSceNpMatching2, "0UMeWRGnZKA", sceNpMatching2RegisterSignalingCallback);
    LIB_FUNCTION(libSceNpMatching2, "7vjNQ6Z1op0", sceNpMatching2ContextStart);
    LIB_FUNCTION(libSceNpMatching2, "-f6M4caNe8k", sceNpMatching2ContextStop);
    LIB_FUNCTION(libSceNpMatching2, "LhCPctIICxQ", sceNpMatching2GetServerId);
    LIB_FUNCTION(libSceNpMatching2, "rJNPJqDCpiI", sceNpMatching2GetWorldInfoList);
    LIB_FUNCTION(libSceNpMatching2, "BD6kfx442Do", sceNpMatching2LeaveRoom);
    LIB_FUNCTION(libSceNpMatching2, "+8e7wXLmjds", sceNpMatching2SetDefaultRequestOptParam);
    LIB_FUNCTION(libSceNpMatching2, "VqZX7POg2Mk", sceNpMatching2SearchRoom);
    LIB_FUNCTION(libSceNpMatching2, "Iw2h0Jrrb5U", sceNpMatching2SendRoomMessage);
    LIB_FUNCTION(libSceNpMatching2, "meEjIdbjAA0", sceNpMatching2SetUserInfo);
    LIB_FUNCTION(libSceNpMatching2, "q7GK98-nYSE", sceNpMatching2SetRoomDataExternal);
    LIB_FUNCTION(libSceNpMatching2, "S9D8JSYIrjE", sceNpMatching2SetRoomDataInternal);
    LIB_FUNCTION(libSceNpMatching2, "tHD5FPFXtu4", sceNpMatching2SignalingGetConnectionStatus);
    LIB_FUNCTION(libSceNpMatching2, "pFzhpCMlJXQ", sceNpMatching2AbortContextStart);
    LIB_FUNCTION(libSceNpMatching2, "Nz-ZE7ur32I", sceNpMatching2DestroyContext);
    LIB_FUNCTION(libSceNpMatching2, "DnPUsBAe8oI", sceNpMatching2RegisterLobbyMessageCallback);
    LIB_FUNCTION(libSceNpMatching2, "uBESzz4CQws", sceNpMatching2RegisterRoomMessageCallback);
    LIB_FUNCTION(libSceNpMatching2, "gpSAvdheZ0Q", sceNpMatching2GetMemoryInfo);
    LIB_FUNCTION(libSceNpMatching2, "8btynvj0KNA", sceNpMatching2GetSslMemoryInfo);
    LIB_FUNCTION(libSceNpMatching2, "KC+GnHzrK2o", sceNpMatching2GetRoomMemberIdListLocal);
    LIB_FUNCTION(libSceNpMatching2, "vbtWT3lZBOM", sceNpMatching2GetRoomPasswordLocal);
    LIB_FUNCTION(libSceNpMatching2, "cgQhq3E0eGo", sceNpMatching2GetSignalingOptParamLocal);
    LIB_FUNCTION(libSceNpMatching2, "wyvlEgZ-55w", sceNpMatching2GetLobbyInfoList);
    LIB_FUNCTION(libSceNpMatching2, "1JtbJ0kxm3E", sceNpMatching2GetLobbyMemberDataInternal);
    LIB_FUNCTION(libSceNpMatching2, "1Z4Xxumgm+Y", sceNpMatching2GetLobbyMemberDataInternalList);
    LIB_FUNCTION(libSceNpMatching2, "26vWrPAWJfM", sceNpMatching2GetRoomDataExternalList);
    LIB_FUNCTION(libSceNpMatching2, "Jraxifmoet4", sceNpMatching2GetRoomDataInternal);
    LIB_FUNCTION(libSceNpMatching2, "dMQ+xGvTdqM", sceNpMatching2GetRoomMemberDataExternalList);
    LIB_FUNCTION(libSceNpMatching2, "5lhvOqheFBA", sceNpMatching2GetRoomMemberDataInternal);
    LIB_FUNCTION(libSceNpMatching2, "GyI2f9yDUXM", sceNpMatching2GetUserInfoListA);
    LIB_FUNCTION(libSceNpMatching2, "qeF-q5KDtAc", sceNpMatching2GetUserInfoList);
    LIB_FUNCTION(libSceNpMatching2, "NCP3bLGPt+o", sceNpMatching2GrantRoomOwner);
    LIB_FUNCTION(libSceNpMatching2, "n5JmImxTiZU", sceNpMatching2JoinLobby);
    LIB_FUNCTION(libSceNpMatching2, "gQ6cUriNpgs", sceNpMatching2JoinRoomA);
    LIB_FUNCTION(libSceNpMatching2, "AUVfU6byg3c", sceNpMatching2KickoutRoomMember);
    LIB_FUNCTION(libSceNpMatching2, "BBbJ92uUdCg", sceNpMatching2LeaveLobby);
    LIB_FUNCTION(libSceNpMatching2, "K+KtxhPsMZ4", sceNpMatching2SendLobbyChatMessage);
    LIB_FUNCTION(libSceNpMatching2, "opDpl74pi2E", sceNpMatching2SendRoomChatMessage);
    LIB_FUNCTION(libSceNpMatching2, "ir2CzSs9K-g", sceNpMatching2SetLobbyMemberDataInternal);
    LIB_FUNCTION(libSceNpMatching2, "HoqTrkS9c5Q", sceNpMatching2SetRoomMemberDataInternal);
    LIB_FUNCTION(libSceNpMatching2, "ES3UMUWWj9U", sceNpMatching2SetSignalingOptParam);
    LIB_FUNCTION(libSceNpMatching2, "8CqniKDzjvg", sceNpMatching2SignalingGetPeerNetInfo);
    LIB_FUNCTION(libSceNpMatching2, "wUmwXZHaX1w", sceNpMatching2SignalingGetPingInfo);
    LIB_FUNCTION(libSceNpMatching2, "GNSN5849fjU", sceNpMatching2SignalingCancelPeerNetInfo);
    LIB_FUNCTION(libSceNpMatching2, "nNeC3F8-g+4", sceNpMatching2SignalingGetConnectionInfoA);
    LIB_FUNCTION(libSceNpMatching2, "twVupeaYYrk", sceNpMatching2SignalingGetConnectionInfo);
    LIB_FUNCTION(libSceNpMatching2, "380EWm2DrVg", sceNpMatching2SignalingGetLocalNetInfo);
    LIB_FUNCTION(libSceNpMatching2, "CTy4PBhpWDw", sceNpMatching2SignalingGetPeerNetInfoResult);
};

} // namespace Libraries::Np::NpMatching2
