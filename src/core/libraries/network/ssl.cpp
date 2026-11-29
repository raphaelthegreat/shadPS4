// SPDX-FileCopyrightText: Copyright 2024 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include "common/logging/log.h"
#include "core/libraries/error_codes.h"
#include "core/libraries/libs.h"
#include "core/libraries/network/ssl.h"

namespace Libraries::Ssl {

int PS4_SYSV_ABI CA_MGMT_allocCertDistinguishedName() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CA_MGMT_certDistinguishedNameCompare() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CA_MGMT_convertKeyBlobToPKCS8Key() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CA_MGMT_convertKeyDER() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CA_MGMT_convertKeyPEM() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CA_MGMT_convertPKCS8KeyToKeyBlob() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CA_MGMT_convertProtectedPKCS8KeyToKeyBlob() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CA_MGMT_decodeCertificate() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CA_MGMT_enumAltName() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CA_MGMT_enumCrl() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CA_MGMT_extractAllCertDistinguishedName() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CA_MGMT_extractBasicConstraint() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CA_MGMT_extractCertASN1Name() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CA_MGMT_extractCertTimes() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CA_MGMT_extractKeyBlobEx() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CA_MGMT_extractKeyBlobTypeEx() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CA_MGMT_extractPublicKeyInfo() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CA_MGMT_extractSerialNum() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CA_MGMT_extractSignature() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CA_MGMT_free() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CA_MGMT_freeCertDistinguishedName() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CA_MGMT_freeCertDistinguishedNameOnStack() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CA_MGMT_freeCertificate() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CA_MGMT_freeKeyBlob() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CA_MGMT_freeSearchDetails() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CA_MGMT_getCertSignAlgoType() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CA_MGMT_keyBlobToDER() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CA_MGMT_keyBlobToPEM() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CA_MGMT_makeKeyBlobEx() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CA_MGMT_rawVerifyOID() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CA_MGMT_reorderChain() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CA_MGMT_returnCertificatePrints() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CA_MGMT_verifyCertWithKeyBlob() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CA_MGMT_verifySignature() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CERT_checkCertificateIssuer() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CERT_checkCertificateIssuer2() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CERT_checkCertificateIssuerSerialNumber() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CERT_CompSubjectAltNames() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CERT_CompSubjectAltNames2() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CERT_CompSubjectAltNamesExact() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CERT_CompSubjectCommonName() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CERT_CompSubjectCommonName2() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CERT_ComputeBufferHash() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CERT_decryptRSASignature() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CERT_decryptRSASignatureBuffer() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CERT_enumerateAltName() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CERT_enumerateAltName2() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CERT_enumerateCRL() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CERT_enumerateCRL2() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CERT_enumerateCRLAux() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CERT_extractAllDistinguishedNames() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CERT_extractDistinguishedNames() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CERT_extractDistinguishedNames2() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CERT_extractDistinguishedNamesFromName() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CERT_extractRSAKey() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CERT_extractSerialNum() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CERT_extractSerialNum2() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CERT_extractValidityTime() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CERT_extractValidityTime2() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CERT_getCertExtension() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CERT_getCertificateExtensions() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CERT_getCertificateExtensions2() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CERT_getCertificateIssuerSerialNumber() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CERT_getCertificateIssuerSerialNumber2() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CERT_getCertificateKeyUsage() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CERT_getCertificateKeyUsage2() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CERT_getCertificateSubject() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CERT_getCertificateSubject2() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CERT_getCertSignAlgoType() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CERT_GetCertTime() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CERT_getNumberOfChild() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CERT_getRSASignatureAlgo() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CERT_getSignatureItem() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CERT_getSubjectCommonName() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CERT_getSubjectCommonName2() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CERT_isRootCertificate() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CERT_isRootCertificate2() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CERT_rawVerifyOID() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CERT_rawVerifyOID2() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CERT_setKeyFromSubjectPublicKeyInfo() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CERT_setKeyFromSubjectPublicKeyInfoCert() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CERT_STORE_addCertAuthority() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CERT_STORE_addIdentity() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CERT_STORE_addIdentityNakedKey() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CERT_STORE_addIdentityPSK() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CERT_STORE_addIdentityWithCertificateChain() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CERT_STORE_addTrustPoint() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CERT_STORE_createStore() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CERT_STORE_findCertBySubject() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CERT_STORE_findIdentityByTypeFirst() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CERT_STORE_findIdentityByTypeNext() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CERT_STORE_findIdentityCertChainFirst() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CERT_STORE_findIdentityCertChainNext() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CERT_STORE_findPskByIdentity() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CERT_STORE_releaseStore() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CERT_STORE_traversePskListHead() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CERT_STORE_traversePskListNext() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CERT_validateCertificate() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CERT_validateCertificateWithConf() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CERT_VerifyCertificatePolicies() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CERT_VerifyCertificatePolicies2() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CERT_verifySignature() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CERT_VerifyValidityTime() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CERT_VerifyValidityTime2() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CERT_VerifyValidityTimeWithConf() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CRYPTO_initAsymmetricKey() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI CRYPTO_uninitAsymmetricKey() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI GC_createInstanceIDs() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI getCertSigAlgo() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI MOCANA_freeMocana() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI MOCANA_initMocana() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI RSA_verifySignature() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSslCheckRecvPending() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSslClose() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSslConnect() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSslCreateSslConnection() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSslDeleteSslConnection() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSslDisableOption() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSslDisableOptionInternal() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSslDisableOptionInternalInsecure() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSslEnableOption() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSslEnableOptionInternal() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSslFreeCaCerts() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSslFreeCaList() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSslFreeSslCertName() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

struct OrbisSslCaCerts {
    void* certs;
    u64 num;
    void* pool;
};

int PS4_SYSV_ABI sceSslGetCaCerts(int sslCtxId, OrbisSslCaCerts* certs) {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    certs->certs = nullptr;
    certs->num = 0;
    certs->pool = nullptr;
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSslGetCaList() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSslGetIssuerName() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSslGetMemoryPoolStats() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSslGetNameEntryCount() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSslGetNameEntryInfo() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSslGetNanoSSLModuleId() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSslGetNotAfter() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSslGetNotBefore() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSslGetSerialNumber() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSslGetSslError() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSslGetSubjectName() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSslInit(std::size_t poolSize) {
    LOG_ERROR(Lib_Ssl, "(DUMMY) called poolSize = {}", poolSize);
    // return a value >1
    static int id = 0;
    return ++id;
}

int PS4_SYSV_ABI sceSslLoadCert() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSslLoadRootCACert() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSslRecv() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSslReuseConnection() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSslSend() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSslSetMinSslVersion() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSslSetSslVersion() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSslSetVerifyCallback() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSslShowMemoryStat() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSslTerm() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceSslUnloadCert() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI SSL_acceptConnection() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI SSL_acceptConnectionCommon() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI SSL_assignCertificateStore() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI SSL_ASYNC_acceptConnection() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI SSL_ASYNC_closeConnection() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI SSL_ASYNC_connect() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI SSL_ASYNC_connectCommon() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI SSL_ASYNC_getRecvBuffer() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI SSL_ASYNC_getSendBuffer() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI SSL_ASYNC_init() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI SSL_ASYNC_initServer() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI SSL_ASYNC_recvMessage() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI SSL_ASYNC_recvMessage2() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI SSL_ASYNC_sendMessage() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI SSL_ASYNC_sendMessagePending() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI SSL_ASYNC_start() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI SSL_closeConnection() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI SSL_connect() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI SSL_connectWithCfgParam() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI SSL_enableCiphers() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI SSL_findConnectionInstance() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI SSL_getCipherInfo() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI SSL_getClientRandom() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI SSL_getClientSessionInfo() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI SSL_getCookie() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI SSL_getNextSessionId() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI SSL_getServerRandom() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI SSL_getSessionCache() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI SSL_getSessionFlags() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI SSL_getSessionInfo() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI SSL_getSessionStatus() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI SSL_getSocketId() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI SSL_getSSLTLSVersion() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI SSL_init() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI SSL_initiateRehandshake() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI SSL_initServerCert() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI SSL_ioctl() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI SSL_isSessionSSL() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI SSL_lockSessionCacheMutex() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI SSL_lookupAlert() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI SSL_negotiateConnection() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI SSL_recv() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI SSL_recvPending() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI SSL_releaseTables() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI SSL_retrieveServerNameList() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI SSL_rngFun() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI SSL_send() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI SSL_sendAlert() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI SSL_sendPending() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI SSL_setCookie() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI SSL_setServerCert() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI SSL_setServerNameList() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI SSL_setSessionFlags() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI SSL_shutdown() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI SSL_sslSettings() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI SSL_validateCertParam() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI VLONG_freeVlongQueue() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI Func_22E76E60BC0587D7() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI Func_28F8791A771D39C7() {
    LOG_ERROR(Lib_Ssl, "(STUBBED) called");
    return ORBIS_OK;
}

void RegisterLib(HleModuleDefinition& module) {
    auto& libSceSsl = module.AddLibrary("libSceSsl", 1, "libSceSsl");
    LIB_FUNCTION(libSceSsl, "Pgt0gg14ewU", CA_MGMT_allocCertDistinguishedName);
    LIB_FUNCTION(libSceSsl, "wJ5jCpkCv-c", CA_MGMT_certDistinguishedNameCompare);
    LIB_FUNCTION(libSceSsl, "Vc2tb-mWu78", CA_MGMT_convertKeyBlobToPKCS8Key);
    LIB_FUNCTION(libSceSsl, "IizpdlgPdpU", CA_MGMT_convertKeyDER);
    LIB_FUNCTION(libSceSsl, "Y-5sBnpVclY", CA_MGMT_convertKeyPEM);
    LIB_FUNCTION(libSceSsl, "jb6LuBv9weg", CA_MGMT_convertPKCS8KeyToKeyBlob);
    LIB_FUNCTION(libSceSsl, "ExsvtKwhWoM", CA_MGMT_convertProtectedPKCS8KeyToKeyBlob);
    LIB_FUNCTION(libSceSsl, "AvoadUUK03A", CA_MGMT_decodeCertificate);
    LIB_FUNCTION(libSceSsl, "S0DCFBqmhQY", CA_MGMT_enumAltName);
    LIB_FUNCTION(libSceSsl, "Xt+SprLPiVQ", CA_MGMT_enumCrl);
    LIB_FUNCTION(libSceSsl, "4HzS6Vkd-uU", CA_MGMT_extractAllCertDistinguishedName);
    LIB_FUNCTION(libSceSsl, "W80mmhRKtH8", CA_MGMT_extractBasicConstraint);
    LIB_FUNCTION(libSceSsl, "7+F9pr5g26Q", CA_MGMT_extractCertASN1Name);
    LIB_FUNCTION(libSceSsl, "KsvuhF--f6k", CA_MGMT_extractCertTimes);
    LIB_FUNCTION(libSceSsl, "Md+HYkCBZB4", CA_MGMT_extractKeyBlobEx);
    LIB_FUNCTION(libSceSsl, "rFiChDgHkGQ", CA_MGMT_extractKeyBlobTypeEx);
    LIB_FUNCTION(libSceSsl, "9bKYzKP6kYU", CA_MGMT_extractPublicKeyInfo);
    LIB_FUNCTION(libSceSsl, "xXCqbDBx6mA", CA_MGMT_extractSerialNum);
    LIB_FUNCTION(libSceSsl, "xakUpzS9qv0", CA_MGMT_extractSignature);
    LIB_FUNCTION(libSceSsl, "m7EXDQRv7NU", CA_MGMT_free);
    LIB_FUNCTION(libSceSsl, "64t1HKepy1Q", CA_MGMT_freeCertDistinguishedName);
    LIB_FUNCTION(libSceSsl, "d7AAqdK2IDo", CA_MGMT_freeCertDistinguishedNameOnStack);
    LIB_FUNCTION(libSceSsl, "PysF6pUcK-o", CA_MGMT_freeCertificate);
    LIB_FUNCTION(libSceSsl, "ipLIammTj2Q", CA_MGMT_freeKeyBlob);
    LIB_FUNCTION(libSceSsl, "C05CUtDViqU", CA_MGMT_freeSearchDetails);
    LIB_FUNCTION(libSceSsl, "tq511UiaNlE", CA_MGMT_getCertSignAlgoType);
    LIB_FUNCTION(libSceSsl, "1e46hRscIE8", CA_MGMT_keyBlobToDER);
    LIB_FUNCTION(libSceSsl, "5U2j47T1l70", CA_MGMT_keyBlobToPEM);
    LIB_FUNCTION(libSceSsl, "+oCOy8+4at8", CA_MGMT_makeKeyBlobEx);
    LIB_FUNCTION(libSceSsl, "YMbRl6PNq5U", CA_MGMT_rawVerifyOID);
    LIB_FUNCTION(libSceSsl, "O+JTn8Dwan8", CA_MGMT_reorderChain);
    LIB_FUNCTION(libSceSsl, "he6CvWiX3iM", CA_MGMT_returnCertificatePrints);
    LIB_FUNCTION(libSceSsl, "w5ZBRGN1lzY", CA_MGMT_verifyCertWithKeyBlob);
    LIB_FUNCTION(libSceSsl, "5e5rj-coUv8", CA_MGMT_verifySignature);
    LIB_FUNCTION(libSceSsl, "6nH53ruuckc", CERT_checkCertificateIssuer);
    LIB_FUNCTION(libSceSsl, "MB3EExhoaJQ", CERT_checkCertificateIssuer2);
    LIB_FUNCTION(libSceSsl, "sDUV9VsqJD8", CERT_checkCertificateIssuerSerialNumber);
    LIB_FUNCTION(libSceSsl, "FXCfp5CwcPk", CERT_CompSubjectAltNames);
    LIB_FUNCTION(libSceSsl, "szJ8gsZdoHE", CERT_CompSubjectAltNames2);
    LIB_FUNCTION(libSceSsl, "1aewkTBcGEY", CERT_CompSubjectAltNamesExact);
    LIB_FUNCTION(libSceSsl, "gdWmmelQC1k", CERT_CompSubjectCommonName);
    LIB_FUNCTION(libSceSsl, "6Z-n6acrhTs", CERT_CompSubjectCommonName2);
    LIB_FUNCTION(libSceSsl, "p12OhhUCGEE", CERT_ComputeBufferHash);
    LIB_FUNCTION(libSceSsl, "5G+Z9vXPWYU", CERT_decryptRSASignature);
    LIB_FUNCTION(libSceSsl, "WZCBPnvf0fw", CERT_decryptRSASignatureBuffer);
    LIB_FUNCTION(libSceSsl, "AvjnXHAa7G0", CERT_enumerateAltName);
    LIB_FUNCTION(libSceSsl, "goUd71Bv0lk", CERT_enumerateAltName2);
    LIB_FUNCTION(libSceSsl, "tf3dP8kVauc", CERT_enumerateCRL);
    LIB_FUNCTION(libSceSsl, "noRFMfbcI-g", CERT_enumerateCRL2);
    LIB_FUNCTION(libSceSsl, "Xy4cdu44Xr0", CERT_enumerateCRLAux);
    LIB_FUNCTION(libSceSsl, "2FPKT8OxHxo", CERT_extractAllDistinguishedNames);
    LIB_FUNCTION(libSceSsl, "xyd+kSAhtSw", CERT_extractDistinguishedNames);
    LIB_FUNCTION(libSceSsl, "BQIv6mcPFRM", CERT_extractDistinguishedNames2);
    LIB_FUNCTION(libSceSsl, "nxcdqUGDgW8", CERT_extractDistinguishedNamesFromName);
    LIB_FUNCTION(libSceSsl, "u82YRvIENeo", CERT_extractRSAKey);
    LIB_FUNCTION(libSceSsl, "HBWarJFXoCM", CERT_extractSerialNum);
    LIB_FUNCTION(libSceSsl, "8Lemumnt1-8", CERT_extractSerialNum2);
    LIB_FUNCTION(libSceSsl, "JhanUiHOg-M", CERT_extractValidityTime);
    LIB_FUNCTION(libSceSsl, "6ocfVwswH-E", CERT_extractValidityTime2);
    LIB_FUNCTION(libSceSsl, "8FqgR3V7gHs", CERT_getCertExtension);
    LIB_FUNCTION(libSceSsl, "sRIARmcXPHE", CERT_getCertificateExtensions);
    LIB_FUNCTION(libSceSsl, "ABAA2f3PM8k", CERT_getCertificateExtensions2);
    LIB_FUNCTION(libSceSsl, "CATkBsr20tY", CERT_getCertificateIssuerSerialNumber);
    LIB_FUNCTION(libSceSsl, "JpnKObUJsxQ", CERT_getCertificateIssuerSerialNumber2);
    LIB_FUNCTION(libSceSsl, "jp75ki1UzRU", CERT_getCertificateKeyUsage);
    LIB_FUNCTION(libSceSsl, "prSVrFdvQiU", CERT_getCertificateKeyUsage2);
    LIB_FUNCTION(libSceSsl, "8+UPqcEgsYg", CERT_getCertificateSubject);
    LIB_FUNCTION(libSceSsl, "X-rqVhPnKJI", CERT_getCertificateSubject2);
    LIB_FUNCTION(libSceSsl, "Pt3o1t+hh1g", CERT_getCertSignAlgoType);
    LIB_FUNCTION(libSceSsl, "oNJNApmHV+M", CERT_GetCertTime);
    LIB_FUNCTION(libSceSsl, "GCPUCV9k1Mg", CERT_getNumberOfChild);
    LIB_FUNCTION(libSceSsl, "lCB1AE4xSkE", CERT_getRSASignatureAlgo);
    LIB_FUNCTION(libSceSsl, "+7U74Zy7gKg", CERT_getSignatureItem);
    LIB_FUNCTION(libSceSsl, "hOABTkhp6NM", CERT_getSubjectCommonName);
    LIB_FUNCTION(libSceSsl, "3CECWZfBTVg", CERT_getSubjectCommonName2);
    LIB_FUNCTION(libSceSsl, "OP-VhFdtkmo", CERT_isRootCertificate);
    LIB_FUNCTION(libSceSsl, "0iwGE4M4DU8", CERT_isRootCertificate2);
    LIB_FUNCTION(libSceSsl, "pWg3+mTkoTI", CERT_rawVerifyOID);
    LIB_FUNCTION(libSceSsl, "HofoEUZ5mOM", CERT_rawVerifyOID2);
    LIB_FUNCTION(libSceSsl, "w2lGr-89zLc", CERT_setKeyFromSubjectPublicKeyInfo);
    LIB_FUNCTION(libSceSsl, "OeGeb9Njons", CERT_setKeyFromSubjectPublicKeyInfoCert);
    LIB_FUNCTION(libSceSsl, "N+UDju8zxtE", CERT_STORE_addCertAuthority);
    LIB_FUNCTION(libSceSsl, "pIZfvPaYmrs", CERT_STORE_addIdentity);
    LIB_FUNCTION(libSceSsl, "D6QBgLq-nlc", CERT_STORE_addIdentityNakedKey);
    LIB_FUNCTION(libSceSsl, "uAHc6pgeFaQ", CERT_STORE_addIdentityPSK);
    LIB_FUNCTION(libSceSsl, "xdxuhUkYalI", CERT_STORE_addIdentityWithCertificateChain);
    LIB_FUNCTION(libSceSsl, "OcZJcxANLfw", CERT_STORE_addTrustPoint);
    LIB_FUNCTION(libSceSsl, "gu0eRZMqTu8", CERT_STORE_createStore);
    LIB_FUNCTION(libSceSsl, "s1tJ1zBkky4", CERT_STORE_findCertBySubject);
    LIB_FUNCTION(libSceSsl, "4aXDehFZLDA", CERT_STORE_findIdentityByTypeFirst);
    LIB_FUNCTION(libSceSsl, "K-g87UhrYQ8", CERT_STORE_findIdentityByTypeNext);
    LIB_FUNCTION(libSceSsl, "ULOVCAVPJE4", CERT_STORE_findIdentityCertChainFirst);
    LIB_FUNCTION(libSceSsl, "uS9P+bSWOC0", CERT_STORE_findIdentityCertChainNext);
    LIB_FUNCTION(libSceSsl, "k3RI-YRkW-M", CERT_STORE_findPskByIdentity);
    LIB_FUNCTION(libSceSsl, "AloU5nLupdU", CERT_STORE_releaseStore);
    LIB_FUNCTION(libSceSsl, "gAHkf68L6+0", CERT_STORE_traversePskListHead);
    LIB_FUNCTION(libSceSsl, "w2CtqF+x7og", CERT_STORE_traversePskListNext);
    LIB_FUNCTION(libSceSsl, "GTSbNvpE1fQ", CERT_validateCertificate);
    LIB_FUNCTION(libSceSsl, "j6Wk8AtmVQM", CERT_validateCertificateWithConf);
    LIB_FUNCTION(libSceSsl, "wdl-XapuxKU", CERT_VerifyCertificatePolicies);
    LIB_FUNCTION(libSceSsl, "BQah1z-QS-w", CERT_VerifyCertificatePolicies2);
    LIB_FUNCTION(libSceSsl, "GPRMLcwyslw", CERT_verifySignature);
    LIB_FUNCTION(libSceSsl, "CAgB8oEGwsY", CERT_VerifyValidityTime);
    LIB_FUNCTION(libSceSsl, "3wferxuMV6Y", CERT_VerifyValidityTime2);
    LIB_FUNCTION(libSceSsl, "UO2a3+5CCCs", CERT_VerifyValidityTimeWithConf);
    LIB_FUNCTION(libSceSsl, "PRWr3-ytpdg", CRYPTO_initAsymmetricKey);
    LIB_FUNCTION(libSceSsl, "cW7VCIMCh9A", CRYPTO_uninitAsymmetricKey);
    LIB_FUNCTION(libSceSsl, "u+brAYVFGUs", GC_createInstanceIDs);
    LIB_FUNCTION(libSceSsl, "pOmcRglskbI", getCertSigAlgo);
    LIB_FUNCTION(libSceSsl, "uBqy-2-dQ-A", MOCANA_freeMocana);
    LIB_FUNCTION(libSceSsl, "U3NHH12yORo", MOCANA_initMocana);
    LIB_FUNCTION(libSceSsl, "pBwtarKd7eg", RSA_verifySignature);
    LIB_FUNCTION(libSceSsl, "1VM0h1JrUfA", sceSslCheckRecvPending);
    LIB_FUNCTION(libSceSsl, "viRXSHZYd0c", sceSslClose);
    LIB_FUNCTION(libSceSsl, "zXvd6iNyfgc", sceSslConnect);
    LIB_FUNCTION(libSceSsl, "P14ATpXc4J8", sceSslCreateSslConnection);
    LIB_FUNCTION(libSceSsl, "hwrHV6Pprk4", sceSslDeleteSslConnection);
    LIB_FUNCTION(libSceSsl, "iLKz4+ukLqk", sceSslDisableOption);
    LIB_FUNCTION(libSceSsl, "-WqxBRAUVM4", sceSslDisableOptionInternal);
    LIB_FUNCTION(libSceSsl, "w1+L-27nYas", sceSslDisableOptionInternalInsecure);
    LIB_FUNCTION(libSceSsl, "m-zPyAsIpco", sceSslEnableOption);
    LIB_FUNCTION(libSceSsl, "g-zCwUKstEQ", sceSslEnableOptionInternal);
    LIB_FUNCTION(libSceSsl, "qIvLs0gYxi0", sceSslFreeCaCerts);
    LIB_FUNCTION(libSceSsl, "+DzXseDVkeI", sceSslFreeCaList);
    LIB_FUNCTION(libSceSsl, "RwXD8grHZHM", sceSslFreeSslCertName);
    LIB_FUNCTION(libSceSsl, "TDfQqO-gMbY", sceSslGetCaCerts);
    LIB_FUNCTION(libSceSsl, "qOn+wm28wmA", sceSslGetCaList);
    LIB_FUNCTION(libSceSsl, "7whYpYfHP74", sceSslGetIssuerName);
    LIB_FUNCTION(libSceSsl, "-PoIzr3PEk0", sceSslGetMemoryPoolStats);
    LIB_FUNCTION(libSceSsl, "R1ePzopYPYM", sceSslGetNameEntryCount);
    LIB_FUNCTION(libSceSsl, "7RBSTKGrmDA", sceSslGetNameEntryInfo);
    LIB_FUNCTION(libSceSsl, "AzUipl-DpIw", sceSslGetNanoSSLModuleId);
    LIB_FUNCTION(libSceSsl, "xHpt6+2pGYk", sceSslGetNotAfter);
    LIB_FUNCTION(libSceSsl, "Eo0S65Jy28Q", sceSslGetNotBefore);
    LIB_FUNCTION(libSceSsl, "DOwXL+FQMEY", sceSslGetSerialNumber);
    LIB_FUNCTION(libSceSsl, "0XcZknp7-Wc", sceSslGetSslError);
    LIB_FUNCTION(libSceSsl, "dQReuBX9sD8", sceSslGetSubjectName);
    LIB_FUNCTION(libSceSsl, "hdpVEUDFW3s", sceSslInit);
    LIB_FUNCTION(libSceSsl, "Ab7+DH+gYyM", sceSslLoadCert);
    LIB_FUNCTION(libSceSsl, "3-643mGVFJo", sceSslLoadRootCACert);
    LIB_FUNCTION(libSceSsl, "hi0veU3L2pU", sceSslRecv);
    LIB_FUNCTION(libSceSsl, "50R2xYaYZwE", sceSslReuseConnection);
    LIB_FUNCTION(libSceSsl, "p5bM5PPufFY", sceSslSend);
    LIB_FUNCTION(libSceSsl, "QWSxBzf6lAg", sceSslSetMinSslVersion);
    LIB_FUNCTION(libSceSsl, "bKaEtQnoUuQ", sceSslSetSslVersion);
    LIB_FUNCTION(libSceSsl, "E4a-ahM57QQ", sceSslSetVerifyCallback);
    LIB_FUNCTION(libSceSsl, "lnHFrZV5zAY", sceSslShowMemoryStat);
    LIB_FUNCTION(libSceSsl, "0K1yQ6Lv-Yc", sceSslTerm);
    LIB_FUNCTION(libSceSsl, "UQ+3Qu7v3cA", sceSslUnloadCert);
    LIB_FUNCTION(libSceSsl, "26lYor6xrR4", SSL_acceptConnection);
    LIB_FUNCTION(libSceSsl, "iHBiYOSciqY", SSL_acceptConnectionCommon);
    LIB_FUNCTION(libSceSsl, "budJurAYNHc", SSL_assignCertificateStore);
    LIB_FUNCTION(libSceSsl, "dCRcdgdoIEI", SSL_ASYNC_acceptConnection);
    LIB_FUNCTION(libSceSsl, "KI5jhdvg2S8", SSL_ASYNC_closeConnection);
    LIB_FUNCTION(libSceSsl, "hk+NcQTQlqI", SSL_ASYNC_connect);
    LIB_FUNCTION(libSceSsl, "rKD5kXcvN0E", SSL_ASYNC_connectCommon);
    LIB_FUNCTION(libSceSsl, "Fxq5MuWRkSw", SSL_ASYNC_getRecvBuffer);
    LIB_FUNCTION(libSceSsl, "vCpt1jyL6C4", SSL_ASYNC_getSendBuffer);
    LIB_FUNCTION(libSceSsl, "wZp1hBtjV1I", SSL_ASYNC_init);
    LIB_FUNCTION(libSceSsl, "P+O-4XCIODs", SSL_ASYNC_initServer);
    LIB_FUNCTION(libSceSsl, "GfDzwBDRl3M", SSL_ASYNC_recvMessage);
    LIB_FUNCTION(libSceSsl, "oM5w6Fb4TWM", SSL_ASYNC_recvMessage2);
    LIB_FUNCTION(libSceSsl, "dim5NDlc7Vs", SSL_ASYNC_sendMessage);
    LIB_FUNCTION(libSceSsl, "Qq0o-+hobOI", SSL_ASYNC_sendMessagePending);
    LIB_FUNCTION(libSceSsl, "y+ZFCsZYNME", SSL_ASYNC_start);
    LIB_FUNCTION(libSceSsl, "5g9cNS3IFCk", SSL_closeConnection);
    LIB_FUNCTION(libSceSsl, "i9AvJK-l5Jk", SSL_connect);
    LIB_FUNCTION(libSceSsl, "mgs+n71u35Y", SSL_connectWithCfgParam);
    LIB_FUNCTION(libSceSsl, "4hPwsDmVKZc", SSL_enableCiphers);
    LIB_FUNCTION(libSceSsl, "yUd2ukhZLJI", SSL_findConnectionInstance);
    LIB_FUNCTION(libSceSsl, "J7LWSdYo0Zg", SSL_getCipherInfo);
    LIB_FUNCTION(libSceSsl, "kRb0lquIrj0", SSL_getClientRandom);
    LIB_FUNCTION(libSceSsl, "sSD8SHia8Zc", SSL_getClientSessionInfo);
    LIB_FUNCTION(libSceSsl, "eT7n5lcEYCc", SSL_getCookie);
    LIB_FUNCTION(libSceSsl, "2Irwf6Oqt4E", SSL_getNextSessionId);
    LIB_FUNCTION(libSceSsl, "s9qIeprVILk", SSL_getServerRandom);
    LIB_FUNCTION(libSceSsl, "NRoSvM1VPm8", SSL_getSessionCache);
    LIB_FUNCTION(libSceSsl, "dHosoPLXaMw", SSL_getSessionFlags);
    LIB_FUNCTION(libSceSsl, "7QgvTqUGFlU", SSL_getSessionInfo);
    LIB_FUNCTION(libSceSsl, "ufoBDuHGOlM", SSL_getSessionStatus);
    LIB_FUNCTION(libSceSsl, "EAoybreRrGU", SSL_getSocketId);
    LIB_FUNCTION(libSceSsl, "ElUzZAXIvY0", SSL_getSSLTLSVersion);
    LIB_FUNCTION(libSceSsl, "Wi9eDU54UCU", SSL_init);
    LIB_FUNCTION(libSceSsl, "BSqmh5B4KTg", SSL_initiateRehandshake);
    LIB_FUNCTION(libSceSsl, "xIFe7m4wqX4", SSL_initServerCert);
    LIB_FUNCTION(libSceSsl, "zlMZOG3VDYg", SSL_ioctl);
    LIB_FUNCTION(libSceSsl, "fje5RYUa+2g", SSL_isSessionSSL);
    LIB_FUNCTION(libSceSsl, "IKENWUUd8bk", SSL_lockSessionCacheMutex);
    LIB_FUNCTION(libSceSsl, "n6-12LafAeA", SSL_lookupAlert);
    LIB_FUNCTION(libSceSsl, "H4Z3ShBNjSA", SSL_negotiateConnection);
    LIB_FUNCTION(libSceSsl, "9PTAJclcW50", SSL_recv);
    LIB_FUNCTION(libSceSsl, "NrZz0ZgQrao", SSL_recvPending);
    LIB_FUNCTION(libSceSsl, "SHInb+l58Bs", SSL_releaseTables);
    LIB_FUNCTION(libSceSsl, "f0MBRCQeOEg", SSL_retrieveServerNameList);
    LIB_FUNCTION(libSceSsl, "6J0PLGaYl0Y", SSL_rngFun);
    LIB_FUNCTION(libSceSsl, "MoaZ6-hDS-k", SSL_send);
    LIB_FUNCTION(libSceSsl, "H02lfd0hCG0", SSL_sendAlert);
    LIB_FUNCTION(libSceSsl, "nXlhepw9ztI", SSL_sendPending);
    LIB_FUNCTION(libSceSsl, "Bf0pzkQc6CU", SSL_setCookie);
    LIB_FUNCTION(libSceSsl, "dSP1n53RtVw", SSL_setServerCert);
    LIB_FUNCTION(libSceSsl, "kNIvrkD-XJk", SSL_setServerNameList);
    LIB_FUNCTION(libSceSsl, "pbTq-nEsN1w", SSL_setSessionFlags);
    LIB_FUNCTION(libSceSsl, "-UDxVMs9h9M", SSL_shutdown);
    LIB_FUNCTION(libSceSsl, "nH9FVvfZhCs", SSL_sslSettings);
    LIB_FUNCTION(libSceSsl, "2Bd7UoCRhQ8", SSL_validateCertParam);
    LIB_FUNCTION(libSceSsl, "wcVuyTUr5ys", VLONG_freeVlongQueue);
    LIB_FUNCTION(libSceSsl, "IuduYLwFh9c", Func_22E76E60BC0587D7);
    LIB_FUNCTION(libSceSsl, "KPh5GncdOcc", Func_28F8791A771D39C7);
};

} // namespace Libraries::Ssl
