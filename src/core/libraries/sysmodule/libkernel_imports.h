// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include "core/libraries/kernel/process.h"
#include "core/libraries/libs.h"

namespace Libraries::SysModule {

struct LibkernelImports {
    Hle::Import::Func<&Kernel::sceKernelGetCompiledSdkVersion, "WB66evu8bsU">
        sceKernelGetCompiledSdkVersion;
    Hle::Import::Func<&Kernel::sceKernelGetModuleInfoForUnwind, "RpQJJVKTiFM">
        sceKernelGetModuleInfoForUnwind;
    Hle::Import::Func<&Kernel::sceKernelIsNeoMode, "WslcK1FQcGI"> sceKernelIsNeoMode;
    Hle::Import::Func<&Kernel::sceKernelLoadStartModuleForSysmodule, "Gg3+yWL6DWU">
        sceKernelLoadStartModuleForSysmodule;
};

extern const LibkernelImports* g_libkernel;

} // namespace Libraries::SysModule
