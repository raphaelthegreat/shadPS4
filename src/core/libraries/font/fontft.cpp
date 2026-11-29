// SPDX-FileCopyrightText: Copyright 2024 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include "common/logging/log.h"
#include "core/libraries/error_codes.h"
#include "core/libraries/font/font.h"
#include "core/libraries/font/font_internal.h"
#include "core/libraries/font/fontft.h"
#include "core/libraries/font/fontft_internal.h"
#include "core/libraries/libs.h"

namespace Libraries::FontFt {

s32 PS4_SYSV_ABI sceFontFtInitAliases() {
    LOG_ERROR(Lib_FontFt, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceFontFtSetAliasFont() {
    LOG_ERROR(Lib_FontFt, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceFontFtSetAliasPath() {
    LOG_ERROR(Lib_FontFt, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceFontFtSupportBdf() {
    LOG_ERROR(Lib_FontFt, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceFontFtSupportCid() {
    LOG_ERROR(Lib_FontFt, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceFontFtSupportFontFormats() {
    LOG_ERROR(Lib_FontFt, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceFontFtSupportOpenType() {
    LOG_ERROR(Lib_FontFt, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceFontFtSupportOpenTypeOtf() {
    LOG_ERROR(Lib_FontFt, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceFontFtSupportOpenTypeTtf() {
    LOG_ERROR(Lib_FontFt, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceFontFtSupportPcf() {
    LOG_ERROR(Lib_FontFt, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceFontFtSupportPfr() {
    LOG_ERROR(Lib_FontFt, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceFontFtSupportSystemFonts() {
    LOG_ERROR(Lib_FontFt, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceFontFtSupportTrueType() {
    LOG_ERROR(Lib_FontFt, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceFontFtSupportTrueTypeGx() {
    LOG_ERROR(Lib_FontFt, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceFontFtSupportType1() {
    LOG_ERROR(Lib_FontFt, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceFontFtSupportType42() {
    LOG_ERROR(Lib_FontFt, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceFontFtSupportWinFonts() {
    LOG_ERROR(Lib_FontFt, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceFontFtTermAliases() {
    LOG_ERROR(Lib_FontFt, "(STUBBED) called");
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceFontSelectGlyphsFt() {
    LOG_ERROR(Lib_FontFt, "(STUBBED) called");
    return ORBIS_OK;
}

const OrbisFontLibrarySelection* PS4_SYSV_ABI sceFontSelectLibraryFt(int value) {
    LOG_INFO(Lib_FontFt, "called");
    LOG_DEBUG(Lib_FontFt, "params:\nvalue: {}\n", value);
    if (value == 0) {
        return Libraries::FontFt::Internal::GetDriverTable();
    }
    return nullptr;
}

const OrbisFontRendererSelection* PS4_SYSV_ABI sceFontSelectRendererFt(int value) {
    LOG_INFO(Lib_FontFt, "called");
    LOG_DEBUG(Lib_FontFt, "params:\nvalue: {}\n", value);
    if (value == 0) {
        return Libraries::FontFt::Internal::GetRendererSelectionTable();
    }
    return nullptr;
}

void RegisterLib(HleModuleDefinition& module) {
    auto& libSceFontFt = module.AddLibrary("libSceFontFt", 1, "libSceFontFt");
    LIB_FUNCTION(libSceFontFt, "e60aorDdpB8", sceFontFtInitAliases);
    LIB_FUNCTION(libSceFontFt, "BxcmiMc3UaA", sceFontFtSetAliasFont);
    LIB_FUNCTION(libSceFontFt, "MEWjebIzDEI", sceFontFtSetAliasPath);
    LIB_FUNCTION(libSceFontFt, "ZcQL0iSjvFw", sceFontFtSupportBdf);
    LIB_FUNCTION(libSceFontFt, "LADHEyFTxRQ", sceFontFtSupportCid);
    LIB_FUNCTION(libSceFontFt, "+jqQjsancTs", sceFontFtSupportFontFormats);
    LIB_FUNCTION(libSceFontFt, "oakL15-mBtc", sceFontFtSupportOpenType);
    LIB_FUNCTION(libSceFontFt, "dcQeaDr8UJc", sceFontFtSupportOpenTypeOtf);
    LIB_FUNCTION(libSceFontFt, "2KXS-HkZT3c", sceFontFtSupportOpenTypeTtf);
    LIB_FUNCTION(libSceFontFt, "H0mJnhKwV-s", sceFontFtSupportPcf);
    LIB_FUNCTION(libSceFontFt, "S2mw3sYplAI", sceFontFtSupportPfr);
    LIB_FUNCTION(libSceFontFt, "+ehNXJPUyhk", sceFontFtSupportSystemFonts);
    LIB_FUNCTION(libSceFontFt, "4BAhDLdrzUI", sceFontFtSupportTrueType);
    LIB_FUNCTION(libSceFontFt, "Utlzbdf+g9o", sceFontFtSupportTrueTypeGx);
    LIB_FUNCTION(libSceFontFt, "nAfQ6qaL1fU", sceFontFtSupportType1);
    LIB_FUNCTION(libSceFontFt, "X9+pzrGtBus", sceFontFtSupportType42);
    LIB_FUNCTION(libSceFontFt, "w0hI3xsK-hc", sceFontFtSupportWinFonts);
    LIB_FUNCTION(libSceFontFt, "w5sfH9r8ZJ4", sceFontFtTermAliases);
    LIB_FUNCTION(libSceFontFt, "ojW+VKl4Ehs", sceFontSelectGlyphsFt);
    LIB_FUNCTION(libSceFontFt, "oM+XCzVG3oM", sceFontSelectLibraryFt);
    LIB_FUNCTION(libSceFontFt, "Xx974EW-QFY", sceFontSelectRendererFt);
};

} // namespace Libraries::FontFt
