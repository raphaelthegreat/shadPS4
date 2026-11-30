// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include "core/libraries/kernel/memory.h"
#include "core/libraries/kernel/process.h"
#include "core/libraries/libs.h"

namespace Libraries::Np::NpSignaling {

struct LibkernelImports {
    Hle::Import::Func<&Kernel::sceKernelGetCompiledSdkVersion, "WB66evu8bsU">
        sceKernelGetCompiledSdkVersion;
    Hle::Import::Func<&Kernel::sceKernelMapNamedFlexibleMemory, "mL8NDH86iQI">
        sceKernelMapNamedFlexibleMemory;
    Hle::Import::Func<&Kernel::sceKernelMunmap, "cQke9UuBQOk"> sceKernelMunmap;
};

extern const LibkernelImports* g_libkernel;

} // namespace Libraries::Np::NpSignaling
