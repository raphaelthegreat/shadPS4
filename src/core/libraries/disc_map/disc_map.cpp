// SPDX-FileCopyrightText: Copyright 2024 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include "common/logging/log.h"
#include "core/libraries/error_codes.h"
#include "core/libraries/libs.h"
#include "disc_map.h"
#include "disc_map_codes.h"

namespace Libraries::DiscMap {

int PS4_SYSV_ABI sceDiscMapGetPackageSize(s64 fflags, int* ret1, int* ret2) {
    return ORBIS_DISC_MAP_ERROR_NO_BITMAP_INFO;
}

int PS4_SYSV_ABI sceDiscMapIsRequestOnHDD(char* path, s64 offset, s64 nbytes, int* ret) {
    return ORBIS_DISC_MAP_ERROR_NO_BITMAP_INFO;
}

int PS4_SYSV_ABI Func_7C980FFB0AA27E7A(char* path, s64 offset, s64 nbytes, int* flags, int* ret1,
                                       int* ret2) {
    *flags = 0;
    *ret1 = 0;
    *ret2 = 0;
    return ORBIS_OK;
}

int PS4_SYSV_ABI Func_8A828CAEE7EDD5E9(char* path, s64 offset, s64 nbytes, int* flags, int* ret1,
                                       int* ret2) {
    return ORBIS_DISC_MAP_ERROR_NO_BITMAP_INFO;
}

int PS4_SYSV_ABI Func_E7EBCE96E92F91F8() {
    return ORBIS_DISC_MAP_ERROR_NO_BITMAP_INFO;
}

void RegisterLib(HleModuleDefinition& module) {
    module.AddExports("libSceDiscMap", 1, "libSceDiscMap",
                      Hle::Export::Func<&sceDiscMapGetPackageSize, "fl1eoDnwQ4s">,
                      Hle::Export::Func<&sceDiscMapIsRequestOnHDD, "lbQKqsERhtE">,
                      Hle::Export::Func<&Func_7C980FFB0AA27E7A, "fJgP+wqifno">,
                      Hle::Export::Func<&Func_8A828CAEE7EDD5E9, "ioKMruft1ek">,
                      Hle::Export::Func<&Func_E7EBCE96E92F91F8, "5+vOlukvkfg">);
};

} // namespace Libraries::DiscMap
