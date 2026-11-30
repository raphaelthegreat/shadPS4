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
    module.AddExports("libSceSsl", 1, "libSceSsl",
                      Hle::Export::Func<&CA_MGMT_allocCertDistinguishedName, "Pgt0gg14ewU">,
                      Hle::Export::Func<&CA_MGMT_certDistinguishedNameCompare, "wJ5jCpkCv-c">,
                      Hle::Export::Func<&CA_MGMT_convertKeyBlobToPKCS8Key, "Vc2tb-mWu78">,
                      Hle::Export::Func<&CA_MGMT_convertKeyDER, "IizpdlgPdpU">,
                      Hle::Export::Func<&CA_MGMT_convertKeyPEM, "Y-5sBnpVclY">,
                      Hle::Export::Func<&CA_MGMT_convertPKCS8KeyToKeyBlob, "jb6LuBv9weg">,
                      Hle::Export::Func<&CA_MGMT_convertProtectedPKCS8KeyToKeyBlob, "ExsvtKwhWoM">,
                      Hle::Export::Func<&CA_MGMT_decodeCertificate, "AvoadUUK03A">,
                      Hle::Export::Func<&CA_MGMT_enumAltName, "S0DCFBqmhQY">,
                      Hle::Export::Func<&CA_MGMT_enumCrl, "Xt+SprLPiVQ">,
                      Hle::Export::Func<&CA_MGMT_extractAllCertDistinguishedName, "4HzS6Vkd-uU">,
                      Hle::Export::Func<&CA_MGMT_extractBasicConstraint, "W80mmhRKtH8">,
                      Hle::Export::Func<&CA_MGMT_extractCertASN1Name, "7+F9pr5g26Q">,
                      Hle::Export::Func<&CA_MGMT_extractCertTimes, "KsvuhF--f6k">,
                      Hle::Export::Func<&CA_MGMT_extractKeyBlobEx, "Md+HYkCBZB4">,
                      Hle::Export::Func<&CA_MGMT_extractKeyBlobTypeEx, "rFiChDgHkGQ">,
                      Hle::Export::Func<&CA_MGMT_extractPublicKeyInfo, "9bKYzKP6kYU">,
                      Hle::Export::Func<&CA_MGMT_extractSerialNum, "xXCqbDBx6mA">,
                      Hle::Export::Func<&CA_MGMT_extractSignature, "xakUpzS9qv0">,
                      Hle::Export::Func<&CA_MGMT_free, "m7EXDQRv7NU">,
                      Hle::Export::Func<&CA_MGMT_freeCertDistinguishedName, "64t1HKepy1Q">,
                      Hle::Export::Func<&CA_MGMT_freeCertDistinguishedNameOnStack, "d7AAqdK2IDo">,
                      Hle::Export::Func<&CA_MGMT_freeCertificate, "PysF6pUcK-o">,
                      Hle::Export::Func<&CA_MGMT_freeKeyBlob, "ipLIammTj2Q">,
                      Hle::Export::Func<&CA_MGMT_freeSearchDetails, "C05CUtDViqU">,
                      Hle::Export::Func<&CA_MGMT_getCertSignAlgoType, "tq511UiaNlE">,
                      Hle::Export::Func<&CA_MGMT_keyBlobToDER, "1e46hRscIE8">,
                      Hle::Export::Func<&CA_MGMT_keyBlobToPEM, "5U2j47T1l70">,
                      Hle::Export::Func<&CA_MGMT_makeKeyBlobEx, "+oCOy8+4at8">,
                      Hle::Export::Func<&CA_MGMT_rawVerifyOID, "YMbRl6PNq5U">,
                      Hle::Export::Func<&CA_MGMT_reorderChain, "O+JTn8Dwan8">,
                      Hle::Export::Func<&CA_MGMT_returnCertificatePrints, "he6CvWiX3iM">,
                      Hle::Export::Func<&CA_MGMT_verifyCertWithKeyBlob, "w5ZBRGN1lzY">,
                      Hle::Export::Func<&CA_MGMT_verifySignature, "5e5rj-coUv8">,
                      Hle::Export::Func<&CERT_checkCertificateIssuer, "6nH53ruuckc">,
                      Hle::Export::Func<&CERT_checkCertificateIssuer2, "MB3EExhoaJQ">,
                      Hle::Export::Func<&CERT_checkCertificateIssuerSerialNumber, "sDUV9VsqJD8">,
                      Hle::Export::Func<&CERT_CompSubjectAltNames, "FXCfp5CwcPk">,
                      Hle::Export::Func<&CERT_CompSubjectAltNames2, "szJ8gsZdoHE">,
                      Hle::Export::Func<&CERT_CompSubjectAltNamesExact, "1aewkTBcGEY">,
                      Hle::Export::Func<&CERT_CompSubjectCommonName, "gdWmmelQC1k">,
                      Hle::Export::Func<&CERT_CompSubjectCommonName2, "6Z-n6acrhTs">,
                      Hle::Export::Func<&CERT_ComputeBufferHash, "p12OhhUCGEE">,
                      Hle::Export::Func<&CERT_decryptRSASignature, "5G+Z9vXPWYU">,
                      Hle::Export::Func<&CERT_decryptRSASignatureBuffer, "WZCBPnvf0fw">,
                      Hle::Export::Func<&CERT_enumerateAltName, "AvjnXHAa7G0">,
                      Hle::Export::Func<&CERT_enumerateAltName2, "goUd71Bv0lk">,
                      Hle::Export::Func<&CERT_enumerateCRL, "tf3dP8kVauc">,
                      Hle::Export::Func<&CERT_enumerateCRL2, "noRFMfbcI-g">,
                      Hle::Export::Func<&CERT_enumerateCRLAux, "Xy4cdu44Xr0">,
                      Hle::Export::Func<&CERT_extractAllDistinguishedNames, "2FPKT8OxHxo">,
                      Hle::Export::Func<&CERT_extractDistinguishedNames, "xyd+kSAhtSw">,
                      Hle::Export::Func<&CERT_extractDistinguishedNames2, "BQIv6mcPFRM">,
                      Hle::Export::Func<&CERT_extractDistinguishedNamesFromName, "nxcdqUGDgW8">,
                      Hle::Export::Func<&CERT_extractRSAKey, "u82YRvIENeo">,
                      Hle::Export::Func<&CERT_extractSerialNum, "HBWarJFXoCM">,
                      Hle::Export::Func<&CERT_extractSerialNum2, "8Lemumnt1-8">,
                      Hle::Export::Func<&CERT_extractValidityTime, "JhanUiHOg-M">,
                      Hle::Export::Func<&CERT_extractValidityTime2, "6ocfVwswH-E">,
                      Hle::Export::Func<&CERT_getCertExtension, "8FqgR3V7gHs">,
                      Hle::Export::Func<&CERT_getCertificateExtensions, "sRIARmcXPHE">,
                      Hle::Export::Func<&CERT_getCertificateExtensions2, "ABAA2f3PM8k">,
                      Hle::Export::Func<&CERT_getCertificateIssuerSerialNumber, "CATkBsr20tY">,
                      Hle::Export::Func<&CERT_getCertificateIssuerSerialNumber2, "JpnKObUJsxQ">);

    module.AddExports("libSceSsl", 1, "libSceSsl",
                      Hle::Export::Func<&CERT_getCertificateKeyUsage, "jp75ki1UzRU">,
                      Hle::Export::Func<&CERT_getCertificateKeyUsage2, "prSVrFdvQiU">,
                      Hle::Export::Func<&CERT_getCertificateSubject, "8+UPqcEgsYg">,
                      Hle::Export::Func<&CERT_getCertificateSubject2, "X-rqVhPnKJI">,
                      Hle::Export::Func<&CERT_getCertSignAlgoType, "Pt3o1t+hh1g">,
                      Hle::Export::Func<&CERT_GetCertTime, "oNJNApmHV+M">,
                      Hle::Export::Func<&CERT_getNumberOfChild, "GCPUCV9k1Mg">,
                      Hle::Export::Func<&CERT_getRSASignatureAlgo, "lCB1AE4xSkE">,
                      Hle::Export::Func<&CERT_getSignatureItem, "+7U74Zy7gKg">,
                      Hle::Export::Func<&CERT_getSubjectCommonName, "hOABTkhp6NM">,
                      Hle::Export::Func<&CERT_getSubjectCommonName2, "3CECWZfBTVg">,
                      Hle::Export::Func<&CERT_isRootCertificate, "OP-VhFdtkmo">,
                      Hle::Export::Func<&CERT_isRootCertificate2, "0iwGE4M4DU8">,
                      Hle::Export::Func<&CERT_rawVerifyOID, "pWg3+mTkoTI">,
                      Hle::Export::Func<&CERT_rawVerifyOID2, "HofoEUZ5mOM">,
                      Hle::Export::Func<&CERT_setKeyFromSubjectPublicKeyInfo, "w2lGr-89zLc">,
                      Hle::Export::Func<&CERT_setKeyFromSubjectPublicKeyInfoCert, "OeGeb9Njons">,
                      Hle::Export::Func<&CERT_STORE_addCertAuthority, "N+UDju8zxtE">,
                      Hle::Export::Func<&CERT_STORE_addIdentity, "pIZfvPaYmrs">,
                      Hle::Export::Func<&CERT_STORE_addIdentityNakedKey, "D6QBgLq-nlc">,
                      Hle::Export::Func<&CERT_STORE_addIdentityPSK, "uAHc6pgeFaQ">,
                      Hle::Export::Func<&CERT_STORE_addIdentityWithCertificateChain, "xdxuhUkYalI">,
                      Hle::Export::Func<&CERT_STORE_addTrustPoint, "OcZJcxANLfw">,
                      Hle::Export::Func<&CERT_STORE_createStore, "gu0eRZMqTu8">,
                      Hle::Export::Func<&CERT_STORE_findCertBySubject, "s1tJ1zBkky4">,
                      Hle::Export::Func<&CERT_STORE_findIdentityByTypeFirst, "4aXDehFZLDA">,
                      Hle::Export::Func<&CERT_STORE_findIdentityByTypeNext, "K-g87UhrYQ8">,
                      Hle::Export::Func<&CERT_STORE_findIdentityCertChainFirst, "ULOVCAVPJE4">,
                      Hle::Export::Func<&CERT_STORE_findIdentityCertChainNext, "uS9P+bSWOC0">,
                      Hle::Export::Func<&CERT_STORE_findPskByIdentity, "k3RI-YRkW-M">,
                      Hle::Export::Func<&CERT_STORE_releaseStore, "AloU5nLupdU">,
                      Hle::Export::Func<&CERT_STORE_traversePskListHead, "gAHkf68L6+0">,
                      Hle::Export::Func<&CERT_STORE_traversePskListNext, "w2CtqF+x7og">,
                      Hle::Export::Func<&CERT_validateCertificate, "GTSbNvpE1fQ">,
                      Hle::Export::Func<&CERT_validateCertificateWithConf, "j6Wk8AtmVQM">,
                      Hle::Export::Func<&CERT_VerifyCertificatePolicies, "wdl-XapuxKU">,
                      Hle::Export::Func<&CERT_VerifyCertificatePolicies2, "BQah1z-QS-w">,
                      Hle::Export::Func<&CERT_verifySignature, "GPRMLcwyslw">,
                      Hle::Export::Func<&CERT_VerifyValidityTime, "CAgB8oEGwsY">,
                      Hle::Export::Func<&CERT_VerifyValidityTime2, "3wferxuMV6Y">,
                      Hle::Export::Func<&CERT_VerifyValidityTimeWithConf, "UO2a3+5CCCs">,
                      Hle::Export::Func<&CRYPTO_initAsymmetricKey, "PRWr3-ytpdg">,
                      Hle::Export::Func<&CRYPTO_uninitAsymmetricKey, "cW7VCIMCh9A">,
                      Hle::Export::Func<&GC_createInstanceIDs, "u+brAYVFGUs">,
                      Hle::Export::Func<&getCertSigAlgo, "pOmcRglskbI">,
                      Hle::Export::Func<&MOCANA_freeMocana, "uBqy-2-dQ-A">,
                      Hle::Export::Func<&MOCANA_initMocana, "U3NHH12yORo">,
                      Hle::Export::Func<&RSA_verifySignature, "pBwtarKd7eg">,
                      Hle::Export::Func<&sceSslCheckRecvPending, "1VM0h1JrUfA">,
                      Hle::Export::Func<&sceSslClose, "viRXSHZYd0c">,
                      Hle::Export::Func<&sceSslConnect, "zXvd6iNyfgc">,
                      Hle::Export::Func<&sceSslCreateSslConnection, "P14ATpXc4J8">,
                      Hle::Export::Func<&sceSslDeleteSslConnection, "hwrHV6Pprk4">,
                      Hle::Export::Func<&sceSslDisableOption, "iLKz4+ukLqk">,
                      Hle::Export::Func<&sceSslDisableOptionInternal, "-WqxBRAUVM4">,
                      Hle::Export::Func<&sceSslDisableOptionInternalInsecure, "w1+L-27nYas">,
                      Hle::Export::Func<&sceSslEnableOption, "m-zPyAsIpco">,
                      Hle::Export::Func<&sceSslEnableOptionInternal, "g-zCwUKstEQ">,
                      Hle::Export::Func<&sceSslFreeCaCerts, "qIvLs0gYxi0">,
                      Hle::Export::Func<&sceSslFreeCaList, "+DzXseDVkeI">,
                      Hle::Export::Func<&sceSslFreeSslCertName, "RwXD8grHZHM">,
                      Hle::Export::Func<&sceSslGetCaCerts, "TDfQqO-gMbY">,
                      Hle::Export::Func<&sceSslGetCaList, "qOn+wm28wmA">,
                      Hle::Export::Func<&sceSslGetIssuerName, "7whYpYfHP74">);

    module.AddExports("libSceSsl", 1, "libSceSsl",
                      Hle::Export::Func<&sceSslGetMemoryPoolStats, "-PoIzr3PEk0">,
                      Hle::Export::Func<&sceSslGetNameEntryCount, "R1ePzopYPYM">,
                      Hle::Export::Func<&sceSslGetNameEntryInfo, "7RBSTKGrmDA">,
                      Hle::Export::Func<&sceSslGetNanoSSLModuleId, "AzUipl-DpIw">,
                      Hle::Export::Func<&sceSslGetNotAfter, "xHpt6+2pGYk">,
                      Hle::Export::Func<&sceSslGetNotBefore, "Eo0S65Jy28Q">,
                      Hle::Export::Func<&sceSslGetSerialNumber, "DOwXL+FQMEY">,
                      Hle::Export::Func<&sceSslGetSslError, "0XcZknp7-Wc">,
                      Hle::Export::Func<&sceSslGetSubjectName, "dQReuBX9sD8">,
                      Hle::Export::Func<&sceSslInit, "hdpVEUDFW3s">,
                      Hle::Export::Func<&sceSslLoadCert, "Ab7+DH+gYyM">,
                      Hle::Export::Func<&sceSslLoadRootCACert, "3-643mGVFJo">,
                      Hle::Export::Func<&sceSslRecv, "hi0veU3L2pU">,
                      Hle::Export::Func<&sceSslReuseConnection, "50R2xYaYZwE">,
                      Hle::Export::Func<&sceSslSend, "p5bM5PPufFY">,
                      Hle::Export::Func<&sceSslSetMinSslVersion, "QWSxBzf6lAg">,
                      Hle::Export::Func<&sceSslSetSslVersion, "bKaEtQnoUuQ">,
                      Hle::Export::Func<&sceSslSetVerifyCallback, "E4a-ahM57QQ">,
                      Hle::Export::Func<&sceSslShowMemoryStat, "lnHFrZV5zAY">,
                      Hle::Export::Func<&sceSslTerm, "0K1yQ6Lv-Yc">,
                      Hle::Export::Func<&sceSslUnloadCert, "UQ+3Qu7v3cA">,
                      Hle::Export::Func<&SSL_acceptConnection, "26lYor6xrR4">,
                      Hle::Export::Func<&SSL_acceptConnectionCommon, "iHBiYOSciqY">,
                      Hle::Export::Func<&SSL_assignCertificateStore, "budJurAYNHc">,
                      Hle::Export::Func<&SSL_ASYNC_acceptConnection, "dCRcdgdoIEI">,
                      Hle::Export::Func<&SSL_ASYNC_closeConnection, "KI5jhdvg2S8">,
                      Hle::Export::Func<&SSL_ASYNC_connect, "hk+NcQTQlqI">,
                      Hle::Export::Func<&SSL_ASYNC_connectCommon, "rKD5kXcvN0E">,
                      Hle::Export::Func<&SSL_ASYNC_getRecvBuffer, "Fxq5MuWRkSw">,
                      Hle::Export::Func<&SSL_ASYNC_getSendBuffer, "vCpt1jyL6C4">,
                      Hle::Export::Func<&SSL_ASYNC_init, "wZp1hBtjV1I">,
                      Hle::Export::Func<&SSL_ASYNC_initServer, "P+O-4XCIODs">,
                      Hle::Export::Func<&SSL_ASYNC_recvMessage, "GfDzwBDRl3M">,
                      Hle::Export::Func<&SSL_ASYNC_recvMessage2, "oM5w6Fb4TWM">,
                      Hle::Export::Func<&SSL_ASYNC_sendMessage, "dim5NDlc7Vs">,
                      Hle::Export::Func<&SSL_ASYNC_sendMessagePending, "Qq0o-+hobOI">,
                      Hle::Export::Func<&SSL_ASYNC_start, "y+ZFCsZYNME">,
                      Hle::Export::Func<&SSL_closeConnection, "5g9cNS3IFCk">,
                      Hle::Export::Func<&SSL_connect, "i9AvJK-l5Jk">,
                      Hle::Export::Func<&SSL_connectWithCfgParam, "mgs+n71u35Y">,
                      Hle::Export::Func<&SSL_enableCiphers, "4hPwsDmVKZc">,
                      Hle::Export::Func<&SSL_findConnectionInstance, "yUd2ukhZLJI">,
                      Hle::Export::Func<&SSL_getCipherInfo, "J7LWSdYo0Zg">,
                      Hle::Export::Func<&SSL_getClientRandom, "kRb0lquIrj0">,
                      Hle::Export::Func<&SSL_getClientSessionInfo, "sSD8SHia8Zc">,
                      Hle::Export::Func<&SSL_getCookie, "eT7n5lcEYCc">,
                      Hle::Export::Func<&SSL_getNextSessionId, "2Irwf6Oqt4E">,
                      Hle::Export::Func<&SSL_getServerRandom, "s9qIeprVILk">,
                      Hle::Export::Func<&SSL_getSessionCache, "NRoSvM1VPm8">,
                      Hle::Export::Func<&SSL_getSessionFlags, "dHosoPLXaMw">,
                      Hle::Export::Func<&SSL_getSessionInfo, "7QgvTqUGFlU">,
                      Hle::Export::Func<&SSL_getSessionStatus, "ufoBDuHGOlM">,
                      Hle::Export::Func<&SSL_getSocketId, "EAoybreRrGU">,
                      Hle::Export::Func<&SSL_getSSLTLSVersion, "ElUzZAXIvY0">,
                      Hle::Export::Func<&SSL_init, "Wi9eDU54UCU">,
                      Hle::Export::Func<&SSL_initiateRehandshake, "BSqmh5B4KTg">,
                      Hle::Export::Func<&SSL_initServerCert, "xIFe7m4wqX4">,
                      Hle::Export::Func<&SSL_ioctl, "zlMZOG3VDYg">,
                      Hle::Export::Func<&SSL_isSessionSSL, "fje5RYUa+2g">,
                      Hle::Export::Func<&SSL_lockSessionCacheMutex, "IKENWUUd8bk">,
                      Hle::Export::Func<&SSL_lookupAlert, "n6-12LafAeA">,
                      Hle::Export::Func<&SSL_negotiateConnection, "H4Z3ShBNjSA">,
                      Hle::Export::Func<&SSL_recv, "9PTAJclcW50">,
                      Hle::Export::Func<&SSL_recvPending, "NrZz0ZgQrao">);

    module.AddExports(
        "libSceSsl", 1, "libSceSsl", Hle::Export::Func<&SSL_releaseTables, "SHInb+l58Bs">,
        Hle::Export::Func<&SSL_retrieveServerNameList, "f0MBRCQeOEg">,
        Hle::Export::Func<&SSL_rngFun, "6J0PLGaYl0Y">, Hle::Export::Func<&SSL_send, "MoaZ6-hDS-k">,
        Hle::Export::Func<&SSL_sendAlert, "H02lfd0hCG0">,
        Hle::Export::Func<&SSL_sendPending, "nXlhepw9ztI">,
        Hle::Export::Func<&SSL_setCookie, "Bf0pzkQc6CU">,
        Hle::Export::Func<&SSL_setServerCert, "dSP1n53RtVw">,
        Hle::Export::Func<&SSL_setServerNameList, "kNIvrkD-XJk">,
        Hle::Export::Func<&SSL_setSessionFlags, "pbTq-nEsN1w">,
        Hle::Export::Func<&SSL_shutdown, "-UDxVMs9h9M">,
        Hle::Export::Func<&SSL_sslSettings, "nH9FVvfZhCs">,
        Hle::Export::Func<&SSL_validateCertParam, "2Bd7UoCRhQ8">,
        Hle::Export::Func<&VLONG_freeVlongQueue, "wcVuyTUr5ys">,
        Hle::Export::Func<&Func_22E76E60BC0587D7, "IuduYLwFh9c">,
        Hle::Export::Func<&Func_28F8791A771D39C7, "KPh5GncdOcc">);
};

} // namespace Libraries::Ssl
