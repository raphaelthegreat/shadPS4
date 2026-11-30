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
    module.AddExports("libSceRazorCpu", 1, "libSceRazorCpu",
                      Hle::Export::Func<&sceRazorCpuBeginLogicalFileAccess, "JFzLJBlYIJE">,
                      Hle::Export::Func<&sceRazorCpuDisableFiberUserMarkers, "SfRTRZ1Sh+U">,
                      Hle::Export::Func<&sceRazorCpuEndLogicalFileAccess, "gVioM9cbiDs">,
                      Hle::Export::Func<&sceRazorCpuFiberLogNameChange, "G90IIOtgFQ0">,
                      Hle::Export::Func<&sceRazorCpuFiberSwitch, "PAytDtFGpqY">,
                      Hle::Export::Func<&sceRazorCpuFlushOccurred, "sPhrQD31ClM">,
                      Hle::Export::Func<&sceRazorCpuGetDataTagStorageSize, "B782NptkGUc">,
                      Hle::Export::Func<&sceRazorCpuGpuMarkerSync, "EH9Au2RlSrE">,
                      Hle::Export::Func<&sceRazorCpuInitDataTags, "A7oRMdaOJP8">,
                      Hle::Export::Func<&sceRazorCpuInitializeGpuMarkerContext, "NFwh-J-BrI0">,
                      Hle::Export::Func<&sceRazorCpuInitializeInternal, "ElNyedXaa4o">,
                      Hle::Export::Func<&sceRazorCpuIsCapturing, "EboejOQvLL4">,
                      Hle::Export::Func<&sceRazorCpuJobManagerDispatch, "dnEdyY4+klQ">,
                      Hle::Export::Func<&sceRazorCpuJobManagerJob, "KP+TBWGHlgs">,
                      Hle::Export::Func<&sceRazorCpuJobManagerSequence, "9FowWFMEIM8">,
                      Hle::Export::Func<&sceRazorCpuNamedSync, "XCuZoBSVFG8">,
                      Hle::Export::Func<&sceRazorCpuPlotValue, "njGikRrxkC0">,
                      Hle::Export::Func<&sceRazorCpuPopMarker, "YpkGsMXP3ew">,
                      Hle::Export::Func<&sceRazorCpuPushMarker, "zw+celG7zSI">,
                      Hle::Export::Func<&sceRazorCpuPushMarkerStatic, "uZrOwuNJX-M">,
                      Hle::Export::Func<&sceRazorCpuResizeTaggedBuffer, "D0yUjM33QqU">,
                      Hle::Export::Func<&sceRazorCpuSetPopMarkerCallback, "jqYWaTfgZs0">,
                      Hle::Export::Func<&sceRazorCpuSetPushMarkerCallback, "DJsHcEb94n0">,
                      Hle::Export::Func<&sceRazorCpuSetPushMarkerStaticCallback, "EZtqozPTS4M">,
                      Hle::Export::Func<&sceRazorCpuShutdownDataTags, "emklx7RK-LY">,
                      Hle::Export::Func<&sceRazorCpuStartCaptureInternal, "TIytAjYeaik">,
                      Hle::Export::Func<&sceRazorCpuStopCaptureInternal, "jWpkVWdMrsM">,
                      Hle::Export::Func<&sceRazorCpuSync, "Ax7NjOzctIM">,
                      Hle::Export::Func<&sceRazorCpuTagArray, "we3oTKSPSTw">,
                      Hle::Export::Func<&sceRazorCpuTagBuffer, "vyjdThnQfQQ">,
                      Hle::Export::Func<&sceRazorCpuUnTagBuffer, "0yNHPIkVTmw">,
                      Hle::Export::Func<&sceRazorCpuWorkloadRunBegin, "Crha9LvwvJM">,
                      Hle::Export::Func<&sceRazorCpuWorkloadRunEnd, "q1GxBfGHO0s">,
                      Hle::Export::Func<&sceRazorCpuWorkloadSubmit, "6rUvx-6QmYc">,
                      Hle::Export::Func<&sceRazorCpuWriteBookmark, "G3brhegfyNg">);
}

} // namespace Libraries::RazorCpu