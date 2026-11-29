// SPDX-FileCopyrightText: Copyright 2024 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include "common/logging/log.h"
#include "core/libraries/error_codes.h"
#include "core/libraries/libs.h"
#include "core/libraries/ngs2/ngs2.h"
#include "core/libraries/ngs2/ngs2_custom.h"
#include "core/libraries/ngs2/ngs2_error.h"
#include "core/libraries/ngs2/ngs2_geom.h"
#include "core/libraries/ngs2/ngs2_impl.h"
#include "core/libraries/ngs2/ngs2_pan.h"
#include "core/libraries/ngs2/ngs2_report.h"

namespace Libraries::Ngs2 {

// Ngs2

s32 PS4_SYSV_ABI sceNgs2CalcWaveformBlock(const OrbisNgs2WaveformFormat* format, u32 samplePos,
                                          u32 numSamples, OrbisNgs2WaveformBlock* outBlock) {
    LOG_ERROR(Lib_Ngs2, "samplePos = {}, numSamples = {}", samplePos, numSamples);
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNgs2GetWaveformFrameInfo(const OrbisNgs2WaveformFormat* format,
                                             u32* outFrameSize, u32* outNumFrameSamples,
                                             u32* outUnitsPerFrame, u32* outNumDelaySamples) {
    LOG_ERROR(Lib_Ngs2, "called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNgs2ParseWaveformData(const void* data, size_t dataSize,
                                          OrbisNgs2WaveformInfo* outInfo) {
    LOG_ERROR(Lib_Ngs2, "dataSize = {}", dataSize);
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNgs2ParseWaveformFile(const char* path, u64 offset,
                                          OrbisNgs2WaveformInfo* outInfo) {
    LOG_ERROR(Lib_Ngs2, "path = {}, offset = {}", path, offset);
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNgs2ParseWaveformUser(OrbisNgs2ParseReadHandler handler, uintptr_t userData,
                                          OrbisNgs2WaveformInfo* outInfo) {
    LOG_ERROR(Lib_Ngs2, "userData = {}", userData);
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNgs2RackCreate(OrbisNgs2Handle systemHandle, u32 rackId,
                                   const OrbisNgs2RackOption* option,
                                   const OrbisNgs2ContextBufferInfo* bufferInfo,
                                   OrbisNgs2Handle* outHandle) {
    return Impl::RackCreate(systemHandle, rackId, option, bufferInfo, outHandle);
}

s32 PS4_SYSV_ABI sceNgs2RackCreateWithAllocator(OrbisNgs2Handle systemHandle, u32 rackId,
                                                const OrbisNgs2RackOption* option,
                                                const OrbisNgs2BufferAllocator* allocator,
                                                OrbisNgs2Handle* outHandle) {
    return Impl::RackCreateWithAllocator(systemHandle, rackId, option, allocator, outHandle);
}

s32 PS4_SYSV_ABI sceNgs2RackDestroy(OrbisNgs2Handle rackHandle,
                                    OrbisNgs2ContextBufferInfo* outBufferInfo) {
    return Impl::RackDestroy(rackHandle, outBufferInfo);
}

s32 PS4_SYSV_ABI sceNgs2RackGetInfo(OrbisNgs2Handle rackHandle, OrbisNgs2RackInfo* outInfo,
                                    size_t infoSize) {
    return Impl::RackGetInfo(rackHandle, outInfo, infoSize);
}

s32 PS4_SYSV_ABI sceNgs2RackGetUserData(OrbisNgs2Handle rackHandle, uintptr_t* outUserData) {
    return Impl::RackGetUserData(rackHandle, outUserData);
}

s32 PS4_SYSV_ABI sceNgs2RackGetVoiceHandle(OrbisNgs2Handle rackHandle, u32 voiceIndex,
                                           OrbisNgs2Handle* outHandle) {
    return Impl::RackGetVoiceHandle(rackHandle, voiceIndex, outHandle);
}

s32 PS4_SYSV_ABI sceNgs2RackLock(OrbisNgs2Handle rackHandle) {
    LOG_ERROR(Lib_Ngs2, "called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNgs2RackQueryBufferSize(u32 rackId, const OrbisNgs2RackOption* option,
                                            OrbisNgs2ContextBufferInfo* outBufferInfo) {
    return Impl::RackQueryBufferSize(rackId, option, outBufferInfo);
}

s32 PS4_SYSV_ABI sceNgs2RackSetUserData(OrbisNgs2Handle rackHandle, uintptr_t userData) {
    return Impl::RackSetUserData(rackHandle, userData);
}

s32 PS4_SYSV_ABI sceNgs2RackUnlock(OrbisNgs2Handle rackHandle) {
    LOG_ERROR(Lib_Ngs2, "called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNgs2SystemCreate(const OrbisNgs2SystemOption* option,
                                     const OrbisNgs2ContextBufferInfo* bufferInfo,
                                     OrbisNgs2Handle* outHandle) {
    return Impl::SystemCreate(option, bufferInfo, outHandle);
}

s32 PS4_SYSV_ABI sceNgs2SystemCreateWithAllocator(const OrbisNgs2SystemOption* option,
                                                  const OrbisNgs2BufferAllocator* allocator,
                                                  OrbisNgs2Handle* outHandle) {
    return Impl::SystemCreateWithAllocator(option, allocator, outHandle);
}

s32 PS4_SYSV_ABI sceNgs2SystemDestroy(OrbisNgs2Handle systemHandle,
                                      OrbisNgs2ContextBufferInfo* outBufferInfo) {
    return Impl::SystemDestroy(systemHandle, outBufferInfo);
}

s32 PS4_SYSV_ABI sceNgs2SystemEnumHandles(OrbisNgs2Handle* aOutHandle, u32 maxHandles) {
    return Impl::SystemEnumHandles(aOutHandle, maxHandles);
}

s32 PS4_SYSV_ABI sceNgs2SystemEnumRackHandles(OrbisNgs2Handle systemHandle,
                                              OrbisNgs2Handle* aOutHandle, u32 maxHandles) {
    return Impl::SystemEnumRackHandles(systemHandle, aOutHandle, maxHandles);
}

s32 PS4_SYSV_ABI sceNgs2SystemGetInfo(OrbisNgs2Handle rackHandle, OrbisNgs2SystemInfo* outInfo,
                                      size_t infoSize) {
    return Impl::SystemGetInfo(rackHandle, outInfo, infoSize);
}

s32 PS4_SYSV_ABI sceNgs2SystemGetUserData(OrbisNgs2Handle systemHandle, uintptr_t* outUserData) {
    return Impl::SystemGetUserData(systemHandle, outUserData);
}

s32 PS4_SYSV_ABI sceNgs2SystemLock(OrbisNgs2Handle systemHandle) {
    if (!systemHandle) {
        LOG_ERROR(Lib_Ngs2, "systemHandle is nullptr");
        return ORBIS_NGS2_ERROR_INVALID_SYSTEM_HANDLE;
    }
    LOG_ERROR(Lib_Ngs2, "called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNgs2SystemQueryBufferSize(const OrbisNgs2SystemOption* option,
                                              OrbisNgs2ContextBufferInfo* outBufferInfo) {
    return Impl::SystemQueryBufferSize(option, outBufferInfo);
}

s32 PS4_SYSV_ABI sceNgs2SystemRender(OrbisNgs2Handle systemHandle,
                                     const OrbisNgs2RenderBufferInfo* aBufferInfo,
                                     u32 numBufferInfo) {
    return Impl::SystemRender(systemHandle, aBufferInfo, numBufferInfo);
}

static s32 PS4_SYSV_ABI sceNgs2SystemResetOption(OrbisNgs2SystemOption* outOption) {
    static const OrbisNgs2SystemOption option = {
        sizeof(OrbisNgs2SystemOption), "", 0, 512, 256, 48000, {0}};

    if (!outOption) {
        LOG_ERROR(Lib_Ngs2, "Invalid system option address {}", (void*)outOption);
        return ORBIS_NGS2_ERROR_INVALID_OPTION_ADDRESS;
    }
    *outOption = option;

    LOG_INFO(Lib_Ngs2, "called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNgs2SystemSetGrainSamples(OrbisNgs2Handle systemHandle, u32 numSamples) {
    return Impl::SystemSetGrainSamples(systemHandle, numSamples);
}

s32 PS4_SYSV_ABI sceNgs2SystemSetSampleRate(OrbisNgs2Handle systemHandle, u32 sampleRate) {
    return Impl::SystemSetSampleRate(systemHandle, sampleRate);
}

s32 PS4_SYSV_ABI sceNgs2SystemSetUserData(OrbisNgs2Handle systemHandle, uintptr_t userData) {
    return Impl::SystemSetUserData(systemHandle, userData);
}

s32 PS4_SYSV_ABI sceNgs2SystemUnlock(OrbisNgs2Handle systemHandle) {
    if (!systemHandle) {
        LOG_ERROR(Lib_Ngs2, "systemHandle is nullptr");
        return ORBIS_NGS2_ERROR_INVALID_SYSTEM_HANDLE;
    }
    LOG_ERROR(Lib_Ngs2, "called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNgs2VoiceControl(OrbisNgs2Handle voiceHandle,
                                     const OrbisNgs2VoiceParamHeader* paramList) {
    return Impl::VoiceControl(voiceHandle, paramList);
}

s32 PS4_SYSV_ABI sceNgs2VoiceGetMatrixInfo(OrbisNgs2Handle voiceHandle, u32 matrixId,
                                           OrbisNgs2VoiceMatrixInfo* outInfo, size_t outInfoSize) {
    LOG_ERROR(Lib_Ngs2, "matrixId = {}, outInfoSize = {}", matrixId, outInfoSize);
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNgs2VoiceGetOwner(OrbisNgs2Handle voiceHandle, OrbisNgs2Handle* outRackHandle,
                                      u32* outVoiceId) {
    return Impl::VoiceGetOwner(voiceHandle, outRackHandle, outVoiceId);
}

s32 PS4_SYSV_ABI sceNgs2VoiceGetPortInfo(OrbisNgs2Handle voiceHandle, u32 port,
                                         OrbisNgs2VoicePortInfo* outInfo, size_t outInfoSize) {
    LOG_ERROR(Lib_Ngs2, "port = {}, outInfoSize = {}", port, outInfoSize);
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNgs2VoiceGetState(OrbisNgs2Handle voiceHandle, OrbisNgs2VoiceState* outState,
                                      size_t stateSize) {
    return Impl::VoiceGetState(voiceHandle, outState, stateSize);
}

s32 PS4_SYSV_ABI sceNgs2VoiceGetStateFlags(OrbisNgs2Handle voiceHandle, u32* outStateFlags) {
    return Impl::VoiceGetStateFlags(voiceHandle, outStateFlags);
}

// Ngs2Custom

s32 PS4_SYSV_ABI sceNgs2CustomRackGetModuleInfo(OrbisNgs2Handle rackHandle, u32 moduleIndex,
                                                OrbisNgs2CustomModuleInfo* outInfo,
                                                size_t infoSize) {
    LOG_ERROR(Lib_Ngs2, "moduleIndex = {}, infoSize = {}", moduleIndex, infoSize);
    return ORBIS_OK;
}

// Ngs2Geom

s32 PS4_SYSV_ABI sceNgs2GeomResetListenerParam(OrbisNgs2GeomListenerParam* outListenerParam) {
    LOG_ERROR(Lib_Ngs2, "called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNgs2GeomResetSourceParam(OrbisNgs2GeomSourceParam* outSourceParam) {
    LOG_ERROR(Lib_Ngs2, "called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNgs2GeomCalcListener(const OrbisNgs2GeomListenerParam* param,
                                         OrbisNgs2GeomListenerWork* outWork, u32 flags) {
    LOG_ERROR(Lib_Ngs2, "flags = {}", flags);
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNgs2GeomApply(const OrbisNgs2GeomListenerWork* listener,
                                  const OrbisNgs2GeomSourceParam* source,
                                  OrbisNgs2GeomAttribute* outAttrib, u32 flags) {
    LOG_ERROR(Lib_Ngs2, "flags = {}", flags);
    return ORBIS_OK;
}

// Ngs2Pan

s32 PS4_SYSV_ABI sceNgs2PanInit(OrbisNgs2PanWork* work, const float* aSpeakerAngle, float unitAngle,
                                u32 numSpeakers) {
    LOG_ERROR(Lib_Ngs2, "unitAngle = {}, numSpeakers = {}", unitAngle, numSpeakers);
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNgs2PanGetVolumeMatrix(OrbisNgs2PanWork* work, const OrbisNgs2PanParam* aParam,
                                           u32 numParams, u32 matrixFormat,
                                           float* outVolumeMatrix) {
    LOG_ERROR(Lib_Ngs2, "numParams = {}, matrixFormat = {}", numParams, matrixFormat);
    return ORBIS_OK;
}

// Ngs2Report

s32 PS4_SYSV_ABI sceNgs2ReportRegisterHandler(u32 reportType, OrbisNgs2ReportHandler handler,
                                              uintptr_t userData, OrbisNgs2Handle* outHandle) {
    LOG_INFO(Lib_Ngs2, "reportType = {}, userData = {}", reportType, userData);
    if (!handler) {
        LOG_ERROR(Lib_Ngs2, "handler is nullptr");
        return ORBIS_NGS2_ERROR_INVALID_REPORT_HANDLE;
    }
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNgs2ReportUnregisterHandler(OrbisNgs2Handle reportHandle) {
    if (!reportHandle) {
        LOG_ERROR(Lib_Ngs2, "reportHandle is nullptr");
        return ORBIS_NGS2_ERROR_INVALID_REPORT_HANDLE;
    }
    LOG_INFO(Lib_Ngs2, "called");
    return ORBIS_OK;
}

// Unknown

int PS4_SYSV_ABI sceNgs2FftInit() {
    LOG_ERROR(Lib_Ngs2, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNgs2FftProcess() {
    LOG_ERROR(Lib_Ngs2, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNgs2FftQuerySize() {
    LOG_ERROR(Lib_Ngs2, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNgs2JobSchedulerResetOption() {
    LOG_ERROR(Lib_Ngs2, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNgs2ModuleArrayEnumItems() {
    LOG_ERROR(Lib_Ngs2, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNgs2ModuleEnumConfigs() {
    LOG_ERROR(Lib_Ngs2, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNgs2ModuleQueueEnumItems() {
    LOG_ERROR(Lib_Ngs2, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNgs2RackQueryInfo() {
    LOG_ERROR(Lib_Ngs2, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNgs2RackRunCommands() {
    LOG_ERROR(Lib_Ngs2, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNgs2SystemQueryInfo() {
    LOG_ERROR(Lib_Ngs2, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNgs2SystemRunCommands() {
    LOG_ERROR(Lib_Ngs2, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNgs2SystemSetLoudThreshold() {
    LOG_ERROR(Lib_Ngs2, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNgs2StreamCreate() {
    LOG_ERROR(Lib_Ngs2, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNgs2StreamCreateWithAllocator() {
    LOG_ERROR(Lib_Ngs2, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNgs2StreamDestroy() {
    LOG_ERROR(Lib_Ngs2, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNgs2StreamQueryBufferSize() {
    LOG_ERROR(Lib_Ngs2, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNgs2StreamQueryInfo() {
    LOG_ERROR(Lib_Ngs2, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNgs2StreamResetOption() {
    LOG_ERROR(Lib_Ngs2, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNgs2StreamRunCommands() {
    LOG_ERROR(Lib_Ngs2, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNgs2VoiceQueryInfo() {
    LOG_ERROR(Lib_Ngs2, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNgs2VoiceRunCommands() {
    LOG_ERROR(Lib_Ngs2, "(STUBBED) called");
    return ORBIS_OK;
}

void RegisterLib(HleModuleDefinition& module) {
    auto& libSceNgs2 = module.AddLibrary("libSceNgs2", 1, "libSceNgs2");
    LIB_FUNCTION(libSceNgs2, "3pCNbVM11UA", sceNgs2CalcWaveformBlock);
    LIB_FUNCTION(libSceNgs2, "6qN1zaEZuN0", sceNgs2CustomRackGetModuleInfo);
    LIB_FUNCTION(libSceNgs2, "Kg1MA5j7KFk", sceNgs2FftInit);
    LIB_FUNCTION(libSceNgs2, "D8eCqBxSojA", sceNgs2FftProcess);
    LIB_FUNCTION(libSceNgs2, "-YNfTO6KOMY", sceNgs2FftQuerySize);
    LIB_FUNCTION(libSceNgs2, "eF8yRCC6W64", sceNgs2GeomApply);
    LIB_FUNCTION(libSceNgs2, "1WsleK-MTkE", sceNgs2GeomCalcListener);
    LIB_FUNCTION(libSceNgs2, "7Lcfo8SmpsU", sceNgs2GeomResetListenerParam);
    LIB_FUNCTION(libSceNgs2, "0lbbayqDNoE", sceNgs2GeomResetSourceParam);
    LIB_FUNCTION(libSceNgs2, "ekGJmmoc8j4", sceNgs2GetWaveformFrameInfo);
    LIB_FUNCTION(libSceNgs2, "BcoPfWfpvVI", sceNgs2JobSchedulerResetOption);
    LIB_FUNCTION(libSceNgs2, "EEemGEQCjO8", sceNgs2ModuleArrayEnumItems);
    LIB_FUNCTION(libSceNgs2, "TaoNtmMKkXQ", sceNgs2ModuleEnumConfigs);
    LIB_FUNCTION(libSceNgs2, "ve6bZi+1sYQ", sceNgs2ModuleQueueEnumItems);
    LIB_FUNCTION(libSceNgs2, "gbMKV+8Enuo", sceNgs2PanGetVolumeMatrix);
    LIB_FUNCTION(libSceNgs2, "xa8oL9dmXkM", sceNgs2PanInit);
    LIB_FUNCTION(libSceNgs2, "hyVLT2VlOYk", sceNgs2ParseWaveformData);
    LIB_FUNCTION(libSceNgs2, "iprCTXPVWMI", sceNgs2ParseWaveformFile);
    LIB_FUNCTION(libSceNgs2, "t9T0QM17Kvo", sceNgs2ParseWaveformUser);
    LIB_FUNCTION(libSceNgs2, "cLV4aiT9JpA", sceNgs2RackCreate);
    LIB_FUNCTION(libSceNgs2, "U546k6orxQo", sceNgs2RackCreateWithAllocator);
    LIB_FUNCTION(libSceNgs2, "lCqD7oycmIM", sceNgs2RackDestroy);
    LIB_FUNCTION(libSceNgs2, "M4LYATRhRUE", sceNgs2RackGetInfo);
    LIB_FUNCTION(libSceNgs2, "Mn4XNDg03XY", sceNgs2RackGetUserData);
    LIB_FUNCTION(libSceNgs2, "MwmHz8pAdAo", sceNgs2RackGetVoiceHandle);
    LIB_FUNCTION(libSceNgs2, "MzTa7VLjogY", sceNgs2RackLock);
    LIB_FUNCTION(libSceNgs2, "0eFLVCfWVds", sceNgs2RackQueryBufferSize);
    LIB_FUNCTION(libSceNgs2, "TZqb8E-j3dY", sceNgs2RackQueryInfo);
    LIB_FUNCTION(libSceNgs2, "MI2VmBx2RbM", sceNgs2RackRunCommands);
    LIB_FUNCTION(libSceNgs2, "JNTMIaBIbV4", sceNgs2RackSetUserData);
    LIB_FUNCTION(libSceNgs2, "++YZ7P9e87U", sceNgs2RackUnlock);
    LIB_FUNCTION(libSceNgs2, "uBIN24Tv2MI", sceNgs2ReportRegisterHandler);
    LIB_FUNCTION(libSceNgs2, "nPzb7Ly-VjE", sceNgs2ReportUnregisterHandler);
    LIB_FUNCTION(libSceNgs2, "koBbCMvOKWw", sceNgs2SystemCreate);
    LIB_FUNCTION(libSceNgs2, "mPYgU4oYpuY", sceNgs2SystemCreateWithAllocator);
    LIB_FUNCTION(libSceNgs2, "u-WrYDaJA3k", sceNgs2SystemDestroy);
    LIB_FUNCTION(libSceNgs2, "vubFP0T6MP0", sceNgs2SystemEnumHandles);
    LIB_FUNCTION(libSceNgs2, "U-+7HsswcIs", sceNgs2SystemEnumRackHandles);
    LIB_FUNCTION(libSceNgs2, "vU7TQ62pItw", sceNgs2SystemGetInfo);
    LIB_FUNCTION(libSceNgs2, "4lFaRxd-aLs", sceNgs2SystemGetUserData);
    LIB_FUNCTION(libSceNgs2, "gThZqM5PYlQ", sceNgs2SystemLock);
    LIB_FUNCTION(libSceNgs2, "pgFAiLR5qT4", sceNgs2SystemQueryBufferSize);
    LIB_FUNCTION(libSceNgs2, "3oIK7y7O4k0", sceNgs2SystemQueryInfo);
    LIB_FUNCTION(libSceNgs2, "i0VnXM-C9fc", sceNgs2SystemRender);
    LIB_FUNCTION(libSceNgs2, "AQkj7C0f3PY", sceNgs2SystemResetOption);
    LIB_FUNCTION(libSceNgs2, "gXiormHoZZ4", sceNgs2SystemRunCommands);
    LIB_FUNCTION(libSceNgs2, "l4Q2dWEH6UM", sceNgs2SystemSetGrainSamples);
    LIB_FUNCTION(libSceNgs2, "Wdlx0ZFTV9s", sceNgs2SystemSetLoudThreshold);
    LIB_FUNCTION(libSceNgs2, "-tbc2SxQD60", sceNgs2SystemSetSampleRate);
    LIB_FUNCTION(libSceNgs2, "GZB2v0XnG0k", sceNgs2SystemSetUserData);
    LIB_FUNCTION(libSceNgs2, "JXRC5n0RQls", sceNgs2SystemUnlock);
    LIB_FUNCTION(libSceNgs2, "sU2St3agdjg", sceNgs2StreamCreate);
    LIB_FUNCTION(libSceNgs2, "I+RLwaauggA", sceNgs2StreamCreateWithAllocator);
    LIB_FUNCTION(libSceNgs2, "bfoMXnTRtwE", sceNgs2StreamDestroy);
    LIB_FUNCTION(libSceNgs2, "dxulc33msHM", sceNgs2StreamQueryBufferSize);
    LIB_FUNCTION(libSceNgs2, "rfw6ufRsmow", sceNgs2StreamQueryInfo);
    LIB_FUNCTION(libSceNgs2, "q+2W8YdK0F8", sceNgs2StreamResetOption);
    LIB_FUNCTION(libSceNgs2, "qQHCi9pjDps", sceNgs2StreamRunCommands);
    LIB_FUNCTION(libSceNgs2, "uu94irFOGpA", sceNgs2VoiceControl);
    LIB_FUNCTION(libSceNgs2, "jjBVvPN9964", sceNgs2VoiceGetMatrixInfo);
    LIB_FUNCTION(libSceNgs2, "W-Z8wWMBnhk", sceNgs2VoiceGetOwner);
    LIB_FUNCTION(libSceNgs2, "WCayTgob7-o", sceNgs2VoiceGetPortInfo);
    LIB_FUNCTION(libSceNgs2, "-TOuuAQ-buE", sceNgs2VoiceGetState);
    LIB_FUNCTION(libSceNgs2, "rEh728kXk3w", sceNgs2VoiceGetStateFlags);
    LIB_FUNCTION(libSceNgs2, "9eic4AmjGVI", sceNgs2VoiceQueryInfo);
    LIB_FUNCTION(libSceNgs2, "AbYvTOZ8Pts", sceNgs2VoiceRunCommands);
};

} // namespace Libraries::Ngs2
