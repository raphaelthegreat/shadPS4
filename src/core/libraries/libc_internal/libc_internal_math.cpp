// SPDX-FileCopyrightText: Copyright 2024 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include <cmath>
#include "common/assert.h"
#include "common/logging/log.h"
#include "core/libraries/error_codes.h"
#include "core/libraries/libs.h"

namespace Libraries::LibcInternal {

double PS4_SYSV_ABI internal_sin(double x) {
    return std::sin(x);
}

float PS4_SYSV_ABI internal_sinf(float x) {
    return sinf(x);
}

double PS4_SYSV_ABI internal_cos(double x) {
    return std::cos(x);
}

float PS4_SYSV_ABI internal_cosf(float x) {
    return cosf(x);
}

void PS4_SYSV_ABI internal_sincos(double x, double* sinp, double* cosp) {
    *sinp = std::sin(x);
    *cosp = std::cos(x);
}

void PS4_SYSV_ABI internal_sincosf(float x, float* sinp, float* cosp) {
    *sinp = sinf(x);
    *cosp = cosf(x);
}

double PS4_SYSV_ABI internal_tan(double x) {
    return std::tan(x);
}

float PS4_SYSV_ABI internal_tanf(float x) {
    return tanf(x);
}

double PS4_SYSV_ABI internal_asin(double x) {
    return std::asin(x);
}

float PS4_SYSV_ABI internal_asinf(float x) {
    return asinf(x);
}

double PS4_SYSV_ABI internal_acos(double x) {
    return std::acos(x);
}

float PS4_SYSV_ABI internal_acosf(float x) {
    return acosf(x);
}

double PS4_SYSV_ABI internal_atan(double x) {
    return std::atan(x);
}

float PS4_SYSV_ABI internal_atanf(float x) {
    return atanf(x);
}

double PS4_SYSV_ABI internal_atan2(double y, double x) {
    return std::atan2(y, x);
}

float PS4_SYSV_ABI internal_atan2f(float y, float x) {
    return atan2f(y, x);
}

double PS4_SYSV_ABI internal_exp(double x) {
    return std::exp(x);
}

float PS4_SYSV_ABI internal_expf(float x) {
    return expf(x);
}

double PS4_SYSV_ABI internal_exp2(double x) {
    return std::exp2(x);
}

float PS4_SYSV_ABI internal_exp2f(float x) {
    return std::exp2f(x);
}

double PS4_SYSV_ABI internal_pow(double x, double y) {
    return std::pow(x, y);
}

float PS4_SYSV_ABI internal_powf(float x, float y) {
    return powf(x, y);
}

double PS4_SYSV_ABI internal_log(double x) {
    return std::log(x);
}

float PS4_SYSV_ABI internal_logf(float x) {
    return logf(x);
}

double PS4_SYSV_ABI internal_log10(double x) {
    return std::log10(x);
}

float PS4_SYSV_ABI internal_log10f(float x) {
    return log10f(x);
}

void RegisterlibSceLibcInternalMath(HleModuleDefinition& module) {
    auto& libSceLibcInternal = module.AddLibrary("libSceLibcInternal", 1, "libSceLibcInternal");
    LIB_FUNCTION(libSceLibcInternal, "H8ya2H00jbI", internal_sin);
    LIB_FUNCTION(libSceLibcInternal, "Q4rRL34CEeE", internal_sinf);
    LIB_FUNCTION(libSceLibcInternal, "2WE3BTYVwKM", internal_cos);
    LIB_FUNCTION(libSceLibcInternal, "-P6FNMzk2Kc", internal_cosf);
    LIB_FUNCTION(libSceLibcInternal, "jMB7EFyu30Y", internal_sincos);
    LIB_FUNCTION(libSceLibcInternal, "pztV4AF18iI", internal_sincosf);
    LIB_FUNCTION(libSceLibcInternal, "T7uyNqP7vQA", internal_tan);
    LIB_FUNCTION(libSceLibcInternal, "ZE6RNL+eLbk", internal_tanf);
    LIB_FUNCTION(libSceLibcInternal, "7Ly52zaL44Q", internal_asin);
    LIB_FUNCTION(libSceLibcInternal, "GZWjF-YIFFk", internal_asinf);
    LIB_FUNCTION(libSceLibcInternal, "JBcgYuW8lPU", internal_acos);
    LIB_FUNCTION(libSceLibcInternal, "QI-x0SL8jhw", internal_acosf);
    LIB_FUNCTION(libSceLibcInternal, "OXmauLdQ8kY", internal_atan);
    LIB_FUNCTION(libSceLibcInternal, "weDug8QD-lE", internal_atanf);
    LIB_FUNCTION(libSceLibcInternal, "HUbZmOnT-Dg", internal_atan2);
    LIB_FUNCTION(libSceLibcInternal, "EH-x713A99c", internal_atan2f);
    LIB_FUNCTION(libSceLibcInternal, "NVadfnzQhHQ", internal_exp);
    LIB_FUNCTION(libSceLibcInternal, "8zsu04XNsZ4", internal_expf);
    LIB_FUNCTION(libSceLibcInternal, "dnaeGXbjP6E", internal_exp2);
    LIB_FUNCTION(libSceLibcInternal, "wuAQt-j+p4o", internal_exp2f);
    LIB_FUNCTION(libSceLibcInternal, "9LCjpWyQ5Zc", internal_pow);
    LIB_FUNCTION(libSceLibcInternal, "1D0H2KNjshE", internal_powf);
    LIB_FUNCTION(libSceLibcInternal, "rtV7-jWC6Yg", internal_log);
    LIB_FUNCTION(libSceLibcInternal, "RQXLbdT2lc4", internal_logf);
    LIB_FUNCTION(libSceLibcInternal, "WuMbPBKN1TU", internal_log10);
    LIB_FUNCTION(libSceLibcInternal, "lhpd6Wk6ccs", internal_log10f);
}

} // namespace Libraries::LibcInternal
