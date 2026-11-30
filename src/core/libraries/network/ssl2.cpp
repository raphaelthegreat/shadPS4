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
    module.AddExports("libSceSsl", 1, "libSceSsl",
                      Hle::Export::Func<&CA_MGMT_extractKeyBlobEx, "Md+HYkCBZB4">,
                      Hle::Export::Func<&CA_MGMT_extractPublicKeyInfo, "9bKYzKP6kYU">,
                      Hle::Export::Func<&CA_MGMT_freeKeyBlob, "ipLIammTj2Q">,
                      Hle::Export::Func<&CRYPTO_initAsymmetricKey, "PRWr3-ytpdg">,
                      Hle::Export::Func<&CRYPTO_uninitAsymmetricKey, "cW7VCIMCh9A">,
                      Hle::Export::Func<&RSA_verifySignature, "pBwtarKd7eg">,
                      Hle::Export::Func<&sceSslCheckRecvPending, "1VM0h1JrUfA">,
                      Hle::Export::Func<&sceSslClose, "viRXSHZYd0c">,
                      Hle::Export::Func<&sceSslConnect, "zXvd6iNyfgc">,
                      Hle::Export::Func<&sceSslCreateConnection, "tuscfitnhEo">,
                      Hle::Export::Func<&sceSslCreateSslConnection, "P14ATpXc4J8">,
                      Hle::Export::Func<&sceSslDeleteConnection, "HJ1n138CQ2g">,
                      Hle::Export::Func<&sceSslDeleteSslConnection, "hwrHV6Pprk4">,
                      Hle::Export::Func<&sceSslDisableOption, "iLKz4+ukLqk">,
                      Hle::Export::Func<&sceSslDisableOptionInternal, "-WqxBRAUVM4">,
                      Hle::Export::Func<&sceSslDisableOptionInternalInsecure, "w1+L-27nYas">,
                      Hle::Export::Func<&sceSslDisableVerifyOption, "PwsHbErG+e8">,
                      Hle::Export::Func<&sceSslEnableOption, "m-zPyAsIpco">,
                      Hle::Export::Func<&sceSslEnableOptionInternal, "g-zCwUKstEQ">,
                      Hle::Export::Func<&sceSslEnableVerifyOption, "po1X86mgHDU">,
                      Hle::Export::Func<&sceSslFreeCaCerts, "qIvLs0gYxi0">,
                      Hle::Export::Func<&sceSslFreeCaList, "+DzXseDVkeI">,
                      Hle::Export::Func<&sceSslFreeSslCertName, "RwXD8grHZHM">,
                      Hle::Export::Func<&sceSslGetAlpnSelected, "4O7+bRkRUe8">,
                      Hle::Export::Func<&sceSslGetCaCerts, "TDfQqO-gMbY">,
                      Hle::Export::Func<&sceSslGetCaList, "qOn+wm28wmA">,
                      Hle::Export::Func<&sceSslGetFingerprint, "brRtwGBu4A8">,
                      Hle::Export::Func<&sceSslGetIssuerName, "7whYpYfHP74">,
                      Hle::Export::Func<&sceSslGetMemoryPoolStats, "-PoIzr3PEk0">,
                      Hle::Export::Func<&sceSslGetNameEntryCount, "R1ePzopYPYM">,
                      Hle::Export::Func<&sceSslGetNameEntryInfo, "7RBSTKGrmDA">,
                      Hle::Export::Func<&sceSslGetNanoSSLModuleId, "AzUipl-DpIw">,
                      Hle::Export::Func<&sceSslGetNotAfter, "xHpt6+2pGYk">,
                      Hle::Export::Func<&sceSslGetNotBefore, "Eo0S65Jy28Q">,
                      Hle::Export::Func<&sceSslGetPeerCert, "-TbZc8pwPNc">,
                      Hle::Export::Func<&sceSslGetPem, "kLB5aGoUJXg">,
                      Hle::Export::Func<&sceSslGetSerialNumber, "DOwXL+FQMEY">,
                      Hle::Export::Func<&sceSslGetSslError, "0XcZknp7-Wc">,
                      Hle::Export::Func<&sceSslGetSubjectName, "dQReuBX9sD8">,
                      Hle::Export::Func<&sceSslInit, "hdpVEUDFW3s">,
                      Hle::Export::Func<&sceSslLoadCert, "Ab7+DH+gYyM">,
                      Hle::Export::Func<&sceSslLoadRootCACert, "3-643mGVFJo">,
                      Hle::Export::Func<&sceSslRead, "jltWpVKtetg">,
                      Hle::Export::Func<&sceSslRecv, "hi0veU3L2pU">,
                      Hle::Export::Func<&sceSslReuseConnection, "50R2xYaYZwE">,
                      Hle::Export::Func<&sceSslSend, "p5bM5PPufFY">,
                      Hle::Export::Func<&sceSslSetAlpn, "TL86glUrmUw">,
                      Hle::Export::Func<&sceSslSetMinSslVersion, "QWSxBzf6lAg">,
                      Hle::Export::Func<&sceSslSetSslVersion, "bKaEtQnoUuQ">,
                      Hle::Export::Func<&sceSslSetVerifyCallback, "E4a-ahM57QQ">,
                      Hle::Export::Func<&sceSslTerm, "0K1yQ6Lv-Yc">,
                      Hle::Export::Func<&sceSslUnloadCert, "UQ+3Qu7v3cA">,
                      Hle::Export::Func<&sceSslWrite, "iNjkt9Poblw">,
                      Hle::Export::Func<&VLONG_freeVlongQueue, "wcVuyTUr5ys">,
                      Hle::Export::Func<&Func_22E76E60BC0587D7, "IuduYLwFh9c">,
                      Hle::Export::Func<&Func_28F8791A771D39C7, "KPh5GncdOcc">);
};

} // namespace Libraries::Ssl2