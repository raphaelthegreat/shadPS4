// SPDX-FileCopyrightText: Copyright 2024 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include "common/assert.h"
#include "core/libraries/kernel/file_system.h"
#include "core/libraries/kernel/orbis_error.h"
#include "core/libraries/libs.h"

namespace Libraries::Kernel {

void PS4_SYSV_ABI sceKernelDebugOutText(void* unk, char* text) {
    sceKernelWrite(1, text, strlen(text));
    return;
}

void RegisterDebug(HleModuleDefinition& module) {
    auto& libkernel = module.AddLibrary("libkernel", 1, "libkernel");
    LIB_FUNCTION(libkernel, "9JYNqN6jAKI", sceKernelDebugOutText);
}

} // namespace Libraries::Kernel