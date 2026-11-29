// SPDX-FileCopyrightText: Copyright 2024 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include "common/logging/log.h"
#include "core/libraries/error_codes.h"
#include "core/libraries/libs.h"
#include "core/libraries/network/http.h"
#include "core/libraries/network/http2.h"

#include <map>
#include <mutex>

namespace Libraries::Http2 {

std::mutex g_http2_mutex;
std::map<s32, s32> requests_to_connections{};

s32 PS4_SYSV_ABI sceHttp2AbortRequest(s32 req_id) {
    LOG_ERROR(Lib_Http2, "(STUBBED) called");
    s32 result = Libraries::Http::sceHttpAbortRequest(req_id);
    if (result < 0) {
        LOG_ERROR(Lib_Http2, "Failed to get abort HTTP request, error = {:#x}", result);
    }
    return result;
}

s32 PS4_SYSV_ABI sceHttp2AddCookie() {
    LOG_ERROR(Lib_Http2, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHttp2AddRequestHeader(s32 template_or_req_id, const char* name,
                                          const char* value, u32 mode) {
    LOG_ERROR(Lib_Http2, "(STUBBED) called");
    s32 result = Libraries::Http::sceHttpAddRequestHeader(template_or_req_id, name, value, mode);
    if (result < 0) {
        LOG_ERROR(Lib_Http2, "Failed to add HTTP response header, error = {:#x}", result);
    }
    return result;
}

s32 PS4_SYSV_ABI sceHttp2AuthCacheFlush() {
    LOG_ERROR(Lib_Http2, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHttp2CookieExport() {
    LOG_ERROR(Lib_Http2, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHttp2CookieFlush() {
    LOG_ERROR(Lib_Http2, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHttp2CookieImport() {
    LOG_ERROR(Lib_Http2, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHttp2CreateCookieBox() {
    LOG_ERROR(Lib_Http2, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHttp2CreateRequestWithURL(s32 tmpl_id, const char* method, const char* url,
                                              u64 content_length) {
    LOG_ERROR(Lib_Http2, "(STUBBED) called");
    std::lock_guard<std::mutex> lock(g_http2_mutex);
    // Http1 has a connection thing to go through first
    s32 conn_id = Libraries::Http::sceHttpCreateConnectionWithURL(tmpl_id, url, true);
    if (conn_id < 0) {
        LOG_ERROR(Lib_Http2, "Failed to create HTTP connection, error = {:#x}", conn_id);
        return conn_id;
    }
    s32 req_id =
        Libraries::Http::sceHttpCreateRequestWithURL2(conn_id, method, url, content_length);
    if (req_id < 0) {
        LOG_ERROR(Lib_Http2, "Failed to create HTTP request, error = {:#x}", req_id);
        const s32 del_result = Libraries::Http::sceHttpDeleteConnection(conn_id);
        if (del_result < 0) {
            LOG_ERROR(Lib_Http2, "Failed to clean up HTTP connection {}, error = {:#x}", conn_id,
                      del_result);
        }
        return req_id;
    }
    requests_to_connections[req_id] = conn_id;
    return req_id;
}

s32 PS4_SYSV_ABI sceHttp2CreateTemplate(s32 ctx_id, const char* user_agent, s32 http_ver,
                                        s32 auto_proxy_conf) {
    LOG_ERROR(Lib_Http2, "(STUBBED) called");
    s32 tmpl_id =
        Libraries::Http::sceHttpCreateTemplate(ctx_id, user_agent, http_ver, auto_proxy_conf);
    if (tmpl_id < 0) {
        LOG_ERROR(Lib_Http2, "Failed to create HTTP template, error = {:#x}", tmpl_id);
    }
    return tmpl_id;
}

s32 PS4_SYSV_ABI sceHttp2DeleteCookieBox() {
    LOG_ERROR(Lib_Http2, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHttp2DeleteRequest(s32 req_id) {
    LOG_ERROR(Lib_Http2, "(STUBBED) called");
    std::lock_guard<std::mutex> lock(g_http2_mutex);
    const s32 result = Libraries::Http::sceHttpDeleteRequest(req_id);
    if (result < 0) {
        LOG_ERROR(Lib_Http2, "Failed to delete HTTP request, error = {:#x}", result);
        return result;
    }
    const auto it = requests_to_connections.find(req_id);
    if (it == requests_to_connections.end()) {
        LOG_DEBUG(Lib_Http2, "No connection tracked for request {}", req_id);
        return ORBIS_OK;
    }
    const s32 conn_id = it->second;
    requests_to_connections.erase(it);

    const s32 conn_result = Libraries::Http::sceHttpDeleteConnection(conn_id);
    if (conn_result < 0) {

        LOG_ERROR(Lib_Http2, "Failed to delete HTTP connection, error = {:#x}", conn_result);
        return conn_result;
    }
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHttp2DeleteTemplate(s32 tmpl_id) {
    LOG_ERROR(Lib_Http2, "(STUBBED) called");
    s32 result = Libraries::Http::sceHttpDeleteTemplate(tmpl_id);
    if (result < 0) {
        LOG_ERROR(Lib_Http2, "Failed to delete HTTP template, error = {:#x}", result);
    }
    return result;
}

s32 PS4_SYSV_ABI sceHttp2GetAllResponseHeaders(s32 req_id, char** header, u64* header_size) {
    LOG_ERROR(Lib_Http2, "(STUBBED) called");
    s32 result = Libraries::Http::sceHttpGetAllResponseHeaders(req_id, header, header_size);
    if (result < 0) {
        LOG_ERROR(Lib_Http2, "Failed to get HTTP response headers, error = {:#x}", result);
    }
    return result;
}

s32 PS4_SYSV_ABI sceHttp2GetAuthEnabled() {
    LOG_ERROR(Lib_Http2, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHttp2GetAutoRedirect() {
    LOG_ERROR(Lib_Http2, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHttp2GetCookie() {
    LOG_ERROR(Lib_Http2, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHttp2GetCookieBox() {
    LOG_ERROR(Lib_Http2, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHttp2GetCookieStats() {
    LOG_ERROR(Lib_Http2, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHttp2GetMemoryPoolStats() {
    LOG_ERROR(Lib_Http2, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHttp2GetResponseContentLength(s32 req_id, s32* result, u64* content_length) {
    LOG_ERROR(Lib_Http2, "(STUBBED) called");
    s32 res = Libraries::Http::sceHttpGetResponseContentLength(
        req_id, reinterpret_cast<int*>(result), content_length);
    if (res < 0) {
        LOG_ERROR(Lib_Http2, "Failed to get HTTP response content length, error = {:#x}", res);
    }
    return res;
}

s32 PS4_SYSV_ABI sceHttp2GetStatusCode(s32 req_id, s32* status_code) {
    LOG_ERROR(Lib_Http2, "(STUBBED) called");
    s32 result = Libraries::Http::sceHttpGetStatusCode(req_id, status_code);
    if (result < 0) {
        LOG_ERROR(Lib_Http2, "Failed to get HTTP status code, error = {:#x}", result);
    }
    return result;
}

s32 PS4_SYSV_ABI sceHttp2Init(s32 net_id, s32 ssl_id, u64 pool_size, s32 max_requests) {
    LOG_ERROR(Lib_Http2, "(DUMMY) called");
    s32 ctx_id = Libraries::Http::sceHttpInit(net_id, ssl_id, pool_size);
    if (ctx_id < 0) {
        LOG_ERROR(Lib_Http2, "Failed to init HTTP context, error = {:#x}", ctx_id);
    }
    return ctx_id;
}

s32 PS4_SYSV_ABI sceHttp2ReadData(s32 req_id, void* data, u64 size) {
    LOG_ERROR(Lib_Http2, "(STUBBED) called");
    s32 result = Libraries::Http::sceHttpReadData(req_id, data, size);
    if (result < 0) {
        LOG_ERROR(Lib_Http2, "Failed to read HTTP data, error = {:#x}", result);
    }
    return result;
}

s32 PS4_SYSV_ABI sceHttp2ReadDataAsync() {
    LOG_ERROR(Lib_Http2, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHttp2RedirectCacheFlush() {
    LOG_ERROR(Lib_Http2, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHttp2RemoveRequestHeader() {
    LOG_ERROR(Lib_Http2, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHttp2SendRequest(s32 req_id, const void* data, u64 size) {
    LOG_ERROR(Lib_Http2, "(STUBBED) called");
    s32 result = Libraries::Http::sceHttpSendRequest(req_id, data, size);
    if (result < 0) {
        LOG_ERROR(Lib_Http2, "Failed to send HTTP request, error = {:#x}", result);
    }
    return result;
}

s32 PS4_SYSV_ABI sceHttp2SendRequestAsync() {
    LOG_ERROR(Lib_Http2, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHttp2SetAuthEnabled() {
    LOG_ERROR(Lib_Http2, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHttp2SetAuthInfoCallback() {
    LOG_ERROR(Lib_Http2, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHttp2SetAutoRedirect() {
    LOG_ERROR(Lib_Http2, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHttp2SetConnectionWaitTimeOut() {
    LOG_ERROR(Lib_Http2, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHttp2SetConnectTimeOut() {
    LOG_ERROR(Lib_Http2, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHttp2SetCookieBox() {
    LOG_ERROR(Lib_Http2, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHttp2SetCookieMaxNum() {
    LOG_ERROR(Lib_Http2, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHttp2SetCookieMaxNumPerDomain() {
    LOG_ERROR(Lib_Http2, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHttp2SetCookieMaxSize() {
    LOG_ERROR(Lib_Http2, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHttp2SetCookieRecvCallback() {
    LOG_ERROR(Lib_Http2, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHttp2SetCookieSendCallback() {
    LOG_ERROR(Lib_Http2, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHttp2SetInflateGZIPEnabled() {
    LOG_ERROR(Lib_Http2, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHttp2SetMinSslVersion() {
    LOG_ERROR(Lib_Http2, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHttp2SetPreSendCallback(s32 template_id, OrbisHttp2PreSendCallback cb_func,
                                            void* user_arg) {
    LOG_ERROR(Lib_Http2, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHttp2SetRecvTimeOut() {
    LOG_ERROR(Lib_Http2, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHttp2SetRedirectCallback() {
    LOG_ERROR(Lib_Http2, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHttp2SetRequestContentLength(s32 req_id, u64 content_length) {
    LOG_ERROR(Lib_Http2, "(STUBBED) called");
    s32 result = Libraries::Http::sceHttpSetRequestContentLength(req_id, content_length);
    if (result < 0) {
        LOG_ERROR(Lib_Http2, "Failed to set HTTP request content length, error = {:#x}", result);
    }
    return result;
}

s32 PS4_SYSV_ABI sceHttp2SetResolveRetry() {
    LOG_ERROR(Lib_Http2, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHttp2SetResolveTimeOut() {
    LOG_ERROR(Lib_Http2, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHttp2SetSendTimeOut() {
    LOG_ERROR(Lib_Http2, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHttp2SetSslCallback() {
    LOG_ERROR(Lib_Http2, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHttp2SetTimeOut() {
    LOG_ERROR(Lib_Http2, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHttp2SslDisableOption() {
    LOG_ERROR(Lib_Http2, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHttp2SslEnableOption() {
    LOG_ERROR(Lib_Http2, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceHttp2Term(s32 ctx_id) {
    LOG_ERROR(Lib_Http2, "(STUBBED) called ctx_id={}", ctx_id);
    const s32 result = Libraries::Http::sceHttpTerm(ctx_id);
    if (result < 0) {
        LOG_ERROR(Lib_Http2, "Failed to terminate HTTP context {}, error = {:#x}", ctx_id, result);
    }
    return result;
}

s32 PS4_SYSV_ABI sceHttp2WaitAsync() {
    LOG_ERROR(Lib_Http2, "(STUBBED) called");
    return ORBIS_OK;
}

void RegisterLib(HleModuleDefinition& module) {
    auto& libSceHttp2 = module.AddLibrary("libSceHttp2", 1, "libSceHttp2");
    LIB_FUNCTION(libSceHttp2, "IZ-qjhRqvjk", sceHttp2AbortRequest);
    LIB_FUNCTION(libSceHttp2, "flPxnowtvWY", sceHttp2AddCookie);
    LIB_FUNCTION(libSceHttp2, "nrPfOE8TQu0", sceHttp2AddRequestHeader);
    LIB_FUNCTION(libSceHttp2, "WeuDjj5m4YU", sceHttp2AuthCacheFlush);
    LIB_FUNCTION(libSceHttp2, "JlFGR4v50Kw", sceHttp2CookieExport);
    LIB_FUNCTION(libSceHttp2, "5VlQSzXW-SQ", sceHttp2CookieFlush);
    LIB_FUNCTION(libSceHttp2, "B5ibZI5UlzU", sceHttp2CookieImport);
    LIB_FUNCTION(libSceHttp2, "N4UfjvWJsMw", sceHttp2CreateCookieBox);
    LIB_FUNCTION(libSceHttp2, "mmyOCxQMVYQ", sceHttp2CreateRequestWithURL);
    LIB_FUNCTION(libSceHttp2, "+wCt7fCijgk", sceHttp2CreateTemplate);
    LIB_FUNCTION(libSceHttp2, "O9ync3F-JVI", sceHttp2DeleteCookieBox);
    LIB_FUNCTION(libSceHttp2, "c8D9qIjo8EY", sceHttp2DeleteRequest);
    LIB_FUNCTION(libSceHttp2, "pDom5-078DA", sceHttp2DeleteTemplate);
    LIB_FUNCTION(libSceHttp2, "-rdXUi2XW90", sceHttp2GetAllResponseHeaders);
    LIB_FUNCTION(libSceHttp2, "m-OL13q8AI8", sceHttp2GetAuthEnabled);
    LIB_FUNCTION(libSceHttp2, "od5QCZhZSfw", sceHttp2GetAutoRedirect);
    LIB_FUNCTION(libSceHttp2, "GQFGj0rYX+A", sceHttp2GetCookie);
    LIB_FUNCTION(libSceHttp2, "IX23slKvtQI", sceHttp2GetCookieBox);
    LIB_FUNCTION(libSceHttp2, "eij7UzkUqK8", sceHttp2GetCookieStats);
    LIB_FUNCTION(libSceHttp2, "otUQuZa-mv0", sceHttp2GetMemoryPoolStats);
    LIB_FUNCTION(libSceHttp2, "o0DBQpFE13o", sceHttp2GetResponseContentLength);
    LIB_FUNCTION(libSceHttp2, "9XYJwCf3lEA", sceHttp2GetStatusCode);
    LIB_FUNCTION(libSceHttp2, "3JCe3lCbQ8A", sceHttp2Init);
    LIB_FUNCTION(libSceHttp2, "QygCNNmbGss", sceHttp2ReadData);
    LIB_FUNCTION(libSceHttp2, "bGN-6zbo7ms", sceHttp2ReadDataAsync);
    LIB_FUNCTION(libSceHttp2, "klwUy2Wg+q8", sceHttp2RedirectCacheFlush);
    LIB_FUNCTION(libSceHttp2, "jHdP0CS4ZlA", sceHttp2RemoveRequestHeader);
    LIB_FUNCTION(libSceHttp2, "rbqZig38AT8", sceHttp2SendRequest);
    LIB_FUNCTION(libSceHttp2, "A+NVAFu4eCg", sceHttp2SendRequestAsync);
    LIB_FUNCTION(libSceHttp2, "jjFahkBPCYs", sceHttp2SetAuthEnabled);
    LIB_FUNCTION(libSceHttp2, "Wwj6HbB2mOo", sceHttp2SetAuthInfoCallback);
    LIB_FUNCTION(libSceHttp2, "b9AvoIaOuHI", sceHttp2SetAutoRedirect);
    LIB_FUNCTION(libSceHttp2, "n8hMLe31OPA", sceHttp2SetConnectionWaitTimeOut);
    LIB_FUNCTION(libSceHttp2, "-HIO4VT87v8", sceHttp2SetConnectTimeOut);
    LIB_FUNCTION(libSceHttp2, "jrVHsKCXA0g", sceHttp2SetCookieBox);
    LIB_FUNCTION(libSceHttp2, "mPKVhQqh2Es", sceHttp2SetCookieMaxNum);
    LIB_FUNCTION(libSceHttp2, "o7+WXe4WadE", sceHttp2SetCookieMaxNumPerDomain);
    LIB_FUNCTION(libSceHttp2, "6a0N6GPD7RM", sceHttp2SetCookieMaxSize);
    LIB_FUNCTION(libSceHttp2, "zdtXKn9X7no", sceHttp2SetCookieRecvCallback);
    LIB_FUNCTION(libSceHttp2, "McYmUpQ3-DY", sceHttp2SetCookieSendCallback);
    LIB_FUNCTION(libSceHttp2, "uRosf8GQbHQ", sceHttp2SetInflateGZIPEnabled);
    LIB_FUNCTION(libSceHttp2, "09tk+kIA1Ns", sceHttp2SetMinSslVersion);
    LIB_FUNCTION(libSceHttp2, "UL4Fviw+IAM", sceHttp2SetPreSendCallback);
    LIB_FUNCTION(libSceHttp2, "izvHhqgDt44", sceHttp2SetRecvTimeOut);
    LIB_FUNCTION(libSceHttp2, "BJgi0CH7al4", sceHttp2SetRedirectCallback);
    LIB_FUNCTION(libSceHttp2, "FSAFOzi0FpM", sceHttp2SetRequestContentLength);
    LIB_FUNCTION(libSceHttp2, "Gcjh+CisAZM", sceHttp2SetResolveRetry);
    LIB_FUNCTION(libSceHttp2, "ACjtE27aErY", sceHttp2SetResolveTimeOut);
    LIB_FUNCTION(libSceHttp2, "XPtW45xiLHk", sceHttp2SetSendTimeOut);
    LIB_FUNCTION(libSceHttp2, "YrWX+DhPHQY", sceHttp2SetSslCallback);
    LIB_FUNCTION(libSceHttp2, "VYMxTcBqSE0", sceHttp2SetTimeOut);
    LIB_FUNCTION(libSceHttp2, "B37SruheQ5Y", sceHttp2SslDisableOption);
    LIB_FUNCTION(libSceHttp2, "EWcwMpbr5F8", sceHttp2SslEnableOption);
    LIB_FUNCTION(libSceHttp2, "YiBUtz-pGkc", sceHttp2Term);
    LIB_FUNCTION(libSceHttp2, "MOp-AUhdfi8", sceHttp2WaitAsync);
};

} // namespace Libraries::Http2