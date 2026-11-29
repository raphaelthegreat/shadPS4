// SPDX-FileCopyrightText: Copyright 2024 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include "razor_cpu.h"

#include "common/logging/log.h"
#include "core/libraries/error_codes.h"
#include "core/libraries/libs.h"

namespace Libraries::RazorCpu {

s32 PS4_SYSV_ABI sceRazorCpuBeginLogicalFileAccess() {
    LOG_DEBUG(Lib_RazorCpu, "(STUBBED) called");
    return ORBIS_OK;
}

void PS4_SYSV_ABI sceRazorCpuDisableFiberUserMarkers() {
    LOG_DEBUG(Lib_RazorCpu, "(STUBBED) called");
}

s32 PS4_SYSV_ABI sceRazorCpuEndLogicalFileAccess() {
    LOG_DEBUG(Lib_RazorCpu, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceRazorCpuFiberLogNameChange() {
    LOG_DEBUG(Lib_RazorCpu, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceRazorCpuFiberSwitch() {
    LOG_DEBUG(Lib_RazorCpu, "(STUBBED) called");
    return ORBIS_OK;
}

bool PS4_SYSV_ABI sceRazorCpuFlushOccurred() {
    LOG_DEBUG(Lib_RazorCpu, "(STUBBED) called");
    return false;
}

s32 PS4_SYSV_ABI sceRazorCpuGetDataTagStorageSize() {
    LOG_DEBUG(Lib_RazorCpu, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceRazorCpuGpuMarkerSync() {
    LOG_DEBUG(Lib_RazorCpu, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceRazorCpuInitDataTags() {
    LOG_DEBUG(Lib_RazorCpu, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceRazorCpuInitializeGpuMarkerContext() {
    LOG_DEBUG(Lib_RazorCpu, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceRazorCpuInitializeInternal() {
    LOG_DEBUG(Lib_RazorCpu, "(STUBBED) called");
    return ORBIS_OK;
}

bool PS4_SYSV_ABI sceRazorCpuIsCapturing() {
    LOG_DEBUG(Lib_RazorCpu, "(STUBBED) called");
    return false;
}

s32 PS4_SYSV_ABI sceRazorCpuJobManagerDispatch() {
    LOG_DEBUG(Lib_RazorCpu, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceRazorCpuJobManagerJob() {
    LOG_DEBUG(Lib_RazorCpu, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceRazorCpuJobManagerSequence() {
    LOG_DEBUG(Lib_RazorCpu, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceRazorCpuNamedSync() {
    LOG_DEBUG(Lib_RazorCpu, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceRazorCpuPlotValue() {
    LOG_DEBUG(Lib_RazorCpu, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceRazorCpuPopMarker() {
    LOG_DEBUG(Lib_RazorCpu, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceRazorCpuPushMarker() {
    LOG_DEBUG(Lib_RazorCpu, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceRazorCpuPushMarkerStatic() {
    LOG_DEBUG(Lib_RazorCpu, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceRazorCpuResizeTaggedBuffer() {
    LOG_DEBUG(Lib_RazorCpu, "(STUBBED) called");
    return ORBIS_OK;
}

void PS4_SYSV_ABI sceRazorCpuSetPopMarkerCallback() {
    LOG_DEBUG(Lib_RazorCpu, "(STUBBED) called");
}

void PS4_SYSV_ABI sceRazorCpuSetPushMarkerCallback() {
    LOG_DEBUG(Lib_RazorCpu, "(STUBBED) called");
}

void PS4_SYSV_ABI sceRazorCpuSetPushMarkerStaticCallback() {
    LOG_DEBUG(Lib_RazorCpu, "(STUBBED) called");
}

s32 PS4_SYSV_ABI sceRazorCpuShutdownDataTags() {
    LOG_DEBUG(Lib_RazorCpu, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceRazorCpuStartCaptureInternal() {
    LOG_DEBUG(Lib_RazorCpu, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceRazorCpuStopCaptureInternal() {
    LOG_DEBUG(Lib_RazorCpu, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceRazorCpuSync() {
    LOG_DEBUG(Lib_RazorCpu, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceRazorCpuTagArray() {
    LOG_DEBUG(Lib_RazorCpu, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceRazorCpuTagBuffer() {
    LOG_DEBUG(Lib_RazorCpu, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceRazorCpuUnTagBuffer() {
    LOG_DEBUG(Lib_RazorCpu, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceRazorCpuWorkloadRunBegin() {
    LOG_DEBUG(Lib_RazorCpu, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceRazorCpuWorkloadRunEnd() {
    LOG_DEBUG(Lib_RazorCpu, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceRazorCpuWorkloadSubmit() {
    LOG_DEBUG(Lib_RazorCpu, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceRazorCpuWriteBookmark() {
    LOG_DEBUG(Lib_RazorCpu, "(STUBBED) called");
    return ORBIS_OK;
}

void RegisterLib(HleModuleDefinition& module) {
    auto& libSceRazorCpu = module.AddLibrary("libSceRazorCpu", 1, "libSceRazorCpu");
    LIB_FUNCTION(libSceRazorCpu, "JFzLJBlYIJE", sceRazorCpuBeginLogicalFileAccess);
    LIB_FUNCTION(libSceRazorCpu, "SfRTRZ1Sh+U", sceRazorCpuDisableFiberUserMarkers);
    LIB_FUNCTION(libSceRazorCpu, "gVioM9cbiDs", sceRazorCpuEndLogicalFileAccess);
    LIB_FUNCTION(libSceRazorCpu, "G90IIOtgFQ0", sceRazorCpuFiberLogNameChange);
    LIB_FUNCTION(libSceRazorCpu, "PAytDtFGpqY", sceRazorCpuFiberSwitch);
    LIB_FUNCTION(libSceRazorCpu, "sPhrQD31ClM", sceRazorCpuFlushOccurred);
    LIB_FUNCTION(libSceRazorCpu, "B782NptkGUc", sceRazorCpuGetDataTagStorageSize);
    LIB_FUNCTION(libSceRazorCpu, "EH9Au2RlSrE", sceRazorCpuGpuMarkerSync);
    LIB_FUNCTION(libSceRazorCpu, "A7oRMdaOJP8", sceRazorCpuInitDataTags);
    LIB_FUNCTION(libSceRazorCpu, "NFwh-J-BrI0", sceRazorCpuInitializeGpuMarkerContext);
    LIB_FUNCTION(libSceRazorCpu, "ElNyedXaa4o", sceRazorCpuInitializeInternal);
    LIB_FUNCTION(libSceRazorCpu, "EboejOQvLL4", sceRazorCpuIsCapturing);
    LIB_FUNCTION(libSceRazorCpu, "dnEdyY4+klQ", sceRazorCpuJobManagerDispatch);
    LIB_FUNCTION(libSceRazorCpu, "KP+TBWGHlgs", sceRazorCpuJobManagerJob);
    LIB_FUNCTION(libSceRazorCpu, "9FowWFMEIM8", sceRazorCpuJobManagerSequence);
    LIB_FUNCTION(libSceRazorCpu, "XCuZoBSVFG8", sceRazorCpuNamedSync);
    LIB_FUNCTION(libSceRazorCpu, "njGikRrxkC0", sceRazorCpuPlotValue);
    LIB_FUNCTION(libSceRazorCpu, "YpkGsMXP3ew", sceRazorCpuPopMarker);
    LIB_FUNCTION(libSceRazorCpu, "zw+celG7zSI", sceRazorCpuPushMarker);
    LIB_FUNCTION(libSceRazorCpu, "uZrOwuNJX-M", sceRazorCpuPushMarkerStatic);
    LIB_FUNCTION(libSceRazorCpu, "D0yUjM33QqU", sceRazorCpuResizeTaggedBuffer);
    LIB_FUNCTION(libSceRazorCpu, "jqYWaTfgZs0", sceRazorCpuSetPopMarkerCallback);
    LIB_FUNCTION(libSceRazorCpu, "DJsHcEb94n0", sceRazorCpuSetPushMarkerCallback);
    LIB_FUNCTION(libSceRazorCpu, "EZtqozPTS4M", sceRazorCpuSetPushMarkerStaticCallback);
    LIB_FUNCTION(libSceRazorCpu, "emklx7RK-LY", sceRazorCpuShutdownDataTags);
    LIB_FUNCTION(libSceRazorCpu, "TIytAjYeaik", sceRazorCpuStartCaptureInternal);
    LIB_FUNCTION(libSceRazorCpu, "jWpkVWdMrsM", sceRazorCpuStopCaptureInternal);
    LIB_FUNCTION(libSceRazorCpu, "Ax7NjOzctIM", sceRazorCpuSync);
    LIB_FUNCTION(libSceRazorCpu, "we3oTKSPSTw", sceRazorCpuTagArray);
    LIB_FUNCTION(libSceRazorCpu, "vyjdThnQfQQ", sceRazorCpuTagBuffer);
    LIB_FUNCTION(libSceRazorCpu, "0yNHPIkVTmw", sceRazorCpuUnTagBuffer);
    LIB_FUNCTION(libSceRazorCpu, "Crha9LvwvJM", sceRazorCpuWorkloadRunBegin);
    LIB_FUNCTION(libSceRazorCpu, "q1GxBfGHO0s", sceRazorCpuWorkloadRunEnd);
    LIB_FUNCTION(libSceRazorCpu, "6rUvx-6QmYc", sceRazorCpuWorkloadSubmit);
    LIB_FUNCTION(libSceRazorCpu, "G3brhegfyNg", sceRazorCpuWriteBookmark);
}

} // namespace Libraries::RazorCpu