// SPDX-FileCopyrightText: Copyright 2024 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include "common/logging/log.h"
#include "core/libraries/error_codes.h"
#include "core/libraries/libs.h"
#include "core/libraries/network/ssl2.h"
#include "core/libraries/network/ssl2_error.h"

namespace Libraries::Ssl2 {

int PS4_SYSV_ABI CA_MGMT_extractKeyBlobEx() {
    LOG_ERROR(Lib_Ssl2, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CA_MGMT_extractPublicKeyInfo() {
    LOG_ERROR(Lib_Ssl2, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CA_MGMT_freeKeyBlob() {
    LOG_ERROR(Lib_Ssl2, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CRYPTO_initAsymmetricKey() {
    LOG_ERROR(Lib_Ssl2, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CRYPTO_uninitAsymmetricKey() {
    LOG_ERROR(Lib_Ssl2, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI RSA_verifySignature() {
    LOG_ERROR(Lib_Ssl2, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSslCheckRecvPending() {
    LOG_ERROR(Lib_Ssl2, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSslClose() {
    LOG_ERROR(Lib_Ssl2, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSslConnect() {
    LOG_ERROR(Lib_Ssl2, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSslCreateConnection() {
    LOG_ERROR(Lib_Ssl2, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSslCreateSslConnection() {
    LOG_ERROR(Lib_Ssl2, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSslDeleteConnection() {
    LOG_ERROR(Lib_Ssl2, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSslDeleteSslConnection() {
    LOG_ERROR(Lib_Ssl2, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSslDisableOption() {
    LOG_ERROR(Lib_Ssl2, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSslDisableOptionInternal() {
    LOG_ERROR(Lib_Ssl2, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSslDisableOptionInternalInsecure() {
    LOG_ERROR(Lib_Ssl2, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSslDisableVerifyOption() {
    LOG_ERROR(Lib_Ssl2, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSslEnableOption() {
    LOG_ERROR(Lib_Ssl2, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSslEnableOptionInternal() {
    LOG_ERROR(Lib_Ssl2, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSslEnableVerifyOption() {
    LOG_ERROR(Lib_Ssl2, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSslFreeCaCerts(s32 ssl_ctx_id, OrbisSslCaCerts* certs) {
    LOG_ERROR(Lib_Ssl2, "(DUMMY) called");
    if (certs == nullptr) {
        return ORBIS_SSL_ERROR_INVALID_ARGUMENT;
    }
    if (certs->certs != nullptr) {
        for (s32 data = 0; data < certs->num; data++) {
            free(certs->certs[data].ptr);
        }
        delete (certs->certs);
    }

    // delete (certs->pool);
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSslFreeCaList() {
    LOG_ERROR(Lib_Ssl2, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSslFreeSslCertName() {
    LOG_ERROR(Lib_Ssl2, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSslGetAlpnSelected() {
    LOG_ERROR(Lib_Ssl2, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSslGetCaCerts(s32 ssl_ctx_id, OrbisSslCaCerts* certs) {
    LOG_ERROR(Lib_Ssl2, "(DUMMY) called");
    if (certs == nullptr) {
        return ORBIS_SSL_ERROR_INVALID_ARGUMENT;
    }
    // Allocate a buffer to store dummy data in.
    const char* dummy_data = "dummy";
    u64 dummy_length = strlen(dummy_data) + 1;
    char* data = static_cast<char*>(malloc(dummy_length));
    strncpy(data, dummy_data, dummy_length);
    certs->certs = new OrbisSslData{data, dummy_length};
    certs->num = 1;
    certs->pool = nullptr;
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSslGetCaList() {
    LOG_ERROR(Lib_Ssl2, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSslGetFingerprint() {
    LOG_ERROR(Lib_Ssl2, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSslGetIssuerName() {
    LOG_ERROR(Lib_Ssl2, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSslGetMemoryPoolStats() {
    LOG_ERROR(Lib_Ssl2, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSslGetNameEntryCount() {
    LOG_ERROR(Lib_Ssl2, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSslGetNameEntryInfo() {
    LOG_ERROR(Lib_Ssl2, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSslGetNanoSSLModuleId() {
    LOG_ERROR(Lib_Ssl2, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSslGetNotAfter() {
    LOG_ERROR(Lib_Ssl2, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSslGetNotBefore() {
    LOG_ERROR(Lib_Ssl2, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSslGetPeerCert() {
    LOG_ERROR(Lib_Ssl2, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSslGetPem() {
    LOG_ERROR(Lib_Ssl2, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSslGetSerialNumber() {
    LOG_ERROR(Lib_Ssl2, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSslGetSslError() {
    LOG_ERROR(Lib_Ssl2, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSslGetSubjectName() {
    LOG_ERROR(Lib_Ssl2, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSslInit(std::size_t poolSize) {
    LOG_ERROR(Lib_Ssl2, "(DUMMY) called poolSize = {}", poolSize);
    // return a value >1
    static int id = 0;
    return ++id;
}

int PS4_SYSV_ABI sceSslLoadCert() {
    LOG_ERROR(Lib_Ssl2, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSslLoadRootCACert() {
    LOG_ERROR(Lib_Ssl2, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSslRead() {
    LOG_ERROR(Lib_Ssl2, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSslRecv() {
    LOG_ERROR(Lib_Ssl2, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSslReuseConnection() {
    LOG_ERROR(Lib_Ssl2, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSslSend() {
    LOG_ERROR(Lib_Ssl2, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSslSetAlpn() {
    LOG_ERROR(Lib_Ssl2, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSslSetMinSslVersion() {
    LOG_ERROR(Lib_Ssl2, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSslSetSslVersion() {
    LOG_ERROR(Lib_Ssl2, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSslSetVerifyCallback() {
    LOG_ERROR(Lib_Ssl2, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSslTerm() {
    LOG_ERROR(Lib_Ssl2, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSslUnloadCert() {
    LOG_ERROR(Lib_Ssl2, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSslWrite() {
    LOG_ERROR(Lib_Ssl2, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI VLONG_freeVlongQueue() {
    LOG_ERROR(Lib_Ssl2, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI Func_22E76E60BC0587D7() {
    LOG_ERROR(Lib_Ssl2, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI Func_28F8791A771D39C7() {
    LOG_ERROR(Lib_Ssl2, "(STUBBED) called");
    return ORBIS_OK;
}

void RegisterLib(HleModuleDefinition& module) {
    auto& libSceSsl = module.AddLibrary("libSceSsl", 1, "libSceSsl");
    LIB_FUNCTION(libSceSsl, "Md+HYkCBZB4", CA_MGMT_extractKeyBlobEx);
    LIB_FUNCTION(libSceSsl, "9bKYzKP6kYU", CA_MGMT_extractPublicKeyInfo);
    LIB_FUNCTION(libSceSsl, "ipLIammTj2Q", CA_MGMT_freeKeyBlob);
    LIB_FUNCTION(libSceSsl, "PRWr3-ytpdg", CRYPTO_initAsymmetricKey);
    LIB_FUNCTION(libSceSsl, "cW7VCIMCh9A", CRYPTO_uninitAsymmetricKey);
    LIB_FUNCTION(libSceSsl, "pBwtarKd7eg", RSA_verifySignature);
    LIB_FUNCTION(libSceSsl, "1VM0h1JrUfA", sceSslCheckRecvPending);
    LIB_FUNCTION(libSceSsl, "viRXSHZYd0c", sceSslClose);
    LIB_FUNCTION(libSceSsl, "zXvd6iNyfgc", sceSslConnect);
    LIB_FUNCTION(libSceSsl, "tuscfitnhEo", sceSslCreateConnection);
    LIB_FUNCTION(libSceSsl, "P14ATpXc4J8", sceSslCreateSslConnection);
    LIB_FUNCTION(libSceSsl, "HJ1n138CQ2g", sceSslDeleteConnection);
    LIB_FUNCTION(libSceSsl, "hwrHV6Pprk4", sceSslDeleteSslConnection);
    LIB_FUNCTION(libSceSsl, "iLKz4+ukLqk", sceSslDisableOption);
    LIB_FUNCTION(libSceSsl, "-WqxBRAUVM4", sceSslDisableOptionInternal);
    LIB_FUNCTION(libSceSsl, "w1+L-27nYas", sceSslDisableOptionInternalInsecure);
    LIB_FUNCTION(libSceSsl, "PwsHbErG+e8", sceSslDisableVerifyOption);
    LIB_FUNCTION(libSceSsl, "m-zPyAsIpco", sceSslEnableOption);
    LIB_FUNCTION(libSceSsl, "g-zCwUKstEQ", sceSslEnableOptionInternal);
    LIB_FUNCTION(libSceSsl, "po1X86mgHDU", sceSslEnableVerifyOption);
    LIB_FUNCTION(libSceSsl, "qIvLs0gYxi0", sceSslFreeCaCerts);
    LIB_FUNCTION(libSceSsl, "+DzXseDVkeI", sceSslFreeCaList);
    LIB_FUNCTION(libSceSsl, "RwXD8grHZHM", sceSslFreeSslCertName);
    LIB_FUNCTION(libSceSsl, "4O7+bRkRUe8", sceSslGetAlpnSelected);
    LIB_FUNCTION(libSceSsl, "TDfQqO-gMbY", sceSslGetCaCerts);
    LIB_FUNCTION(libSceSsl, "qOn+wm28wmA", sceSslGetCaList);
    LIB_FUNCTION(libSceSsl, "brRtwGBu4A8", sceSslGetFingerprint);
    LIB_FUNCTION(libSceSsl, "7whYpYfHP74", sceSslGetIssuerName);
    LIB_FUNCTION(libSceSsl, "-PoIzr3PEk0", sceSslGetMemoryPoolStats);
    LIB_FUNCTION(libSceSsl, "R1ePzopYPYM", sceSslGetNameEntryCount);
    LIB_FUNCTION(libSceSsl, "7RBSTKGrmDA", sceSslGetNameEntryInfo);
    LIB_FUNCTION(libSceSsl, "AzUipl-DpIw", sceSslGetNanoSSLModuleId);
    LIB_FUNCTION(libSceSsl, "xHpt6+2pGYk", sceSslGetNotAfter);
    LIB_FUNCTION(libSceSsl, "Eo0S65Jy28Q", sceSslGetNotBefore);
    LIB_FUNCTION(libSceSsl, "-TbZc8pwPNc", sceSslGetPeerCert);
    LIB_FUNCTION(libSceSsl, "kLB5aGoUJXg", sceSslGetPem);
    LIB_FUNCTION(libSceSsl, "DOwXL+FQMEY", sceSslGetSerialNumber);
    LIB_FUNCTION(libSceSsl, "0XcZknp7-Wc", sceSslGetSslError);
    LIB_FUNCTION(libSceSsl, "dQReuBX9sD8", sceSslGetSubjectName);
    LIB_FUNCTION(libSceSsl, "hdpVEUDFW3s", sceSslInit);
    LIB_FUNCTION(libSceSsl, "Ab7+DH+gYyM", sceSslLoadCert);
    LIB_FUNCTION(libSceSsl, "3-643mGVFJo", sceSslLoadRootCACert);
    LIB_FUNCTION(libSceSsl, "jltWpVKtetg", sceSslRead);
    LIB_FUNCTION(libSceSsl, "hi0veU3L2pU", sceSslRecv);
    LIB_FUNCTION(libSceSsl, "50R2xYaYZwE", sceSslReuseConnection);
    LIB_FUNCTION(libSceSsl, "p5bM5PPufFY", sceSslSend);
    LIB_FUNCTION(libSceSsl, "TL86glUrmUw", sceSslSetAlpn);
    LIB_FUNCTION(libSceSsl, "QWSxBzf6lAg", sceSslSetMinSslVersion);
    LIB_FUNCTION(libSceSsl, "bKaEtQnoUuQ", sceSslSetSslVersion);
    LIB_FUNCTION(libSceSsl, "E4a-ahM57QQ", sceSslSetVerifyCallback);
    LIB_FUNCTION(libSceSsl, "0K1yQ6Lv-Yc", sceSslTerm);
    LIB_FUNCTION(libSceSsl, "UQ+3Qu7v3cA", sceSslUnloadCert);
    LIB_FUNCTION(libSceSsl, "iNjkt9Poblw", sceSslWrite);
    LIB_FUNCTION(libSceSsl, "wcVuyTUr5ys", VLONG_freeVlongQueue);
    LIB_FUNCTION(libSceSsl, "IuduYLwFh9c", Func_22E76E60BC0587D7);
    LIB_FUNCTION(libSceSsl, "KPh5GncdOcc", Func_28F8791A771D39C7);
};

} // namespace Libraries::Ssl2