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
    auto& libSceRudp = module.AddLibrary("libSceRudp", 1, "libSceRudp");
    LIB_FUNCTION(libSceRudp, "uQiK7fjU6y8", sceRudpAccept);
    LIB_FUNCTION(libSceRudp, "J-6d0WTjzMc", sceRudpActivate);
    LIB_FUNCTION(libSceRudp, "l4SLBpKUDK4", sceRudpBind);
    LIB_FUNCTION(libSceRudp, "CAbbX6BuQZ0", sceRudpCreateContext);
    LIB_FUNCTION(libSceRudp, "6PBNpsgyaxw", sceRudpEnableInternalIOThread);
    LIB_FUNCTION(libSceRudp, "fJ51weR1WAI", sceRudpEnableInternalIOThread2);
    LIB_FUNCTION(libSceRudp, "3hBvwqEwqj8", sceRudpEnd);
    LIB_FUNCTION(libSceRudp, "Ms0cLK8sTtE", sceRudpFlush);
    LIB_FUNCTION(libSceRudp, "wIJsiqY+BMk", sceRudpGetContextStatus);
    LIB_FUNCTION(libSceRudp, "2G7-vVz9SIg", sceRudpGetLocalInfo);
    LIB_FUNCTION(libSceRudp, "vfrL8gPlm2Y", sceRudpGetMaxSegmentSize);
    LIB_FUNCTION(libSceRudp, "Px0miD2LuW0", sceRudpGetNumberOfPacketsToRead);
    LIB_FUNCTION(libSceRudp, "mCQIhSmCP6o", sceRudpGetOption);
    LIB_FUNCTION(libSceRudp, "Qignjmfgha0", sceRudpGetRemoteInfo);
    LIB_FUNCTION(libSceRudp, "sAZqO2+5Qqo", sceRudpGetSizeReadable);
    LIB_FUNCTION(libSceRudp, "fRc1ahQppR4", sceRudpGetSizeWritable);
    LIB_FUNCTION(libSceRudp, "i3STzxuwPx0", sceRudpGetStatus);
    LIB_FUNCTION(libSceRudp, "amuBfI-AQc4", sceRudpInit);
    LIB_FUNCTION(libSceRudp, "szEVu+edXV4", sceRudpInitiate);
    LIB_FUNCTION(libSceRudp, "tYVWcWDnctE", sceRudpListen);
    LIB_FUNCTION(libSceRudp, "+BJ9svDmjYs", sceRudpNetFlush);
    LIB_FUNCTION(libSceRudp, "vPzJldDSxXc", sceRudpNetReceived);
    LIB_FUNCTION(libSceRudp, "yzeXuww-UWg", sceRudpPollCancel);
    LIB_FUNCTION(libSceRudp, "haMpc7TFx0A", sceRudpPollControl);
    LIB_FUNCTION(libSceRudp, "MVbmLASjn5M", sceRudpPollCreate);
    LIB_FUNCTION(libSceRudp, "LjwbHpEeW0A", sceRudpPollDestroy);
    LIB_FUNCTION(libSceRudp, "M6ggviwXpLs", sceRudpPollWait);
    LIB_FUNCTION(libSceRudp, "9U9m1YH0ScQ", sceRudpProcessEvents);
    LIB_FUNCTION(libSceRudp, "rZqWV3eXgOA", sceRudpRead);
    LIB_FUNCTION(libSceRudp, "SUEVes8gvmw", sceRudpSetEventHandler);
    LIB_FUNCTION(libSceRudp, "beAsSTVWVPQ", sceRudpSetMaxSegmentSize);
    LIB_FUNCTION(libSceRudp, "0yzYdZf0IwE", sceRudpSetOption);
    LIB_FUNCTION(libSceRudp, "OMYRTU0uc4w", sceRudpTerminate);
    LIB_FUNCTION(libSceRudp, "KaPL3fbTLCA", sceRudpWrite);
};

} // namespace Libraries::Rudp