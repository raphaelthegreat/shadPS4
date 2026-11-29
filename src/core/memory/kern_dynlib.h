// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include "common/types.h"
#include "core/libraries/libs.h"

namespace Core {

struct Proc;
struct OrbisKernelModuleInfo;

s32 SysDynlibGetList(Proc& process, s32* handles, u64 capacity, u64* count);
s32 SysDynlibGetList2(Proc& process, s32* handles, u64 capacity, u64* count);
s32 SysDynlibGetProcParam(Proc& process, VAddr* address, u64* size);
s32 SysDynlibDlsym(Proc& process, s32 handle, const char* symbol, void** address);
s32 SysDynlibLoadPrx(Proc& process, const char* path, u32 flags, s32* handle);
s32 SysDynlibLoadHle(Proc& process, const Libraries::HleModuleDefinition& definition, s32* handle,
                     u32 flags = 0);
s32 SysDynlibGetObjMember(Proc& process, s32 handle, u32 member, VAddr* value);
s32 SysDynlibGetInfo(Proc& process, s32 handle, OrbisKernelModuleInfo* info);
s32 SysDynlibGetInfo2(Proc& process, s32 handle, OrbisKernelModuleInfo* info);
s32 SysDynlibGetInfoEx(Proc& process, s32 handle, u32 flags, OrbisKernelModuleInfoEx* info);
s32 SysDynlibProcessNeededAndRelocate(Proc& process);
s32 SysDynlibDoCopyRelocations(Proc& process);
s32 SysGetProcTypeInfo(Proc& process, void* info);

} // namespace Core
