// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include <cstring>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <string_view>

#include "common/logging/log.h"
#include "core/libraries/error_codes.h"
#include "core/libraries/libs.h"
#include "core/libraries/np/np_error.h"
#include "core/libraries/np/np_handler/np_handler.h"
#include "core/libraries/np/np_utility/np_utility.h"
#include "core/libraries/np/np_utility/np_utility_ctx.h"

namespace Libraries::Np::NpUtility {

std::mutex g_lookup_mutex;
std::map<OrbisNpLookupTitleCtxId, LookupTitleCtx> g_lookup_title_ctxs;
std::map<OrbisNpLookupRequestId, std::shared_ptr<LookupRequestCtx>> g_lookup_requests;
OrbisNpLookupTitleCtxId g_lookup_next_ctx_id = 1;
OrbisNpLookupRequestId g_lookup_next_req_id = 1;

std::mutex g_word_filter_mutex;
std::map<OrbisNpWordFilterTitleCtxId, WordFilterTitleCtx> g_word_filter_title_ctxs;
std::map<OrbisNpWordFilterRequestId, std::shared_ptr<WordFilterRequestCtx>> g_word_filter_requests;
OrbisNpWordFilterTitleCtxId g_word_filter_next_ctx_id =
    ORBIS_NP_WORD_FILTER_TITLE_CTX_ID_OFFSET + 1;
OrbisNpWordFilterRequestId g_word_filter_next_req_id = ORBIS_NP_WORD_FILTER_REQUEST_ID_OFFSET + 1;

std::string_view OnlineIdView(const OrbisNpOnlineId& id) {
    return std::string_view(id.data, strnlen(id.data, ORBIS_NP_ONLINEID_MAX_LENGTH));
}

//***********************************
// NpLookup: title context management
//***********************************
s32 PS4_SYSV_ABI sceNpLookupCreateTitleCtx(const OrbisNpId* selfNpId) {
    if (selfNpId == nullptr) {
        LOG_ERROR(Lib_NpUtility, "selfNpId is null");
        return ORBIS_NP_COMMUNITY_ERROR_INSUFFICIENT_ARGUMENT;
    }
    std::lock_guard lock(g_lookup_mutex);
    if (static_cast<s32>(g_lookup_title_ctxs.size()) >= ORBIS_NP_LOOKUP_MAX_CTX_NUM) {
        LOG_ERROR(Lib_NpUtility, "too many title contexts ({})", g_lookup_title_ctxs.size());
        return ORBIS_NP_COMMUNITY_ERROR_TOO_MANY_OBJECTS;
    }
    const s32 userId =
        Libraries::Np::NpHandler::GetInstance().GetUserIdByOnlineId(selfNpId->handle);
    const OrbisNpLookupTitleCtxId id = g_lookup_next_ctx_id++;
    g_lookup_title_ctxs[id] = LookupTitleCtx{.userId = userId, .selfNpId = *selfNpId};
    LOG_INFO(Lib_NpUtility, "id={} userId={} onlineId='{}'", id, userId,
             OnlineIdView(selfNpId->handle));
    return id;
}

s32 PS4_SYSV_ABI sceNpLookupCreateTitleCtxA(UserService::OrbisUserServiceUserId userId) {
    std::lock_guard lock(g_lookup_mutex);
    if (static_cast<s32>(g_lookup_title_ctxs.size()) >= ORBIS_NP_LOOKUP_MAX_CTX_NUM) {
        LOG_ERROR(Lib_NpUtility, "too many title contexts ({})", g_lookup_title_ctxs.size());
        return ORBIS_NP_COMMUNITY_ERROR_TOO_MANY_OBJECTS;
    }
    const OrbisNpId selfNpId = Libraries::Np::NpHandler::GetInstance().GetNpId(userId);
    const OrbisNpLookupTitleCtxId id = g_lookup_next_ctx_id++;
    g_lookup_title_ctxs[id] = LookupTitleCtx{.userId = userId, .selfNpId = selfNpId};
    LOG_INFO(Lib_NpUtility, "id={} userId={}", id, userId);
    return id;
}

s32 PS4_SYSV_ABI sceNpLookupDeleteTitleCtx(OrbisNpLookupTitleCtxId titleCtxId) {
    std::lock_guard lock(g_lookup_mutex);
    if (!g_lookup_title_ctxs.contains(titleCtxId)) {
        LOG_ERROR(Lib_NpUtility, "Invalid titleCtxId {}", titleCtxId);
        return ORBIS_NP_COMMUNITY_ERROR_INVALID_ID;
    }
    for (auto it = g_lookup_requests.begin(); it != g_lookup_requests.end();) {
        if (it->second->titleCtxId == titleCtxId) {
            it->second->SetResult(ORBIS_NP_COMMUNITY_ERROR_ABORTED);
            it = g_lookup_requests.erase(it);
        } else {
            ++it;
        }
    }
    g_lookup_title_ctxs.erase(titleCtxId);
    LOG_INFO(Lib_NpUtility, "id={}", titleCtxId);
    return ORBIS_OK;
}

//***********************************
// NpLookup: request management
//***********************************
static s32 CreateLookupRequest(OrbisNpLookupTitleCtxId titleCtxId, bool isAsync) {
    std::lock_guard lock(g_lookup_mutex);
    auto ctx_it = g_lookup_title_ctxs.find(titleCtxId);
    if (ctx_it == g_lookup_title_ctxs.end()) {
        LOG_ERROR(Lib_NpUtility, "Invalid titleCtxId {}", titleCtxId);
        return ORBIS_NP_COMMUNITY_ERROR_INVALID_ID;
    }
    if (static_cast<s32>(g_lookup_requests.size()) >= ORBIS_NP_LOOKUP_MAX_REQUEST_NUM) {
        LOG_ERROR(Lib_NpUtility, "too many requests ({})", g_lookup_requests.size());
        return ORBIS_NP_COMMUNITY_ERROR_TOO_MANY_OBJECTS;
    }
    const OrbisNpLookupRequestId id = g_lookup_next_req_id++;
    auto req = std::make_shared<LookupRequestCtx>();
    req->titleCtxId = titleCtxId;
    req->isAsync = isAsync;
    req->timeouts = ctx_it->second.timeouts;
    g_lookup_requests[id] = std::move(req);
    LOG_INFO(Lib_NpUtility, "id={} titleCtxId={} async={}", id, titleCtxId, isAsync);
    return id;
}

s32 PS4_SYSV_ABI sceNpLookupCreateRequest(OrbisNpLookupTitleCtxId titleCtxId) {
    return CreateLookupRequest(titleCtxId, /*isAsync=*/false);
}

s32 PS4_SYSV_ABI sceNpLookupCreateAsyncRequest(
    OrbisNpLookupTitleCtxId titleCtxId, const OrbisNpLookupCreateAsyncRequestParameter* param) {
    return CreateLookupRequest(titleCtxId, /*isAsync=*/true);
}

s32 PS4_SYSV_ABI sceNpLookupDeleteRequest(OrbisNpLookupRequestId reqId) {
    std::lock_guard lock(g_lookup_mutex);
    auto it = g_lookup_requests.find(reqId);
    if (it == g_lookup_requests.end()) {
        LOG_ERROR(Lib_NpUtility, "Invalid reqId {}", reqId);
        return ORBIS_NP_COMMUNITY_ERROR_INVALID_ID;
    }
    {
        std::lock_guard rlock(it->second->mutex);
        it->second->aborted = true;
    }
    it->second->SetResult(ORBIS_NP_COMMUNITY_ERROR_ABORTED);
    g_lookup_requests.erase(it);
    LOG_INFO(Lib_NpUtility, "reqId={}", reqId);
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpLookupAbortRequest(OrbisNpLookupRequestId reqId) {
    std::shared_ptr<LookupRequestCtx> req;
    {
        std::lock_guard lock(g_lookup_mutex);
        auto it = g_lookup_requests.find(reqId);
        if (it == g_lookup_requests.end()) {
            LOG_ERROR(Lib_NpUtility, "Invalid reqId {}", reqId);
            return ORBIS_NP_COMMUNITY_ERROR_INVALID_ID;
        }
        req = it->second;
    }
    {
        std::lock_guard rlock(req->mutex);
        req->aborted = true;
    }
    req->SetResult(ORBIS_NP_COMMUNITY_ERROR_ABORTED);
    LOG_INFO(Lib_NpUtility, "reqId={}", reqId);
    return ORBIS_OK;
}

//***********************************
// NpLookup: search + async completion
//***********************************
s32 PS4_SYSV_ABI sceNpLookupNpId(OrbisNpLookupRequestId reqId, const OrbisNpOnlineId* onlineId,
                                 OrbisNpId* npId, void* option) {
    LOG_INFO(Lib_NpUtility, "reqId={} onlineId='{}' npId={} option={}", reqId,
             onlineId != nullptr ? OnlineIdView(*onlineId) : std::string_view("(null)"),
             static_cast<const void*>(npId), static_cast<const void*>(option));
    if (option != nullptr) {
        LOG_ERROR(Lib_NpUtility, "option is not supported (option={})", option);
        return ORBIS_NP_COMMUNITY_ERROR_INVALID_ARGUMENT;
    }
    if (onlineId == nullptr || npId == nullptr) {
        LOG_ERROR(Lib_NpUtility, "onlineId or npId is null");
        return ORBIS_NP_COMMUNITY_ERROR_INSUFFICIENT_ARGUMENT;
    }

    std::shared_ptr<LookupRequestCtx> req;
    s32 searching_user_id = -1;
    {
        std::lock_guard lock(g_lookup_mutex);
        auto it = g_lookup_requests.find(reqId);
        if (it == g_lookup_requests.end()) {
            LOG_ERROR(Lib_NpUtility, "invalid reqId {}", reqId);
            return ORBIS_NP_COMMUNITY_ERROR_INVALID_ID;
        }
        req = it->second;
        if (auto ctx_it = g_lookup_title_ctxs.find(req->titleCtxId);
            ctx_it != g_lookup_title_ctxs.end()) {
            searching_user_id = ctx_it->second.userId;
        }
    }
    {
        std::lock_guard rlock(req->mutex);
        if (req->aborted) {
            LOG_ERROR(Lib_NpUtility, "reqId {} was aborted", reqId);
            return ORBIS_NP_COMMUNITY_ERROR_ABORTED;
        }
        if (req->used) {
            LOG_ERROR(Lib_NpUtility, "reqId {} was already used", reqId);
            return ORBIS_NP_COMMUNITY_ERROR_INVALID_TYPE;
        }
        req->used = true;
    }

    // Global online ID to account ID resolution
    const std::string targetOnlineId(OnlineIdView(*onlineId));
    Libraries::Np::NpHandler::GetInstance().ResolveOnlineId(
        searching_user_id, targetOnlineId,
        [req, npId](s32 result, u64 /*accountId*/, const std::string& canonicalOnlineId) {
            if (result == ORBIS_OK && npId != nullptr) {
                SetNpId(*npId, canonicalOnlineId);
            }
            req->SetResult(result);
        });

    if (!req->isAsync) {
        return req->Wait();
    }
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpLookupPollAsync(OrbisNpLookupRequestId reqId, s32* result) {
    std::shared_ptr<LookupRequestCtx> req;
    {
        std::lock_guard lock(g_lookup_mutex);
        auto it = g_lookup_requests.find(reqId);
        if (it == g_lookup_requests.end()) {
            LOG_ERROR(Lib_NpUtility, "Invalid reqId {}", reqId);
            return ORBIS_NP_COMMUNITY_ERROR_INVALID_ID;
        }
        req = it->second;
    }
    std::lock_guard rlock(req->mutex);
    if (!req->result.has_value()) {
        return ORBIS_NP_LOOKUP_POLL_ASYNC_RET_RUNNING;
    }
    if (result != nullptr) {
        *result = *req->result;
    }
    LOG_INFO(Lib_NpUtility, "reqId={} completed (result={:#x})", reqId,
             static_cast<u32>(*req->result));
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpLookupSetTimeout(s32 id, s32 resolveRetry, u32 resolveTimeout,
                                       u32 connTimeout, u32 sendTimeout, u32 recvTimeout) {
    LOG_INFO(Lib_NpUtility,
             "id={} resolveRetry={} resolveTimeout={} connTimeout={} "
             "sendTimeout={} recvTimeout={}",
             id, resolveRetry, resolveTimeout, connTimeout, sendTimeout, recvTimeout);

    if (resolveRetry < 0) {
        LOG_ERROR(Lib_NpUtility, "resolveRetry < 0");
        return ORBIS_NP_COMMUNITY_ERROR_INVALID_ARGUMENT;
    }
    if (resolveTimeout != ORBIS_NP_LOOKUP_TIMEOUT_NO_EFFECT && resolveTimeout < 1'000'000) {
        LOG_ERROR(Lib_NpUtility, "resolveTimeout < 1'000'000");
        return ORBIS_NP_COMMUNITY_ERROR_INVALID_ARGUMENT;
    }
    if (connTimeout != ORBIS_NP_LOOKUP_TIMEOUT_NO_EFFECT && connTimeout < 10'000'000) {
        LOG_ERROR(Lib_NpUtility, "connTimeout < 10'000'000");
        return ORBIS_NP_COMMUNITY_ERROR_INVALID_ARGUMENT;
    }
    if (sendTimeout != ORBIS_NP_LOOKUP_TIMEOUT_NO_EFFECT && sendTimeout < 10'000'000) {
        LOG_ERROR(Lib_NpUtility, "sendTimeout < 10'000'000");
        return ORBIS_NP_COMMUNITY_ERROR_INVALID_ARGUMENT;
    }
    if (recvTimeout != ORBIS_NP_LOOKUP_TIMEOUT_NO_EFFECT && recvTimeout < 10'000'000) {
        LOG_ERROR(Lib_NpUtility, "recvTimeout < 10'000'000");
        return ORBIS_NP_COMMUNITY_ERROR_INVALID_ARGUMENT;
    }
    if (resolveRetry == 0 && resolveTimeout == ORBIS_NP_LOOKUP_TIMEOUT_NO_EFFECT &&
        connTimeout == ORBIS_NP_LOOKUP_TIMEOUT_NO_EFFECT &&
        sendTimeout == ORBIS_NP_LOOKUP_TIMEOUT_NO_EFFECT &&
        recvTimeout == ORBIS_NP_LOOKUP_TIMEOUT_NO_EFFECT) {
        LOG_ERROR(Lib_NpUtility, "all timeouts are no effect");
        return ORBIS_NP_COMMUNITY_ERROR_INVALID_ARGUMENT;
    }

    const LookupTimeouts timeouts{
        .resolveRetry = resolveRetry,
        .resolveTimeout = resolveTimeout,
        .connTimeout = connTimeout,
        .sendTimeout = sendTimeout,
        .recvTimeout = recvTimeout,
    };

    std::lock_guard lock(g_lookup_mutex);
    if (auto ctx_it = g_lookup_title_ctxs.find(id); ctx_it != g_lookup_title_ctxs.end()) {
        ctx_it->second.timeouts = timeouts;
        return ORBIS_OK;
    }
    if (auto req_it = g_lookup_requests.find(id); req_it != g_lookup_requests.end()) {
        std::lock_guard rlock(req_it->second->mutex);
        req_it->second->timeouts = timeouts;
        return ORBIS_OK;
    }
    LOG_ERROR(Lib_NpUtility, "invalid id {}", id);
    return ORBIS_NP_COMMUNITY_ERROR_INVALID_ID;
}

s32 PS4_SYSV_ABI sceNpLookupWaitAsync(OrbisNpLookupRequestId reqId, s32* result) {
    std::shared_ptr<LookupRequestCtx> req;
    {
        std::lock_guard lock(g_lookup_mutex);
        auto it = g_lookup_requests.find(reqId);
        if (it == g_lookup_requests.end()) {
            LOG_ERROR(Lib_NpUtility, "Invalid reqId {}", reqId);
            return ORBIS_NP_COMMUNITY_ERROR_INVALID_ID;
        }
        req = it->second;
    }
    const s32 r = req->Wait();
    if (result != nullptr) {
        *result = r;
    }
    LOG_INFO(Lib_NpUtility, "reqId={} completed (result={:#x})", reqId, static_cast<u32>(r));
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpAppInfoIntAbortRequest() {
    LOG_ERROR(Lib_NpUtility, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpAppInfoIntCheckAvailability() {
    LOG_ERROR(Lib_NpUtility, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpAppInfoIntCheckAvailabilityA() {
    LOG_ERROR(Lib_NpUtility, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpAppInfoIntCheckAvailabilityAll() {
    LOG_ERROR(Lib_NpUtility, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpAppInfoIntCheckAvailabilityAllA() {
    LOG_ERROR(Lib_NpUtility, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpAppInfoIntCheckServiceAvailability() {
    LOG_ERROR(Lib_NpUtility, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpAppInfoIntCheckServiceAvailabilityA() {
    LOG_ERROR(Lib_NpUtility, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpAppInfoIntCheckServiceAvailabilityAll() {
    LOG_ERROR(Lib_NpUtility, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpAppInfoIntCheckServiceAvailabilityAllA() {
    LOG_ERROR(Lib_NpUtility, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpAppInfoIntCreateRequest() {
    LOG_ERROR(Lib_NpUtility, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpAppInfoIntDestroyRequest() {
    LOG_ERROR(Lib_NpUtility, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpAppInfoIntFinalize() {
    LOG_ERROR(Lib_NpUtility, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpAppInfoIntInitialize() {
    LOG_ERROR(Lib_NpUtility, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpAppLaunchLink2IntAbortRequest() {
    LOG_ERROR(Lib_NpUtility, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpAppLaunchLink2IntCreateRequest() {
    LOG_ERROR(Lib_NpUtility, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpAppLaunchLink2IntDestroyRequest() {
    LOG_ERROR(Lib_NpUtility, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpAppLaunchLink2IntFinalize() {
    LOG_ERROR(Lib_NpUtility, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpAppLaunchLink2IntGetCompatibleTitleIdList() {
    LOG_ERROR(Lib_NpUtility, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpAppLaunchLink2IntGetCompatibleTitleIdNum() {
    LOG_ERROR(Lib_NpUtility, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpAppLaunchLink2IntInitialize() {
    LOG_ERROR(Lib_NpUtility, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpAppLaunchLinkIntAbortRequest() {
    LOG_ERROR(Lib_NpUtility, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpAppLaunchLinkIntCreateRequest() {
    LOG_ERROR(Lib_NpUtility, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpAppLaunchLinkIntDestroyRequest() {
    LOG_ERROR(Lib_NpUtility, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpAppLaunchLinkIntFinalize() {
    LOG_ERROR(Lib_NpUtility, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpAppLaunchLinkIntGetCompatibleTitleIdList() {
    LOG_ERROR(Lib_NpUtility, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpAppLaunchLinkIntGetCompatibleTitleIdNum() {
    LOG_ERROR(Lib_NpUtility, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpAppLaunchLinkIntInitialize() {
    LOG_ERROR(Lib_NpUtility, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpBandwidthTestAbort() {
    LOG_ERROR(Lib_NpUtility, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpBandwidthTestDownloadOnlyInitStart() {
    LOG_ERROR(Lib_NpUtility, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpBandwidthTestGetStatus() {
    LOG_ERROR(Lib_NpUtility, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpBandwidthTestInitStart() {
    LOG_ERROR(Lib_NpUtility, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpBandwidthTestInitStartDownload() {
    LOG_ERROR(Lib_NpUtility, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpBandwidthTestInitStartUpload() {
    LOG_ERROR(Lib_NpUtility, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpBandwidthTestShutdown() {
    LOG_ERROR(Lib_NpUtility, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpBandwidthTestShutdownWithDetailedInfo() {
    LOG_ERROR(Lib_NpUtility, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpBandwidthTestUploadOnlyInitStart() {
    LOG_ERROR(Lib_NpUtility, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpLookupNetAbortRequest() {
    LOG_ERROR(Lib_NpUtility, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpLookupNetCensorComment() {
    LOG_ERROR(Lib_NpUtility, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpLookupNetConvertJidToNpId() {
    LOG_ERROR(Lib_NpUtility, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpLookupNetConvertNpIdToJid() {
    LOG_ERROR(Lib_NpUtility, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpLookupNetCreateRequest() {
    LOG_ERROR(Lib_NpUtility, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpLookupNetCreateTitleCtx() {
    LOG_ERROR(Lib_NpUtility, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpLookupNetDeleteRequest() {
    LOG_ERROR(Lib_NpUtility, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpLookupNetDeleteTitleCtx() {
    LOG_ERROR(Lib_NpUtility, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpLookupNetInit() {
    LOG_ERROR(Lib_NpUtility, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpLookupNetInitWithFunctionPointer() {
    LOG_ERROR(Lib_NpUtility, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpLookupNetInitWithMemoryPool() {
    LOG_ERROR(Lib_NpUtility, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpLookupNetIsInit() {
    LOG_ERROR(Lib_NpUtility, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpLookupNetNpId() {
    LOG_ERROR(Lib_NpUtility, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpLookupNetSanitizeComment() {
    LOG_ERROR(Lib_NpUtility, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpLookupNetSetTimeout() {
    LOG_ERROR(Lib_NpUtility, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpLookupNetTerm() {
    LOG_ERROR(Lib_NpUtility, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpServiceChecker2IntAbortRequest() {
    LOG_ERROR(Lib_NpUtility, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpServiceChecker2IntCreateRequest() {
    LOG_ERROR(Lib_NpUtility, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpServiceChecker2IntDestroyRequest() {
    LOG_ERROR(Lib_NpUtility, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpServiceChecker2IntFinalize() {
    LOG_ERROR(Lib_NpUtility, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpServiceChecker2IntGetServiceAvailability() {
    LOG_ERROR(Lib_NpUtility, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpServiceChecker2IntGetServiceAvailabilityA() {
    LOG_ERROR(Lib_NpUtility, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpServiceChecker2IntInitialize() {
    LOG_ERROR(Lib_NpUtility, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpServiceChecker2IntIsSetServiceType() {
    LOG_ERROR(Lib_NpUtility, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpServiceCheckerIntAbortRequest() {
    LOG_ERROR(Lib_NpUtility, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpServiceCheckerIntCreateRequest() {
    LOG_ERROR(Lib_NpUtility, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpServiceCheckerIntDestroyRequest() {
    LOG_ERROR(Lib_NpUtility, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpServiceCheckerIntFinalize() {
    LOG_ERROR(Lib_NpUtility, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpServiceCheckerIntGetAvailability() {
    LOG_ERROR(Lib_NpUtility, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpServiceCheckerIntGetAvailabilityList() {
    LOG_ERROR(Lib_NpUtility, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpServiceCheckerIntInitialize() {
    LOG_ERROR(Lib_NpUtility, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpServiceCheckerIntIsCached() {
    LOG_ERROR(Lib_NpUtility, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpTitleMetadataIntAbortRequest() {
    LOG_ERROR(Lib_NpUtility, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpTitleMetadataIntCreateRequest() {
    LOG_ERROR(Lib_NpUtility, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpTitleMetadataIntDeleteRequest() {
    LOG_ERROR(Lib_NpUtility, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpTitleMetadataIntGetInfo() {
    LOG_ERROR(Lib_NpUtility, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpTitleMetadataIntGetNpTitleId() {
    LOG_ERROR(Lib_NpUtility, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpUtilityInit() {
    LOG_ERROR(Lib_NpUtility, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpUtilityTerm() {
    LOG_ERROR(Lib_NpUtility, "(STUBBED) called");
    return ORBIS_OK;
}

// The below are effectively stubbed as they don't have a true implementation yet.
// Word filtering is a NP Community server provided service.
// We would eventually want to replace the below with proper handling via a shadnet command.
// The library sends requests to check input against a stored XML list of censored words.

static std::shared_ptr<WordFilterRequestCtx> GetWordFilterRequest(
    OrbisNpWordFilterRequestId reqId) {
    std::lock_guard lock(g_word_filter_mutex);
    const auto it = g_word_filter_requests.find(reqId);
    return it != g_word_filter_requests.end() ? it->second : nullptr;
}

static s32 StartWordFilterRequest(const std::shared_ptr<WordFilterRequestCtx>& req) {
    std::lock_guard lock(req->mutex);
    if (req->aborted) {
        return ORBIS_NP_COMMUNITY_ERROR_ABORTED;
    }
    if (req->used) {
        return ORBIS_NP_COMMUNITY_ERROR_INVALID_TYPE;
    }
    req->used = true;
    return ORBIS_OK;
}

static s32 CompleteWordFilterRequest(const std::shared_ptr<WordFilterRequestCtx>& req, s32 result) {
    req->SetResult(result);
    return req->isAsync ? ORBIS_OK : result;
}

s32 PS4_SYSV_ABI sceNpWordFilterAbortRequest(OrbisNpWordFilterRequestId reqId) {
    const auto req = GetWordFilterRequest(reqId);
    if (!req) {
        return ORBIS_NP_COMMUNITY_ERROR_INVALID_ID;
    }
    {
        std::lock_guard lock(req->mutex);
        req->aborted = true;
    }
    req->SetResult(ORBIS_NP_COMMUNITY_ERROR_ABORTED);
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpWordFilterCensorComment(OrbisNpWordFilterRequestId reqId, const char* comment,
                                              void* option) {
    // Requests and reports result of censorship
    if (comment == nullptr) {
        return ORBIS_NP_COMMUNITY_ERROR_INSUFFICIENT_ARGUMENT;
    }
    if (option != nullptr) {
        return ORBIS_NP_COMMUNITY_ERROR_INVALID_ARGUMENT;
    }
    const size_t length = strnlen(comment, ORBIS_NP_WORD_FILTER_COMMENT_MAX_LENGTH + 1);
    if (length > ORBIS_NP_WORD_FILTER_COMMENT_MAX_LENGTH) {
        return ORBIS_NP_COMMUNITY_ERROR_INVALID_ARGUMENT;
    }
    const auto req = GetWordFilterRequest(reqId);
    if (!req) {
        return ORBIS_NP_COMMUNITY_ERROR_INVALID_ID;
    }
    const s32 result = StartWordFilterRequest(req);
    if (result < 0) {
        return result;
    }
    LOG_INFO(Lib_NpUtility, "reqId={} len={}", reqId, length);
    // Insert shadnet request
    // ORBIS_NP_COMMUNITY_SERVER_ERROR_CENSORED would imply rejection
    // Rejection would possibly lead to sanitize call depending on the title.
    return CompleteWordFilterRequest(req, ORBIS_OK);
}

static s32 CreateWordFilterRequest(OrbisNpWordFilterTitleCtxId titleCtxId, bool isAsync) {
    std::lock_guard lock(g_word_filter_mutex);
    const auto ctx_it = g_word_filter_title_ctxs.find(titleCtxId);
    if (ctx_it == g_word_filter_title_ctxs.end()) {
        return ORBIS_NP_COMMUNITY_ERROR_INVALID_ID;
    }
    if (static_cast<s32>(g_word_filter_requests.size()) >= ORBIS_NP_WORD_FILTER_MAX_REQUEST_NUM) {
        return ORBIS_NP_COMMUNITY_ERROR_TOO_MANY_OBJECTS;
    }
    const OrbisNpWordFilterRequestId id = g_word_filter_next_req_id++;
    auto req = std::make_shared<WordFilterRequestCtx>();
    req->titleCtxId = titleCtxId;
    req->isAsync = isAsync;
    req->timeouts = ctx_it->second.timeouts;
    g_word_filter_requests.emplace(id, std::move(req));
    LOG_INFO(Lib_NpUtility, "id={} titleCtxId={} async={}", id, titleCtxId, isAsync);
    return id;
}

s32 PS4_SYSV_ABI
sceNpWordFilterCreateAsyncRequest(OrbisNpWordFilterTitleCtxId titleCtxId,
                                  const OrbisNpWordFilterCreateAsyncRequestParameter* param) {
    if (param == nullptr || param->size != sizeof(OrbisNpWordFilterCreateAsyncRequestParameter)) {
        return ORBIS_NP_COMMUNITY_ERROR_INVALID_ARGUMENT;
    }
    return CreateWordFilterRequest(titleCtxId, true);
}

s32 PS4_SYSV_ABI sceNpWordFilterCreateRequest(OrbisNpWordFilterTitleCtxId titleCtxId) {
    return CreateWordFilterRequest(titleCtxId, false);
}

static s32 CreateWordFilterTitleCtx(s32 userId, const OrbisNpId& selfNpId) {
    std::lock_guard lock(g_word_filter_mutex);
    if (static_cast<s32>(g_word_filter_title_ctxs.size()) >= ORBIS_NP_WORD_FILTER_MAX_CTX_NUM) {
        return ORBIS_NP_COMMUNITY_ERROR_TOO_MANY_OBJECTS;
    }
    const OrbisNpWordFilterTitleCtxId id = g_word_filter_next_ctx_id++;
    g_word_filter_title_ctxs.emplace(id,
                                     WordFilterTitleCtx{.userId = userId, .selfNpId = selfNpId});
    LOG_INFO(Lib_NpUtility, "id={} userId={} onlineId='{}'", id, userId,
             OnlineIdView(selfNpId.handle));
    return id;
}

s32 PS4_SYSV_ABI sceNpWordFilterCreateTitleCtx(const OrbisNpId* selfNpId) {
    if (selfNpId == nullptr) {
        return ORBIS_NP_COMMUNITY_ERROR_INSUFFICIENT_ARGUMENT;
    }
    const s32 userId = NpHandler::GetInstance().GetUserIdByOnlineId(selfNpId->handle);
    return CreateWordFilterTitleCtx(userId, *selfNpId);
}

s32 PS4_SYSV_ABI sceNpWordFilterCreateTitleCtxA(UserService::OrbisUserServiceUserId userId) {
    return CreateWordFilterTitleCtx(userId, NpHandler::GetInstance().GetNpId(userId));
}

s32 PS4_SYSV_ABI sceNpWordFilterDeleteRequest(OrbisNpWordFilterRequestId reqId) {
    std::shared_ptr<WordFilterRequestCtx> req;
    {
        std::lock_guard lock(g_word_filter_mutex);
        const auto it = g_word_filter_requests.find(reqId);
        if (it == g_word_filter_requests.end()) {
            return ORBIS_NP_COMMUNITY_ERROR_INVALID_ID;
        }
        req = it->second;
        g_word_filter_requests.erase(it);
    }
    {
        std::lock_guard lock(req->mutex);
        req->aborted = true;
    }
    req->SetResult(ORBIS_NP_COMMUNITY_ERROR_ABORTED);
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpWordFilterDeleteTitleCtx(OrbisNpWordFilterTitleCtxId titleCtxId) {
    std::lock_guard lock(g_word_filter_mutex);
    if (!g_word_filter_title_ctxs.contains(titleCtxId)) {
        return ORBIS_NP_COMMUNITY_ERROR_INVALID_ID;
    }
    for (auto it = g_word_filter_requests.begin(); it != g_word_filter_requests.end();) {
        if (it->second->titleCtxId == titleCtxId) {
            {
                std::lock_guard req_lock(it->second->mutex);
                it->second->aborted = true;
            }
            it->second->SetResult(ORBIS_NP_COMMUNITY_ERROR_ABORTED);
            it = g_word_filter_requests.erase(it);
        } else {
            ++it;
        }
    }
    g_word_filter_title_ctxs.erase(titleCtxId);
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpWordFilterPollAsync(OrbisNpWordFilterRequestId reqId, s32* result) {
    if (result == nullptr) {
        return ORBIS_NP_COMMUNITY_ERROR_INVALID_ARGUMENT;
    }
    const auto req = GetWordFilterRequest(reqId);
    if (!req || !req->isAsync) {
        return ORBIS_NP_COMMUNITY_ERROR_INVALID_ID;
    }
    std::lock_guard lock(req->mutex);
    if (!req->result.has_value()) {
        return ORBIS_NP_WORD_FILTER_POLL_ASYNC_RET_RUNNING;
    }
    *result = *req->result;
    return ORBIS_NP_WORD_FILTER_POLL_ASYNC_RET_FINISHED;
}

s32 PS4_SYSV_ABI sceNpWordFilterSanitizeComment(OrbisNpWordFilterRequestId reqId,
                                                const char* comment, char* sanitizedComment,
                                                void* option) {
    // Replace nono word with non-nono word
    if (comment == nullptr || sanitizedComment == nullptr) {
        return ORBIS_NP_COMMUNITY_ERROR_INSUFFICIENT_ARGUMENT;
    }
    if (option != nullptr) {
        return ORBIS_NP_COMMUNITY_ERROR_INVALID_ARGUMENT;
    }
    const size_t length = strnlen(comment, ORBIS_NP_WORD_FILTER_COMMENT_MAX_LENGTH + 1);
    if (length > ORBIS_NP_WORD_FILTER_COMMENT_MAX_LENGTH) {
        return ORBIS_NP_COMMUNITY_ERROR_INVALID_ARGUMENT;
    }
    const auto req = GetWordFilterRequest(reqId);
    if (!req) {
        return ORBIS_NP_COMMUNITY_ERROR_INVALID_ID;
    }
    const s32 result = StartWordFilterRequest(req);
    if (result < 0) {
        return result;
    }
    // Insert shadnet request for word replacement, store as sanitizedComment
    // Copy it over and process completion or failure.
    // Invalid response would return ORBIS_NP_COMMUNITY_ERROR_BAD_RESPONSE
    std::memcpy(sanitizedComment, comment, length + 1);
    LOG_INFO(Lib_NpUtility, "reqId={} len={}", reqId, length);
    return CompleteWordFilterRequest(req, ORBIS_OK);
}

s32 PS4_SYSV_ABI sceNpWordFilterSetTimeout(s32 id, s32 resolveRetry, u32 resolveTimeout,
                                           u32 connTimeout, u32 sendTimeout, u32 recvTimeout) {
    if (resolveRetry < 0 || (resolveTimeout != 0 && resolveTimeout < 1'000'000) ||
        (connTimeout != 0 && connTimeout < 10'000'000) ||
        (sendTimeout != 0 && sendTimeout < 10'000'000) ||
        (recvTimeout != 0 && recvTimeout < 10'000'000) ||
        (resolveRetry == 0 && resolveTimeout == 0 && connTimeout == 0 && sendTimeout == 0 &&
         recvTimeout == 0)) {
        return ORBIS_NP_COMMUNITY_ERROR_INVALID_ARGUMENT;
    }
    const LookupTimeouts timeouts{
        .resolveRetry = resolveRetry,
        .resolveTimeout = resolveTimeout,
        .connTimeout = connTimeout,
        .sendTimeout = sendTimeout,
        .recvTimeout = recvTimeout,
    };
    std::lock_guard lock(g_word_filter_mutex);
    if (auto ctx_it = g_word_filter_title_ctxs.find(id); ctx_it != g_word_filter_title_ctxs.end()) {
        ctx_it->second.timeouts = timeouts;
        return ORBIS_OK;
    }
    if (auto req_it = g_word_filter_requests.find(id); req_it != g_word_filter_requests.end()) {
        std::lock_guard req_lock(req_it->second->mutex);
        req_it->second->timeouts = timeouts;
        return ORBIS_OK;
    }
    return ORBIS_NP_COMMUNITY_ERROR_INVALID_ID;
}

s32 PS4_SYSV_ABI sceNpWordFilterWaitAsync(OrbisNpWordFilterRequestId reqId, s32* result) {
    if (result == nullptr) {
        return ORBIS_NP_COMMUNITY_ERROR_INVALID_ARGUMENT;
    }
    const auto req = GetWordFilterRequest(reqId);
    if (!req || !req->isAsync) {
        return ORBIS_NP_COMMUNITY_ERROR_INVALID_ID;
    }
    *result = req->Wait();
    return ORBIS_OK;
}

void RegisterLib(HleModuleDefinition& module) {
    auto& libSceNpUtility = module.AddLibrary("libSceNpUtility", 1, "libSceNpUtility");
    auto& libSceNpUtilityCompat = module.AddLibrary("libSceNpUtilityCompat", 1, "libSceNpUtility");
    LIB_FUNCTION(libSceNpUtility, "Y797Sw9-jqY", sceNpAppInfoIntAbortRequest);
    LIB_FUNCTION(libSceNpUtility, "UUhI+IUMrcE", sceNpAppInfoIntCheckAvailability);
    LIB_FUNCTION(libSceNpUtility, "ASonnwltwEk", sceNpAppInfoIntCheckAvailabilityA);
    LIB_FUNCTION(libSceNpUtility, "jXx0+2Wd1q8", sceNpAppInfoIntCheckAvailabilityAll);
    LIB_FUNCTION(libSceNpUtility, "f1OwQ7jdqn0", sceNpAppInfoIntCheckAvailabilityAllA);
    LIB_FUNCTION(libSceNpUtility, "1mfDBl40Dms", sceNpAppInfoIntCheckServiceAvailability);
    LIB_FUNCTION(libSceNpUtility, "XAmDowAQhFs", sceNpAppInfoIntCheckServiceAvailabilityA);
    LIB_FUNCTION(libSceNpUtility, "BaihFa8LBw0", sceNpAppInfoIntCheckServiceAvailabilityAll);
    LIB_FUNCTION(libSceNpUtility, "JcqdKidhuK0", sceNpAppInfoIntCheckServiceAvailabilityAllA);
    LIB_FUNCTION(libSceNpUtility, "cXpyESo49ko", sceNpAppInfoIntCreateRequest);
    LIB_FUNCTION(libSceNpUtility, "pRgpBtHx8P4", sceNpAppInfoIntDestroyRequest);
    LIB_FUNCTION(libSceNpUtility, "s9+zoKE8cBA", sceNpAppInfoIntFinalize);
    LIB_FUNCTION(libSceNpUtility, "l6Dl+2zlua0", sceNpAppInfoIntInitialize);
    LIB_FUNCTION(libSceNpUtility, "OHCO6MMFvdQ", sceNpAppLaunchLink2IntAbortRequest);
    LIB_FUNCTION(libSceNpUtility, "B6IXdHGBL-g", sceNpAppLaunchLink2IntCreateRequest);
    LIB_FUNCTION(libSceNpUtility, "0H0JBpVp03o", sceNpAppLaunchLink2IntDestroyRequest);
    LIB_FUNCTION(libSceNpUtility, "FWonlDV6d5k", sceNpAppLaunchLink2IntFinalize);
    LIB_FUNCTION(libSceNpUtility, "PdYx470F6B8", sceNpAppLaunchLink2IntGetCompatibleTitleIdList);
    LIB_FUNCTION(libSceNpUtility, "tesM6ViaX6M", sceNpAppLaunchLink2IntGetCompatibleTitleIdNum);
    LIB_FUNCTION(libSceNpUtility, "DK6xpBP1gxw", sceNpAppLaunchLink2IntInitialize);
    LIB_FUNCTION(libSceNpUtility, "AQV4A8YFx44", sceNpAppLaunchLinkIntAbortRequest);
    LIB_FUNCTION(libSceNpUtility, "9YhwG4DhwtU", sceNpAppLaunchLinkIntCreateRequest);
    LIB_FUNCTION(libSceNpUtility, "-8Wn4YKZLMM", sceNpAppLaunchLinkIntDestroyRequest);
    LIB_FUNCTION(libSceNpUtility, "TnQqJsyek5o", sceNpAppLaunchLinkIntFinalize);
    LIB_FUNCTION(libSceNpUtility, "GB7Fhk5SUaA", sceNpAppLaunchLinkIntGetCompatibleTitleIdList);
    LIB_FUNCTION(libSceNpUtility, "X4elOoiAtB4", sceNpAppLaunchLinkIntGetCompatibleTitleIdNum);
    LIB_FUNCTION(libSceNpUtility, "1F4yweQoqgg", sceNpAppLaunchLinkIntInitialize);
    LIB_FUNCTION(libSceNpUtility, "kvdMF48mB3Y", sceNpBandwidthTestAbort);
    LIB_FUNCTION(libSceNpUtility, "DWWW02MbKdk", sceNpBandwidthTestDownloadOnlyInitStart);
    LIB_FUNCTION(libSceNpUtility, "BYIZGKm6bO4", sceNpBandwidthTestGetStatus);
    LIB_FUNCTION(libSceNpUtility, "jktww3yJXnc", sceNpBandwidthTestInitStart);
    LIB_FUNCTION(libSceNpUtility, "hqzi1IHdQQQ", sceNpBandwidthTestInitStartDownload);
    LIB_FUNCTION(libSceNpUtility, "mA0zsbqm+kA", sceNpBandwidthTestInitStartUpload);
    LIB_FUNCTION(libSceNpUtility, "pLr1fEQS1z8", sceNpBandwidthTestShutdown);
    LIB_FUNCTION(libSceNpUtility, "tyArYWj+1QE", sceNpBandwidthTestShutdownWithDetailedInfo);
    LIB_FUNCTION(libSceNpUtility, "oXOyqxO8dX8", sceNpBandwidthTestUploadOnlyInitStart);
    LIB_FUNCTION(libSceNpUtility, "eYz4v5Uek9U", sceNpLookupAbortRequest);
    LIB_FUNCTION(libSceNpUtility, "JA4+sS39GMs", sceNpLookupCreateAsyncRequest);
    LIB_FUNCTION(libSceNpUtility, "iQr9UxPHUFs", sceNpLookupCreateRequest);
    LIB_FUNCTION(libSceNpUtility, "8533Q+LU7EQ", sceNpLookupCreateTitleCtx);
    LIB_FUNCTION(libSceNpUtility, "vT9xhqPO6+0", sceNpLookupCreateTitleCtxA);
    LIB_FUNCTION(libSceNpUtility, "wLaxchvEEnk", sceNpLookupDeleteRequest);
    LIB_FUNCTION(libSceNpUtility, "mtqDK9zkoIE", sceNpLookupDeleteTitleCtx);
    LIB_FUNCTION(libSceNpUtility, "1O96muPzhgU", sceNpLookupNetAbortRequest);
    LIB_FUNCTION(libSceNpUtility, "N0iF180VjGk", sceNpLookupNetCensorComment);
    LIB_FUNCTION(libSceNpUtility, "UI5t6Rx6s5I", sceNpLookupNetConvertJidToNpId);
    LIB_FUNCTION(libSceNpUtility, "ieROYX4vspk", sceNpLookupNetConvertNpIdToJid);
    LIB_FUNCTION(libSceNpUtility, "KUIRsku7EPk", sceNpLookupNetCreateRequest);
    LIB_FUNCTION(libSceNpUtility, "8DPEdJh9RkE", sceNpLookupNetCreateTitleCtx);
    LIB_FUNCTION(libSceNpUtility, "HL-venrRcnQ", sceNpLookupNetDeleteRequest);
    LIB_FUNCTION(libSceNpUtility, "dxpUx7z9StY", sceNpLookupNetDeleteTitleCtx);
    LIB_FUNCTION(libSceNpUtility, "zVZE+fAhgFY", sceNpLookupNetInit);
    LIB_FUNCTION(libSceNpUtility, "DiUk6-mq--0", sceNpLookupNetInitWithFunctionPointer);
    LIB_FUNCTION(libSceNpUtility, "cpnwZeVIq8E", sceNpLookupNetInitWithMemoryPool);
    LIB_FUNCTION(libSceNpUtility, "ZXlTj9RRCFo", sceNpLookupNetIsInit);
    LIB_FUNCTION(libSceNpUtility, "2nEVmFiV6OI", sceNpLookupNetNpId);
    LIB_FUNCTION(libSceNpUtility, "jJH2P7KA4XU", sceNpLookupNetSanitizeComment);
    LIB_FUNCTION(libSceNpUtility, "NWtf77WCXJs", sceNpLookupNetSetTimeout);
    LIB_FUNCTION(libSceNpUtility, "Dbd5BY0QjG0", sceNpLookupNetTerm);
    LIB_FUNCTION(libSceNpUtility, "T6tnM1Uti4g", sceNpLookupNpId);
    LIB_FUNCTION(libSceNpUtility, "V4EVrruHuy8", sceNpLookupPollAsync);
    LIB_FUNCTION(libSceNpUtility, "0MV72WO7V34", sceNpLookupSetTimeout);
    LIB_FUNCTION(libSceNpUtility, "YX9dAus6baE", sceNpLookupWaitAsync);
    LIB_FUNCTION(libSceNpUtility, "Kq+ftR9LHlE", sceNpServiceChecker2IntAbortRequest);
    LIB_FUNCTION(libSceNpUtility, "IG1Kd+k6U3s", sceNpServiceChecker2IntCreateRequest);
    LIB_FUNCTION(libSceNpUtility, "hBsBswrAiGM", sceNpServiceChecker2IntDestroyRequest);
    LIB_FUNCTION(libSceNpUtility, "cvZrmlSlwn8", sceNpServiceChecker2IntFinalize);
    LIB_FUNCTION(libSceNpUtility, "aUgLCb3pSOo", sceNpServiceChecker2IntGetServiceAvailability);
    LIB_FUNCTION(libSceNpUtility, "Yp2yK5YXb78", sceNpServiceChecker2IntGetServiceAvailabilityA);
    LIB_FUNCTION(libSceNpUtility, "-Afi-JoRZ-U", sceNpServiceChecker2IntInitialize);
    LIB_FUNCTION(libSceNpUtility, "ukBq62OPAYA", sceNpServiceChecker2IntIsSetServiceType);
    LIB_FUNCTION(libSceNpUtility, "waeEzwwYfZY", sceNpServiceCheckerIntAbortRequest);
    LIB_FUNCTION(libSceNpUtility, "YLXt-vGw4Kg", sceNpServiceCheckerIntCreateRequest);
    LIB_FUNCTION(libSceNpUtility, "85ZWdzWYgas", sceNpServiceCheckerIntDestroyRequest);
    LIB_FUNCTION(libSceNpUtility, "LSQ3xApEoxY", sceNpServiceCheckerIntFinalize);
    LIB_FUNCTION(libSceNpUtility, "wIX00Brskoc", sceNpServiceCheckerIntGetAvailability);
    LIB_FUNCTION(libSceNpUtility, "MjOFdwXYRKY", sceNpServiceCheckerIntGetAvailabilityList);
    LIB_FUNCTION(libSceNpUtility, "rT9Yk55JGho", sceNpServiceCheckerIntInitialize);
    LIB_FUNCTION(libSceNpUtility, "az7fl9snOqw", sceNpServiceCheckerIntIsCached);
    LIB_FUNCTION(libSceNpUtility, "rei4kjOSiyc", sceNpTitleMetadataIntAbortRequest);
    LIB_FUNCTION(libSceNpUtility, "A1XQslLAA-Y", sceNpTitleMetadataIntCreateRequest);
    LIB_FUNCTION(libSceNpUtility, "tynva-9jrtI", sceNpTitleMetadataIntDeleteRequest);
    LIB_FUNCTION(libSceNpUtility, "-McDhX8tnWE", sceNpTitleMetadataIntGetInfo);
    LIB_FUNCTION(libSceNpUtility, "LXHkrCV453o", sceNpTitleMetadataIntGetNpTitleId);
    LIB_FUNCTION(libSceNpUtility, "W6iWw8aUQtA", sceNpUtilityInit);
    LIB_FUNCTION(libSceNpUtility, "M5Jyo9TKYPI", sceNpUtilityTerm);
    LIB_FUNCTION(libSceNpUtility, "rAOOqDAxBIk", sceNpWordFilterAbortRequest);
    LIB_FUNCTION(libSceNpUtility, "1dMndqL-QgE", sceNpWordFilterCensorComment);
    LIB_FUNCTION(libSceNpUtility, "IEB+vgVoQbw", sceNpWordFilterCreateAsyncRequest);
    LIB_FUNCTION(libSceNpUtility, "iCq5xW5KQW4", sceNpWordFilterCreateRequest);
    LIB_FUNCTION(libSceNpUtility, "r9BgI0PfJZg", sceNpWordFilterCreateTitleCtx);
    LIB_FUNCTION(libSceNpUtility, "6p9jvljuvsw", sceNpWordFilterCreateTitleCtxA);
    LIB_FUNCTION(libSceNpUtility, "PYFS1H70bDs", sceNpWordFilterDeleteRequest);
    LIB_FUNCTION(libSceNpUtility, "t0P5z5yuFPA", sceNpWordFilterDeleteTitleCtx);
    LIB_FUNCTION(libSceNpUtility, "ur5SShyG0dk", sceNpWordFilterPollAsync);
    LIB_FUNCTION(libSceNpUtility, "Jj4mkpFO2gE", sceNpWordFilterSanitizeComment);
    LIB_FUNCTION(libSceNpUtility, "Fa4dVWgmffk", sceNpWordFilterSetTimeout);
    LIB_FUNCTION(libSceNpUtility, "87ivWj5yKzg", sceNpWordFilterWaitAsync);
    LIB_FUNCTION(libSceNpUtilityCompat, "8533Q+LU7EQ", sceNpLookupCreateTitleCtx);
    LIB_FUNCTION(libSceNpUtilityCompat, "T6tnM1Uti4g", sceNpLookupNpId);
    LIB_FUNCTION(libSceNpUtilityCompat, "r9BgI0PfJZg", sceNpWordFilterCreateTitleCtx);
};

} // namespace Libraries::Np::NpUtility
