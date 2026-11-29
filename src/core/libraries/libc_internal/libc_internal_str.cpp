// SPDX-FileCopyrightText: Copyright 2024 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include <cstring>
#include "common/assert.h"
#include "common/logging/log.h"
#include "core/libraries/error_codes.h"
#include "core/libraries/libs.h"
#include "libc_internal_str.h"

namespace Libraries::LibcInternal {

s32 PS4_SYSV_ABI internal_strcpy_s(char* dest, size_t dest_size, const char* src) {
#ifdef _WIN64
    return strcpy_s(dest, dest_size, src);
#else
    std::strcpy(dest, src);
    return 0; // ALL OK
#endif
}

s32 PS4_SYSV_ABI internal_strcat_s(char* dest, size_t dest_size, const char* src) {
#ifdef _WIN64
    return strcat_s(dest, dest_size, src);
#else
    std::strcat(dest, src);
    return 0; // ALL OK
#endif
}

s32 PS4_SYSV_ABI internal_strcmp(const char* str1, const char* str2) {
    return std::strcmp(str1, str2);
}

s32 PS4_SYSV_ABI internal_strncmp(const char* str1, const char* str2, size_t num) {
    return std::strncmp(str1, str2, num);
}

size_t PS4_SYSV_ABI internal_strlen(const char* str) {
    return std::strlen(str);
}

char* PS4_SYSV_ABI internal_strncpy(char* dest, const char* src, std::size_t count) {
    return std::strncpy(dest, src, count);
}

s32 PS4_SYSV_ABI internal_strncpy_s(char* dest, size_t destsz, const char* src, size_t count) {
#ifdef _WIN64
    return strncpy_s(dest, destsz, src, count);
#else
    std::strcpy(dest, src);
    return 0;
#endif
}

char* PS4_SYSV_ABI internal_strcat(char* dest, const char* src) {
    return std::strcat(dest, src);
}

const char* PS4_SYSV_ABI internal_strchr(const char* str, int c) {
    return std::strchr(str, c);
}

void RegisterlibSceLibcInternalStr(HleModuleDefinition& module) {
    auto& libSceLibcInternal = module.AddLibrary("libSceLibcInternal", 1, "libSceLibcInternal");
    LIB_FUNCTION(libSceLibcInternal, "5Xa2ACNECdo", internal_strcpy_s);
    LIB_FUNCTION(libSceLibcInternal, "K+gcnFFJKVc", internal_strcat_s);
    LIB_FUNCTION(libSceLibcInternal, "Ovb2dSJOAuE", internal_strcmp);
    LIB_FUNCTION(libSceLibcInternal, "aesyjrHVWy4", internal_strncmp);
    LIB_FUNCTION(libSceLibcInternal, "j4ViWNHEgww", internal_strlen);
    LIB_FUNCTION(libSceLibcInternal, "6sJWiWSRuqk", internal_strncpy);
    LIB_FUNCTION(libSceLibcInternal, "YNzNkJzYqEg", internal_strncpy_s);
    LIB_FUNCTION(libSceLibcInternal, "Ls4tzzhimqQ", internal_strcat);
    LIB_FUNCTION(libSceLibcInternal, "ob5xAW4ln-0", internal_strchr);
}

} // namespace Libraries::LibcInternal
