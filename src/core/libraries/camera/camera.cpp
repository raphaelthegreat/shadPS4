// SPDX-FileCopyrightText: Copyright 2025-2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include "common/elf_info.h"
#include "common/logging/log.h"
#include "core/emulator_settings.h"
#include "core/libraries/camera/camera.h"
#include "core/libraries/camera/camera_helpers.h"
#include "core/libraries/error_codes.h"
#include "core/libraries/kernel/memory.h"
#include "core/libraries/kernel/process.h"
#include "core/libraries/libs.h"
#include "core/memory/kernel.h"

#include <utility>

#include <thread>
#include "SDL3/SDL_camera.h"

namespace Libraries::Camera {

struct LibkernelImports {
    Hle::Import::Func<&Kernel::sceKernelMapNamedSystemFlexibleMemory, "kc+LEEIYakc">
        sceKernelMapNamedSystemFlexibleMemory;
};

static const LibkernelImports* g_libkernel{};

bool g_library_opened = false;
s32 g_firmware_version = 0;

static s32 g_handles = 0;
static constexpr s32 c_width = 1280, c_height = 800;

static u16 *raw16_buffer1{}, *raw16_buffer2{};
static u8 *raw8_buffer1{}, *raw8_buffer2{};

SDL_Camera* sdl_camera = nullptr;
OrbisCameraConfigExtention output_config0, output_config1;

s32 PS4_SYSV_ABI sceCameraAccGetData() {
    LOG_ERROR(Lib_Camera, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceCameraChangeAppModuleState() {
    LOG_ERROR(Lib_Camera, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceCameraClose(s32 handle) {
    LOG_INFO(Lib_Camera, "called, handle: {}", handle);
    if (handle < 1) {
        return ORBIS_CAMERA_ERROR_PARAM;
    }
    if (!g_library_opened) {
        return ORBIS_CAMERA_ERROR_NOT_OPEN;
    }

    // Decrement handles on close.
    // If no handles remain, then the library itself is considered closed.
    if (--g_handles == 0) {
        g_library_opened = false;
    }

    if (sdl_camera) {
        SDL_CloseCamera(sdl_camera);
    }

    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceCameraCloseByHandle(s32 handle) {
    LOG_DEBUG(Lib_Camera, "called");
    if (handle < 1) {
        return ORBIS_CAMERA_ERROR_PARAM;
    }
    if (!g_library_opened) {
        return ORBIS_CAMERA_ERROR_NOT_OPEN;
    }

    // Decrement handles on close.
    // If no handles remain, then the library itself is considered closed.
    if (--g_handles == 0) {
        g_library_opened = false;
    }
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceCameraGetFrameData(s32 handle, OrbisCameraFrameData* frame_data) {
    if (frame_data == nullptr) {
        return ORBIS_CAMERA_ERROR_PARAM;
    }
    LOG_DEBUG(Lib_Camera, "called, read mode: {:#x}", frame_data->readMode);
    frame_data->status[0] = -1;
    frame_data->status[1] = -1;
    if (handle < 1 || frame_data->sizeThis > 584) {
        return ORBIS_CAMERA_ERROR_PARAM;
    }
    if (!g_library_opened || !sdl_camera) {
        return ORBIS_CAMERA_ERROR_NOT_OPEN;
    }
    if (EmulatorSettings.GetCameraId() == -1) {
        return ORBIS_CAMERA_ERROR_NOT_CONNECTED;
    }
    Uint64 timestampNS = 0;
    static SDL_Surface* frame = nullptr;
    if (frame) { // release previous frame, if it exists
        SDL_ReleaseCameraFrame(sdl_camera, frame);
    }
    frame = SDL_AcquireCameraFrame(sdl_camera, &timestampNS);

    frame_data->status[0] = frame != nullptr ? 1 : -1;
    frame_data->status[1] = frame != nullptr ? 1 : -1;
    if (!frame) {
        switch (output_config0.format.formatLevel0) {
        case ORBIS_CAMERA_FORMAT_YUV422:
            frame_data->pFramePointerList[0][0] = raw16_buffer1;
            break;
        case ORBIS_CAMERA_FORMAT_RAW16:
            frame_data->pFramePointerList[0][0] = raw16_buffer1;
            break;
        case ORBIS_CAMERA_FORMAT_RAW8:
            frame_data->pFramePointerList[0][0] = raw8_buffer1;
            break;
        default:
            UNREACHABLE();
        }
        switch (output_config1.format.formatLevel0) {
        case ORBIS_CAMERA_FORMAT_YUV422:
            frame_data->pFramePointerList[1][0] = raw16_buffer2;
            break;
        case ORBIS_CAMERA_FORMAT_RAW16:
            frame_data->pFramePointerList[1][0] = raw16_buffer2;
            break;
        case ORBIS_CAMERA_FORMAT_RAW8:
            frame_data->pFramePointerList[1][0] = raw8_buffer2;
            break;
        default:
            UNREACHABLE();
        }
        return frame_data->pFramePointerList[0][0] == nullptr ? ORBIS_CAMERA_ERROR_BUSY : ORBIS_OK;
    }

    switch (output_config0.format.formatLevel0) {
    case ORBIS_CAMERA_FORMAT_YUV422:
        std::memcpy(raw16_buffer1, frame->pixels, c_width * c_height * sizeof(u16));
        frame_data->pFramePointerList[0][0] = raw16_buffer1;
        break;
    case ORBIS_CAMERA_FORMAT_RAW16:
        ConvertYUY2ToRAW16((u8*)frame->pixels, raw16_buffer1, c_width, c_height);
        frame_data->pFramePointerList[0][0] = raw16_buffer1;
        break;
    case ORBIS_CAMERA_FORMAT_RAW8:
        ConvertYUY2ToRAW8((u8*)frame->pixels, raw8_buffer1, c_width, c_height);
        frame_data->pFramePointerList[0][0] = raw8_buffer1;
        break;
    default:
        UNREACHABLE();
    }
    switch (output_config1.format.formatLevel0) {
    case ORBIS_CAMERA_FORMAT_YUV422:
        std::memcpy(raw16_buffer2, frame->pixels, c_width * c_height * sizeof(u16));
        frame_data->pFramePointerList[1][0] = raw16_buffer2;
        break;
    case ORBIS_CAMERA_FORMAT_RAW16:
        ConvertYUY2ToRAW16((u8*)frame->pixels, raw16_buffer2, c_width, c_height);
        frame_data->pFramePointerList[1][0] = raw16_buffer2;
        break;
    case ORBIS_CAMERA_FORMAT_RAW8:
        ConvertYUY2ToRAW8((u8*)frame->pixels, raw8_buffer2, c_width, c_height);
        frame_data->pFramePointerList[1][0] = raw8_buffer2;
        break;
    default:
        UNREACHABLE();
    }
    frame_data->meta.format[0][0] = output_config0.format.formatLevel0;
    frame_data->meta.format[1][0] = output_config1.format.formatLevel0;
    frame_data->frameSize[0][0] =
        c_width * c_height * SizeOfBaseFormat(output_config0.format.formatLevel0);
    frame_data->frameSize[1][0] =
        c_width * c_height * SizeOfBaseFormat(output_config1.format.formatLevel0);

    // on older firmwares, this wasn't present, and the original library also checks struct size
    // instead of the SDK version, and without this check, we'd smash the stack in those games
    if (frame_data->sizeThis == 584) {
        // not fully correct, but good enough
        frame_data->pFramePointerListGarlic[0][0] = frame_data->pFramePointerList[0][0];
        frame_data->pFramePointerListGarlic[1][0] = frame_data->pFramePointerList[1][0];
    }
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceCameraIsAttached(s32 index) {
    static bool first_log = true;
    if (first_log) {
        LOG_INFO(Lib_Camera, "called");
        first_log = false;
    } else {
        LOG_DEBUG(Lib_Camera, "called");
    }
    if (index != 0) {
        return ORBIS_CAMERA_ERROR_PARAM;
    }
    // 0 = disconnected, 1 = connected
    return EmulatorSettings.GetCameraId() == -1 ? 0 : 1;
}

s32 PS4_SYSV_ABI sceCameraIsConfigChangeDone() {
    LOG_ERROR(Lib_Camera, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceCameraIsValidFrameData(s32 handle, OrbisCameraFrameData* frame_data) {
    LOG_DEBUG(Lib_Camera, "called");
    if (handle < 1 || frame_data == nullptr || frame_data->sizeThis > 584) {
        return ORBIS_CAMERA_ERROR_PARAM;
    }
    if (!g_library_opened) {
        return ORBIS_CAMERA_ERROR_NOT_OPEN;
    }

    return frame_data->status[0] == 1 && frame_data->status[1] == 1;
}

s32 PS4_SYSV_ABI sceCameraOpen(Libraries::UserService::OrbisUserServiceUserId user_id, s32 type,
                               s32 index, OrbisCameraOpenParameter* param) {
    LOG_INFO(Lib_Camera, "called");
    if (user_id != Libraries::UserService::ORBIS_USER_SERVICE_USER_ID_SYSTEM || type != 0 ||
        index != 0) {
        LOG_ERROR(Lib_Camera, "ORBIS_CAMERA_ERROR_PARAM");
        return ORBIS_CAMERA_ERROR_PARAM;
    }

    static bool buffers_initialized = false;

    if (!buffers_initialized) {
        constexpr s32 camera_system_mem_size = 0xfd0000;
        VAddr camera_garlic_pool = 0xfd0000000;

        s32 ret = g_libkernel->sceKernelMapNamedSystemFlexibleMemory(
            &camera_garlic_pool, camera_system_mem_size,
            (s32)(Core::MemoryProt::CpuReadWrite | Core::MemoryProt::GpuRead), 0,
            "SceCameraGpuGarlicPool");
        ASSERT(ret == ORBIS_OK);

        constexpr s32 raw8_buffer_size = c_width * c_height * sizeof(u8);
        constexpr s32 raw16_buffer_size = c_width * c_height * sizeof(u16);

        u8* remaining_camera_buf = (u8*)camera_garlic_pool;

        raw8_buffer1 = remaining_camera_buf;
        remaining_camera_buf += raw8_buffer_size;
        raw8_buffer2 = remaining_camera_buf;
        remaining_camera_buf += raw8_buffer_size;
        raw16_buffer1 = (u16*)remaining_camera_buf;
        remaining_camera_buf += raw16_buffer_size;
        raw16_buffer2 = (u16*)remaining_camera_buf;
        remaining_camera_buf += raw16_buffer_size;

        ASSERT(remaining_camera_buf <= (u8*)camera_garlic_pool + camera_system_mem_size);

        ASSERT(Core::Memory::Instance()->IsValidGpuMapping((VAddr)camera_garlic_pool,
                                                           camera_system_mem_size));
        buffers_initialized = true;
    }

    g_library_opened = true;
    return ++g_handles;
}

s32 PS4_SYSV_ABI sceCameraOpenByModuleId() {
    LOG_ERROR(Lib_Camera, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceCameraSetAppModuleFocus() {
    LOG_ERROR(Lib_Camera, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceCameraRemoveAppModuleFocus() {
    LOG_ERROR(Lib_Camera, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceCameraStart(s32 handle, OrbisCameraStartParameter* param) {
    LOG_INFO(Lib_Camera, "called");
    if (handle < 1 || param == nullptr || param->sizeThis != sizeof(OrbisCameraStartParameter)) {
        LOG_ERROR(Lib_Camera, "ORBIS_CAMERA_ERROR_PARAM");
        return ORBIS_CAMERA_ERROR_PARAM;
    }
    if (!g_library_opened) {
        LOG_ERROR(Lib_Camera, "ORBIS_CAMERA_ERROR_NOT_OPEN");
        return ORBIS_CAMERA_ERROR_NOT_OPEN;
    }
    if (g_firmware_version >= Common::ElfInfo::FW_250 &&
        (param->formatLevel[0] > 0xf || param->formatLevel[1] > 0xf ||
         (param->formatLevel[0] | param->formatLevel[1]) == 0)) {
        LOG_ERROR(Lib_Camera, "ORBIS_CAMERA_ERROR_FORMAT_UNKNOWN");
        return ORBIS_CAMERA_ERROR_FORMAT_UNKNOWN;
    }

    if (param->formatLevel[0] > 1 || param->formatLevel[1] > 1) {
        LOG_ERROR(Lib_Camera, "Downscaled image retrieval isn't supported yet!");
    }

    SDL_CameraID* devices = NULL;
    int devcount = 0;
    devices = SDL_GetCameras(&devcount);
    if (devices == NULL) {
        LOG_ERROR(Lib_Camera, "Couldn't enumerate camera devices: {}", SDL_GetError());
        return ORBIS_CAMERA_ERROR_FATAL;
    } else if (devcount == 0) {
        LOG_INFO(Lib_Camera, "No camera devices connected");
        return ORBIS_CAMERA_ERROR_NOT_CONNECTED;
    }
    SDL_CameraSpec cam_spec{};
    cam_spec.format = SDL_PIXELFORMAT_YUY2; // to be swizzled
    cam_spec.height = c_height;
    cam_spec.width = c_width;
    cam_spec.framerate_numerator = 60;
    cam_spec.framerate_denominator = 1;
    sdl_camera = SDL_OpenCamera(devices[EmulatorSettings.GetCameraId()], &cam_spec);

    if (!sdl_camera) {
        LOG_ERROR(Lib_Camera, "Failed to open camera: {}", SDL_GetError());
        return ORBIS_CAMERA_ERROR_FATAL;
    }

    LOG_INFO(Lib_Camera, "SDL backend in use: {}", SDL_GetCurrentCameraDriver());
    char const* camera_name = SDL_GetCameraName(devices[EmulatorSettings.GetCameraId()]);
    if (camera_name)
        LOG_INFO(Lib_Camera, "SDL camera name: {}", camera_name);
    SDL_CameraSpec spec;
    SDL_GetCameraFormat(sdl_camera, &spec);
    LOG_INFO(Lib_Camera, "SDL camera format: {:#x}", std::to_underlying(spec.format));
    LOG_INFO(Lib_Camera, "SDL camera framerate: {}",
             (float)spec.framerate_numerator / (float)spec.framerate_denominator);
    LOG_INFO(Lib_Camera, "SDL camera dimensions: {}x{}", spec.width, spec.height);

    SDL_free(devices);

    // "warm up" the device, as recommended by SDL
    u64 timestamp;
    SDL_Surface* frame = nullptr;
    frame = SDL_AcquireCameraFrame(sdl_camera, &timestamp);
    if (!frame) {
        for (int i = 0; i < 1000; i++) {
            frame = SDL_AcquireCameraFrame(sdl_camera, &timestamp);
            if (frame) {
                SDL_ReleaseCameraFrame(sdl_camera, frame);
                break;
            }
            std::this_thread::sleep_for(std::chrono::nanoseconds(10));
        }
    }

    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceCameraStartByHandle(s32 handle, OrbisCameraStartParameter* param) {
    LOG_DEBUG(Lib_Camera, "called");
    if (handle < 1 || param == nullptr || param->sizeThis != sizeof(OrbisCameraStartParameter)) {
        return ORBIS_CAMERA_ERROR_PARAM;
    }
    if (!g_library_opened) {
        return ORBIS_CAMERA_ERROR_NOT_OPEN;
    }

    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceCameraStop(s32 handle) {
    LOG_INFO(Lib_Camera, "called, handle: {}", handle);
    if (handle < 1) {
        return ORBIS_CAMERA_ERROR_PARAM;
    }
    if (!g_library_opened) {
        return ORBIS_CAMERA_ERROR_NOT_OPEN;
    }

    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceCameraStopByHandle(s32 handle) {
    LOG_DEBUG(Lib_Camera, "called");
    return sceCameraStop(handle);
}

void RegisterLib(HleModuleDefinition& module) {
    g_libkernel = &module.AddImports<LibkernelImports>("libkernel", "libkernel", 1);

    g_firmware_version = Core::GetGuestCompiledSdkVersion();

    module.AddExports(
        "libSceCamera", 1, "libSceCamera", Hle::Export::Func<&sceCameraAccGetData, "QhjrPkRPUZQ">,
        Hle::Export::Func<&sceCameraAudioClose, "UFonL7xopFM">,
        Hle::Export::Func<&sceCameraAudioGetData, "fkZE7Hup2ro">,
        Hle::Export::Func<&sceCameraAudioGetData2, "hftC5A1C8OQ">,
        Hle::Export::Func<&sceCameraAudioOpen, "DhqqFiBU+6g">,
        Hle::Export::Func<&sceCameraAudioReset, "wyU98EXAYxU">,
        Hle::Export::Func<&sceCameraChangeAppModuleState, "Y0pCDajzkVQ">,
        Hle::Export::Func<&sceCameraClose, "OMS9LlcrvBo">,
        Hle::Export::Func<&sceCameraCloseByHandle, "ztqH5qNTpTk">,
        Hle::Export::Func<&sceCameraDeviceOpen, "nBH6i2s4Glc">,
        Hle::Export::Func<&sceCameraGetAttribute, "0btIPD5hg5A">,
        Hle::Export::Func<&sceCameraGetAutoExposureGain, "oEi6vM-3E2c">,
        Hle::Export::Func<&sceCameraGetAutoWhiteBalance, "qTPRMh4eY60">,
        Hle::Export::Func<&sceCameraGetCalibData, "hHA1frlMxYE">,
        Hle::Export::Func<&sceCameraGetCalibDataFromDevice, "5Oie5RArfWs">,
        Hle::Export::Func<&sceCameraGetCalibrationData, "RHYJ7GKOSMg">,
        Hle::Export::Func<&sceCameraGetConfig, "ZaqmGEtYuL0">,
        Hle::Export::Func<&sceCameraGetContrast, "a5xFueMZIMs">,
        Hle::Export::Func<&sceCameraGetDefectivePixelCancellation, "tslCukqFE+E">,
        Hle::Export::Func<&sceCameraGetDeviceConfig, "DSOLCrc3Kh8">,
        Hle::Export::Func<&sceCameraGetDeviceConfigWithoutHandle, "n+rFeP1XXyM">,
        Hle::Export::Func<&sceCameraGetDeviceID, "jTJCdyv9GLU">,
        Hle::Export::Func<&sceCameraGetDeviceIDWithoutOpen, "-H3UwGQvNZI">,
        Hle::Export::Func<&sceCameraGetDeviceInfo, "WZpxnSAM-ds">,
        Hle::Export::Func<&sceCameraGetExposureGain, "ObIste7hqdk">,
        Hle::Export::Func<&sceCameraGetFrameData, "mxgMmR+1Kr0">,
        Hle::Export::Func<&sceCameraGetGamma, "WVox2rwGuSc">,
        Hle::Export::Func<&sceCameraGetHue, "zrIUDKZx0iE">,
        Hle::Export::Func<&sceCameraGetLensCorrection, "XqYRHc4aw3w">,
        Hle::Export::Func<&sceCameraGetMmapConnectedCount, "B260o9pSzM8">,
        Hle::Export::Func<&sceCameraGetProductInfo, "ULxbwqiYYuU">,
        Hle::Export::Func<&sceCameraGetRegister, "olojYZKYiYs">,
        Hle::Export::Func<&sceCameraGetRegistryInfo, "hawKak+Auw4">,
        Hle::Export::Func<&sceCameraGetSaturation, "RTDOsWWqdME">,
        Hle::Export::Func<&sceCameraGetSharpness, "c6Fp9M1EXXc">,
        Hle::Export::Func<&sceCameraGetVrCaptureInfo, "IAz2HgZQWzE">,
        Hle::Export::Func<&sceCameraGetWhiteBalance, "HX5524E5tMY">,
        Hle::Export::Func<&sceCameraInitializeRegistryCalibData, "0wnf2a60FqI">,
        Hle::Export::Func<&sceCameraIsAttached, "p6n3Npi3YY4">,
        Hle::Export::Func<&sceCameraIsConfigChangeDone, "wQfd7kfRZvo">,
        Hle::Export::Func<&sceCameraIsValidFrameData, "U3BVwQl2R5Q">,
        Hle::Export::Func<&sceCameraOpen, "BHn83xrF92E">,
        Hle::Export::Func<&sceCameraOpenByModuleId, "eTywOSWsEiI">,
        Hle::Export::Func<&sceCameraRemoveAppModuleFocus, "py8p6kZcHmA">,
        Hle::Export::Func<&sceCameraSetAppModuleFocus, "j5isFVIlZLk">,
        Hle::Export::Func<&sceCameraSetAttribute, "doPlf33ab-U">,
        Hle::Export::Func<&sceCameraSetAttributeInternal, "96F7zp1Xo+k">,
        Hle::Export::Func<&sceCameraSetAutoExposureGain, "yfSdswDaElo">,
        Hle::Export::Func<&sceCameraSetAutoWhiteBalance, "zIKL4kZleuc">,
        Hle::Export::Func<&sceCameraSetCalibData, "LEMk5cTHKEA">,
        Hle::Export::Func<&sceCameraSetConfig, "VQ+5kAqsE2Q">,
        Hle::Export::Func<&sceCameraSetConfigInternal, "9+SNhbctk64">,
        Hle::Export::Func<&sceCameraSetContrast, "3i5MEzrC1pg">,
        Hle::Export::Func<&sceCameraSetDebugStop, "vejouEusC7g">,
        Hle::Export::Func<&sceCameraSetDefectivePixelCancellation, "jMv40y2A23g">,
        Hle::Export::Func<&sceCameraSetDefectivePixelCancellationInternal, "vER3cIMBHqI">,
        Hle::Export::Func<&sceCameraSetExposureGain, "wgBMXJJA6K4">,
        Hle::Export::Func<&sceCameraSetForceActivate, "jeTpU0MqKU0">,
        Hle::Export::Func<&sceCameraSetGamma, "lhEIsHzB8r4">,
        Hle::Export::Func<&sceCameraSetHue, "QI8GVJUy2ZY">,
        Hle::Export::Func<&sceCameraSetLensCorrection, "K7W7H4ZRwbc">,
        Hle::Export::Func<&sceCameraSetLensCorrectionInternal, "eHa3vhGu2rQ">,
        Hle::Export::Func<&sceCameraSetProcessFocus, "lS0tM6n+Q5E">,
        Hle::Export::Func<&sceCameraSetProcessFocusByHandle, "NVITuK83Z7o">);

    module.AddExports("libSceCamera", 1, "libSceCamera",
                      Hle::Export::Func<&sceCameraSetRegister, "8MjO05qk5hA">,
                      Hle::Export::Func<&sceCameraSetSaturation, "bSKEi2PzzXI">,
                      Hle::Export::Func<&sceCameraSetSharpness, "P-7MVfzvpsM">,
                      Hle::Export::Func<&sceCameraSetTrackerMode, "3VJOpzKoIeM">,
                      Hle::Export::Func<&sceCameraSetUacModeInternal, "nnR7KAIDPv8">,
                      Hle::Export::Func<&sceCameraSetVideoSync, "wpeyFwJ+UEI">,
                      Hle::Export::Func<&sceCameraSetVideoSyncInternal, "8WtmqmE4edw">,
                      Hle::Export::Func<&sceCameraSetWhiteBalance, "k3zPIcgFNv0">,
                      Hle::Export::Func<&sceCameraStart, "9EpRYMy7rHU">,
                      Hle::Export::Func<&sceCameraStartByHandle, "cLxF1QtHch0">,
                      Hle::Export::Func<&sceCameraStop, "2G2C0nmd++M">,
                      Hle::Export::Func<&sceCameraStopByHandle, "+X1Kgnn3bzg">);
};

} // namespace Libraries::Camera