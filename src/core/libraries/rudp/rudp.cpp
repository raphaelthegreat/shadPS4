// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include "common/logging/log.h"
#include "core/libraries/error_codes.h"
#include "core/libraries/libs.h"
#include "core/libraries/rudp/rudp.h"

namespace Libraries::Rudp {

s32 PS4_SYSV_ABI sceRudpAccept() {
    LOG_ERROR(Lib_Rudp, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceRudpActivate() {
    LOG_ERROR(Lib_Rudp, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceRudpBind() {
    LOG_ERROR(Lib_Rudp, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceRudpCreateContext() {
    LOG_ERROR(Lib_Rudp, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceRudpEnableInternalIOThread() {
    LOG_ERROR(Lib_Rudp, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceRudpEnableInternalIOThread2() {
    LOG_ERROR(Lib_Rudp, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceRudpEnd() {
    LOG_ERROR(Lib_Rudp, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceRudpFlush() {
    LOG_ERROR(Lib_Rudp, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceRudpGetContextStatus() {
    LOG_ERROR(Lib_Rudp, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceRudpGetLocalInfo() {
    LOG_ERROR(Lib_Rudp, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceRudpGetMaxSegmentSize() {
    LOG_ERROR(Lib_Rudp, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceRudpGetNumberOfPacketsToRead() {
    LOG_ERROR(Lib_Rudp, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceRudpGetOption() {
    LOG_ERROR(Lib_Rudp, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceRudpGetRemoteInfo() {
    LOG_ERROR(Lib_Rudp, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceRudpGetSizeReadable() {
    LOG_ERROR(Lib_Rudp, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceRudpGetSizeWritable() {
    LOG_ERROR(Lib_Rudp, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceRudpGetStatus() {
    LOG_ERROR(Lib_Rudp, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceRudpInit() {
    LOG_ERROR(Lib_Rudp, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceRudpInitiate() {
    LOG_ERROR(Lib_Rudp, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceRudpListen() {
    LOG_ERROR(Lib_Rudp, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceRudpNetFlush() {
    LOG_ERROR(Lib_Rudp, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceRudpNetReceived() {
    LOG_ERROR(Lib_Rudp, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceRudpPollCancel() {
    LOG_ERROR(Lib_Rudp, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceRudpPollControl() {
    LOG_ERROR(Lib_Rudp, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceRudpPollCreate() {
    LOG_ERROR(Lib_Rudp, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceRudpPollDestroy() {
    LOG_ERROR(Lib_Rudp, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceRudpPollWait() {
    LOG_ERROR(Lib_Rudp, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceRudpProcessEvents() {
    LOG_ERROR(Lib_Rudp, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceRudpRead() {
    LOG_ERROR(Lib_Rudp, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceRudpSetEventHandler() {
    LOG_ERROR(Lib_Rudp, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceRudpSetMaxSegmentSize() {
    LOG_ERROR(Lib_Rudp, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceRudpSetOption() {
    LOG_ERROR(Lib_Rudp, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceRudpTerminate() {
    LOG_ERROR(Lib_Rudp, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceRudpWrite() {
    LOG_ERROR(Lib_Rudp, "(STUBBED) called");
    return ORBIS_OK;
}

void RegisterLib(HleModuleDefinition& module) {
    module.AddExports("libSceRudp", 1, "libSceRudp",
                      Hle::Export::Func<&sceRudpAccept, "uQiK7fjU6y8">,
                      Hle::Export::Func<&sceRudpActivate, "J-6d0WTjzMc">,
                      Hle::Export::Func<&sceRudpBind, "l4SLBpKUDK4">,
                      Hle::Export::Func<&sceRudpCreateContext, "CAbbX6BuQZ0">,
                      Hle::Export::Func<&sceRudpEnableInternalIOThread, "6PBNpsgyaxw">,
                      Hle::Export::Func<&sceRudpEnableInternalIOThread2, "fJ51weR1WAI">,
                      Hle::Export::Func<&sceRudpEnd, "3hBvwqEwqj8">,
                      Hle::Export::Func<&sceRudpFlush, "Ms0cLK8sTtE">,
                      Hle::Export::Func<&sceRudpGetContextStatus, "wIJsiqY+BMk">,
                      Hle::Export::Func<&sceRudpGetLocalInfo, "2G7-vVz9SIg">,
                      Hle::Export::Func<&sceRudpGetMaxSegmentSize, "vfrL8gPlm2Y">,
                      Hle::Export::Func<&sceRudpGetNumberOfPacketsToRead, "Px0miD2LuW0">,
                      Hle::Export::Func<&sceRudpGetOption, "mCQIhSmCP6o">,
                      Hle::Export::Func<&sceRudpGetRemoteInfo, "Qignjmfgha0">,
                      Hle::Export::Func<&sceRudpGetSizeReadable, "sAZqO2+5Qqo">,
                      Hle::Export::Func<&sceRudpGetSizeWritable, "fRc1ahQppR4">,
                      Hle::Export::Func<&sceRudpGetStatus, "i3STzxuwPx0">,
                      Hle::Export::Func<&sceRudpInit, "amuBfI-AQc4">,
                      Hle::Export::Func<&sceRudpInitiate, "szEVu+edXV4">,
                      Hle::Export::Func<&sceRudpListen, "tYVWcWDnctE">,
                      Hle::Export::Func<&sceRudpNetFlush, "+BJ9svDmjYs">,
                      Hle::Export::Func<&sceRudpNetReceived, "vPzJldDSxXc">,
                      Hle::Export::Func<&sceRudpPollCancel, "yzeXuww-UWg">,
                      Hle::Export::Func<&sceRudpPollControl, "haMpc7TFx0A">,
                      Hle::Export::Func<&sceRudpPollCreate, "MVbmLASjn5M">,
                      Hle::Export::Func<&sceRudpPollDestroy, "LjwbHpEeW0A">,
                      Hle::Export::Func<&sceRudpPollWait, "M6ggviwXpLs">,
                      Hle::Export::Func<&sceRudpProcessEvents, "9U9m1YH0ScQ">,
                      Hle::Export::Func<&sceRudpRead, "rZqWV3eXgOA">,
                      Hle::Export::Func<&sceRudpSetEventHandler, "SUEVes8gvmw">,
                      Hle::Export::Func<&sceRudpSetMaxSegmentSize, "beAsSTVWVPQ">,
                      Hle::Export::Func<&sceRudpSetOption, "0yzYdZf0IwE">,
                      Hle::Export::Func<&sceRudpTerminate, "OMYRTU0uc4w">,
                      Hle::Export::Func<&sceRudpWrite, "KaPL3fbTLCA">);
};

} // namespace Libraries::Rudp