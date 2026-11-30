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
    module.AddExports("libSceFontFt", 1, "libSceFontFt",
                      Hle::Export::Func<&sceFontFtInitAliases, "e60aorDdpB8">,
                      Hle::Export::Func<&sceFontFtSetAliasFont, "BxcmiMc3UaA">,
                      Hle::Export::Func<&sceFontFtSetAliasPath, "MEWjebIzDEI">,
                      Hle::Export::Func<&sceFontFtSupportBdf, "ZcQL0iSjvFw">,
                      Hle::Export::Func<&sceFontFtSupportCid, "LADHEyFTxRQ">,
                      Hle::Export::Func<&sceFontFtSupportFontFormats, "+jqQjsancTs">,
                      Hle::Export::Func<&sceFontFtSupportOpenType, "oakL15-mBtc">,
                      Hle::Export::Func<&sceFontFtSupportOpenTypeOtf, "dcQeaDr8UJc">,
                      Hle::Export::Func<&sceFontFtSupportOpenTypeTtf, "2KXS-HkZT3c">,
                      Hle::Export::Func<&sceFontFtSupportPcf, "H0mJnhKwV-s">,
                      Hle::Export::Func<&sceFontFtSupportPfr, "S2mw3sYplAI">,
                      Hle::Export::Func<&sceFontFtSupportSystemFonts, "+ehNXJPUyhk">,
                      Hle::Export::Func<&sceFontFtSupportTrueType, "4BAhDLdrzUI">,
                      Hle::Export::Func<&sceFontFtSupportTrueTypeGx, "Utlzbdf+g9o">,
                      Hle::Export::Func<&sceFontFtSupportType1, "nAfQ6qaL1fU">,
                      Hle::Export::Func<&sceFontFtSupportType42, "X9+pzrGtBus">,
                      Hle::Export::Func<&sceFontFtSupportWinFonts, "w0hI3xsK-hc">,
                      Hle::Export::Func<&sceFontFtTermAliases, "w5sfH9r8ZJ4">,
                      Hle::Export::Func<&sceFontSelectGlyphsFt, "ojW+VKl4Ehs">,
                      Hle::Export::Func<&sceFontSelectLibraryFt, "oM+XCzVG3oM">,
                      Hle::Export::Func<&sceFontSelectRendererFt, "Xx974EW-QFY">);
};

} // namespace Libraries::FontFt
