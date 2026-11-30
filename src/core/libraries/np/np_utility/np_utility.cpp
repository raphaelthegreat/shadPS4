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
    module.AddExports(
        "libSceNpUtility", 1, "libSceNpUtility",
        Hle::Export::Func<&sceNpAppInfoIntAbortRequest, "Y797Sw9-jqY">,
        Hle::Export::Func<&sceNpAppInfoIntCheckAvailability, "UUhI+IUMrcE">,
        Hle::Export::Func<&sceNpAppInfoIntCheckAvailabilityA, "ASonnwltwEk">,
        Hle::Export::Func<&sceNpAppInfoIntCheckAvailabilityAll, "jXx0+2Wd1q8">,
        Hle::Export::Func<&sceNpAppInfoIntCheckAvailabilityAllA, "f1OwQ7jdqn0">,
        Hle::Export::Func<&sceNpAppInfoIntCheckServiceAvailability, "1mfDBl40Dms">,
        Hle::Export::Func<&sceNpAppInfoIntCheckServiceAvailabilityA, "XAmDowAQhFs">,
        Hle::Export::Func<&sceNpAppInfoIntCheckServiceAvailabilityAll, "BaihFa8LBw0">,
        Hle::Export::Func<&sceNpAppInfoIntCheckServiceAvailabilityAllA, "JcqdKidhuK0">,
        Hle::Export::Func<&sceNpAppInfoIntCreateRequest, "cXpyESo49ko">,
        Hle::Export::Func<&sceNpAppInfoIntDestroyRequest, "pRgpBtHx8P4">,
        Hle::Export::Func<&sceNpAppInfoIntFinalize, "s9+zoKE8cBA">,
        Hle::Export::Func<&sceNpAppInfoIntInitialize, "l6Dl+2zlua0">,
        Hle::Export::Func<&sceNpAppLaunchLink2IntAbortRequest, "OHCO6MMFvdQ">,
        Hle::Export::Func<&sceNpAppLaunchLink2IntCreateRequest, "B6IXdHGBL-g">,
        Hle::Export::Func<&sceNpAppLaunchLink2IntDestroyRequest, "0H0JBpVp03o">,
        Hle::Export::Func<&sceNpAppLaunchLink2IntFinalize, "FWonlDV6d5k">,
        Hle::Export::Func<&sceNpAppLaunchLink2IntGetCompatibleTitleIdList, "PdYx470F6B8">,
        Hle::Export::Func<&sceNpAppLaunchLink2IntGetCompatibleTitleIdNum, "tesM6ViaX6M">,
        Hle::Export::Func<&sceNpAppLaunchLink2IntInitialize, "DK6xpBP1gxw">,
        Hle::Export::Func<&sceNpAppLaunchLinkIntAbortRequest, "AQV4A8YFx44">,
        Hle::Export::Func<&sceNpAppLaunchLinkIntCreateRequest, "9YhwG4DhwtU">,
        Hle::Export::Func<&sceNpAppLaunchLinkIntDestroyRequest, "-8Wn4YKZLMM">,
        Hle::Export::Func<&sceNpAppLaunchLinkIntFinalize, "TnQqJsyek5o">,
        Hle::Export::Func<&sceNpAppLaunchLinkIntGetCompatibleTitleIdList, "GB7Fhk5SUaA">,
        Hle::Export::Func<&sceNpAppLaunchLinkIntGetCompatibleTitleIdNum, "X4elOoiAtB4">,
        Hle::Export::Func<&sceNpAppLaunchLinkIntInitialize, "1F4yweQoqgg">,
        Hle::Export::Func<&sceNpBandwidthTestAbort, "kvdMF48mB3Y">,
        Hle::Export::Func<&sceNpBandwidthTestDownloadOnlyInitStart, "DWWW02MbKdk">,
        Hle::Export::Func<&sceNpBandwidthTestGetStatus, "BYIZGKm6bO4">,
        Hle::Export::Func<&sceNpBandwidthTestInitStart, "jktww3yJXnc">,
        Hle::Export::Func<&sceNpBandwidthTestInitStartDownload, "hqzi1IHdQQQ">,
        Hle::Export::Func<&sceNpBandwidthTestInitStartUpload, "mA0zsbqm+kA">,
        Hle::Export::Func<&sceNpBandwidthTestShutdown, "pLr1fEQS1z8">,
        Hle::Export::Func<&sceNpBandwidthTestShutdownWithDetailedInfo, "tyArYWj+1QE">,
        Hle::Export::Func<&sceNpBandwidthTestUploadOnlyInitStart, "oXOyqxO8dX8">,
        Hle::Export::Func<&sceNpLookupAbortRequest, "eYz4v5Uek9U">,
        Hle::Export::Func<&sceNpLookupCreateAsyncRequest, "JA4+sS39GMs">,
        Hle::Export::Func<&sceNpLookupCreateRequest, "iQr9UxPHUFs">,
        Hle::Export::Func<&sceNpLookupCreateTitleCtx, "8533Q+LU7EQ">,
        Hle::Export::Func<&sceNpLookupCreateTitleCtxA, "vT9xhqPO6+0">,
        Hle::Export::Func<&sceNpLookupDeleteRequest, "wLaxchvEEnk">,
        Hle::Export::Func<&sceNpLookupDeleteTitleCtx, "mtqDK9zkoIE">,
        Hle::Export::Func<&sceNpLookupNetAbortRequest, "1O96muPzhgU">,
        Hle::Export::Func<&sceNpLookupNetCensorComment, "N0iF180VjGk">,
        Hle::Export::Func<&sceNpLookupNetConvertJidToNpId, "UI5t6Rx6s5I">,
        Hle::Export::Func<&sceNpLookupNetConvertNpIdToJid, "ieROYX4vspk">,
        Hle::Export::Func<&sceNpLookupNetCreateRequest, "KUIRsku7EPk">,
        Hle::Export::Func<&sceNpLookupNetCreateTitleCtx, "8DPEdJh9RkE">,
        Hle::Export::Func<&sceNpLookupNetDeleteRequest, "HL-venrRcnQ">,
        Hle::Export::Func<&sceNpLookupNetDeleteTitleCtx, "dxpUx7z9StY">,
        Hle::Export::Func<&sceNpLookupNetInit, "zVZE+fAhgFY">,
        Hle::Export::Func<&sceNpLookupNetInitWithFunctionPointer, "DiUk6-mq--0">,
        Hle::Export::Func<&sceNpLookupNetInitWithMemoryPool, "cpnwZeVIq8E">,
        Hle::Export::Func<&sceNpLookupNetIsInit, "ZXlTj9RRCFo">,
        Hle::Export::Func<&sceNpLookupNetNpId, "2nEVmFiV6OI">,
        Hle::Export::Func<&sceNpLookupNetSanitizeComment, "jJH2P7KA4XU">,
        Hle::Export::Func<&sceNpLookupNetSetTimeout, "NWtf77WCXJs">,
        Hle::Export::Func<&sceNpLookupNetTerm, "Dbd5BY0QjG0">,
        Hle::Export::Func<&sceNpLookupNpId, "T6tnM1Uti4g">,
        Hle::Export::Func<&sceNpLookupPollAsync, "V4EVrruHuy8">,
        Hle::Export::Func<&sceNpLookupSetTimeout, "0MV72WO7V34">,
        Hle::Export::Func<&sceNpLookupWaitAsync, "YX9dAus6baE">,
        Hle::Export::Func<&sceNpServiceChecker2IntAbortRequest, "Kq+ftR9LHlE">);

    module.AddExports(
        "libSceNpUtility", 1, "libSceNpUtility",
        Hle::Export::Func<&sceNpServiceChecker2IntCreateRequest, "IG1Kd+k6U3s">,
        Hle::Export::Func<&sceNpServiceChecker2IntDestroyRequest, "hBsBswrAiGM">,
        Hle::Export::Func<&sceNpServiceChecker2IntFinalize, "cvZrmlSlwn8">,
        Hle::Export::Func<&sceNpServiceChecker2IntGetServiceAvailability, "aUgLCb3pSOo">,
        Hle::Export::Func<&sceNpServiceChecker2IntGetServiceAvailabilityA, "Yp2yK5YXb78">,
        Hle::Export::Func<&sceNpServiceChecker2IntInitialize, "-Afi-JoRZ-U">,
        Hle::Export::Func<&sceNpServiceChecker2IntIsSetServiceType, "ukBq62OPAYA">,
        Hle::Export::Func<&sceNpServiceCheckerIntAbortRequest, "waeEzwwYfZY">,
        Hle::Export::Func<&sceNpServiceCheckerIntCreateRequest, "YLXt-vGw4Kg">,
        Hle::Export::Func<&sceNpServiceCheckerIntDestroyRequest, "85ZWdzWYgas">,
        Hle::Export::Func<&sceNpServiceCheckerIntFinalize, "LSQ3xApEoxY">,
        Hle::Export::Func<&sceNpServiceCheckerIntGetAvailability, "wIX00Brskoc">,
        Hle::Export::Func<&sceNpServiceCheckerIntGetAvailabilityList, "MjOFdwXYRKY">,
        Hle::Export::Func<&sceNpServiceCheckerIntInitialize, "rT9Yk55JGho">,
        Hle::Export::Func<&sceNpServiceCheckerIntIsCached, "az7fl9snOqw">,
        Hle::Export::Func<&sceNpTitleMetadataIntAbortRequest, "rei4kjOSiyc">,
        Hle::Export::Func<&sceNpTitleMetadataIntCreateRequest, "A1XQslLAA-Y">,
        Hle::Export::Func<&sceNpTitleMetadataIntDeleteRequest, "tynva-9jrtI">,
        Hle::Export::Func<&sceNpTitleMetadataIntGetInfo, "-McDhX8tnWE">,
        Hle::Export::Func<&sceNpTitleMetadataIntGetNpTitleId, "LXHkrCV453o">,
        Hle::Export::Func<&sceNpUtilityInit, "W6iWw8aUQtA">,
        Hle::Export::Func<&sceNpUtilityTerm, "M5Jyo9TKYPI">,
        Hle::Export::Func<&sceNpWordFilterAbortRequest, "rAOOqDAxBIk">,
        Hle::Export::Func<&sceNpWordFilterCensorComment, "1dMndqL-QgE">,
        Hle::Export::Func<&sceNpWordFilterCreateAsyncRequest, "IEB+vgVoQbw">,
        Hle::Export::Func<&sceNpWordFilterCreateRequest, "iCq5xW5KQW4">,
        Hle::Export::Func<&sceNpWordFilterCreateTitleCtx, "r9BgI0PfJZg">,
        Hle::Export::Func<&sceNpWordFilterCreateTitleCtxA, "6p9jvljuvsw">,
        Hle::Export::Func<&sceNpWordFilterDeleteRequest, "PYFS1H70bDs">,
        Hle::Export::Func<&sceNpWordFilterDeleteTitleCtx, "t0P5z5yuFPA">,
        Hle::Export::Func<&sceNpWordFilterPollAsync, "ur5SShyG0dk">,
        Hle::Export::Func<&sceNpWordFilterSanitizeComment, "Jj4mkpFO2gE">,
        Hle::Export::Func<&sceNpWordFilterSetTimeout, "Fa4dVWgmffk">,
        Hle::Export::Func<&sceNpWordFilterWaitAsync, "87ivWj5yKzg">);

    module.AddExports("libSceNpUtilityCompat", 1, "libSceNpUtility",
                      Hle::Export::Func<&sceNpLookupCreateTitleCtx, "8533Q+LU7EQ">,
                      Hle::Export::Func<&sceNpLookupNpId, "T6tnM1Uti4g">,
                      Hle::Export::Func<&sceNpWordFilterCreateTitleCtx, "r9BgI0PfJZg">);
};

} // namespace Libraries::Np::NpUtility
