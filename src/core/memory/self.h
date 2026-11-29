// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <filesystem>

#include "common/types.h"

namespace Core {

struct LibraryInfo;
struct Proc;
class MemoryManager;

s32 SelfLoadSharedObject(LibraryInfo& obj, bool wire = false);
void SelfUnloadImage(MemoryManager& memory, VAddr image_base, u64 mapsize);
s32 ExecSelfImgact(Proc& process, const std::filesystem::path& path, LibraryInfo*& object);

} // namespace Core
