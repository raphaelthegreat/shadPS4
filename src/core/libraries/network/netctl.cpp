// SPDX-FileCopyrightText: Copyright 2024-2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#ifdef WIN32
#define _WINSOCK_DEPRECATED_NO_WARNINGS
#include <Ws2tcpip.h>
#include <iphlpapi.h>
#include <winsock2.h>
#else
#include <arpa/inet.h>
#include <netdb.h>
#include <unistd.h>
#endif

#include <common/singleton.h>
#include "common/logging/log.h"
#include "core/emulator_settings.h"
#include "core/libraries/error_codes.h"
#include "core/libraries/libs.h"
#include "core/libraries/net/net_util.h"
#include "core/libraries/network/net_ctl_codes.h"
#include "core/libraries/network/netctl.h"

namespace Libraries::NetCtl {

static NetCtlInternal netctl;

int PS4_SYSV_ABI sceNetBweCheckCallbackIpcInt() {
    LOG_ERROR(Lib_NetCtl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNetBweClearEventIpcInt() {
    LOG_ERROR(Lib_NetCtl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNetBweFinishInternetConnectionTestIpcInt() {
    LOG_ERROR(Lib_NetCtl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNetBweGetInfoIpcInt() {
    LOG_ERROR(Lib_NetCtl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNetBweRegisterCallbackIpcInt() {
    LOG_ERROR(Lib_NetCtl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNetBweSetInternetConnectionTestResultIpcInt() {
    LOG_ERROR(Lib_NetCtl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNetBweStartInternetConnectionTestBandwidthTestIpcInt() {
    LOG_ERROR(Lib_NetCtl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNetBweStartInternetConnectionTestIpcInt() {
    LOG_ERROR(Lib_NetCtl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNetBweUnregisterCallbackIpcInt() {
    LOG_ERROR(Lib_NetCtl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNetCtlGetInfoV6() {
    LOG_ERROR(Lib_NetCtl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNetCtlGetResultV6() {
    LOG_ERROR(Lib_NetCtl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNetCtlGetStateV6() {
    LOG_ERROR(Lib_NetCtl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNetCtlRegisterCallbackV6() {
    LOG_ERROR(Lib_NetCtl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNetCtlUnregisterCallbackV6() {
    LOG_ERROR(Lib_NetCtl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNetCtlCheckCallback() {
    netctl.CheckCallback();
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNetCtlCheckCallbackForLibIpcInt() {
    LOG_ERROR(Lib_NetCtl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNetCtlClearEventForLibIpcInt() {
    LOG_ERROR(Lib_NetCtl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNetCtlClearEventIpcInt() {
    LOG_ERROR(Lib_NetCtl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNetCtlConnectConfIpcInt() {
    LOG_ERROR(Lib_NetCtl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNetCtlConnectIpcInt() {
    LOG_ERROR(Lib_NetCtl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNetCtlConnectWithRetryIpcInt() {
    LOG_ERROR(Lib_NetCtl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNetCtlDisableBandwidthManagementIpcInt() {
    LOG_ERROR(Lib_NetCtl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNetCtlDisconnectIpcInt() {
    LOG_ERROR(Lib_NetCtl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNetCtlEnableBandwidthManagementIpcInt() {
    LOG_ERROR(Lib_NetCtl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNetCtlGetBandwidthInfoIpcInt() {
    LOG_ERROR(Lib_NetCtl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNetCtlGetEtherLinkMode() {
    LOG_ERROR(Lib_NetCtl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNetCtlGetIfStat() {
    LOG_ERROR(Lib_NetCtl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNetCtlGetInfo(int code, OrbisNetCtlInfo* info) {
    LOG_DEBUG(Lib_NetCtl, "code = {}", code);
    if (!EmulatorSettings.IsConnectedToNetwork()) {
        return ORBIS_NET_CTL_ERROR_NOT_CONNECTED;
    }

    auto* netinfo = Common::Singleton<NetUtil::NetUtilInternal>::Instance();

    switch (code) {
    case ORBIS_NET_CTL_INFO_DEVICE:
        info->device = ORBIS_NET_CTL_DEVICE_WIRED;
        break;
    case ORBIS_NET_CTL_INFO_ETHER_ADDR: {
        netinfo->RetrieveEthernetAddr();
        memcpy(info->ether_addr.data, netinfo->GetEthernetAddr().data(), 6);
    } break;
    case ORBIS_NET_CTL_INFO_MTU:
        info->mtu = 1500; // default value
        break;
    case ORBIS_NET_CTL_INFO_LINK:
        info->link = EmulatorSettings.IsConnectedToNetwork() ? ORBIS_NET_CTL_LINK_CONNECTED
                                                             : ORBIS_NET_CTL_LINK_DISCONNECTED;
        break;
    case ORBIS_NET_CTL_INFO_IP_ADDRESS: {
        strcpy(info->ip_address,
               "127.0.0.1"); // placeholder in case ip retrieval failed
        auto success = netinfo->RetrieveIp();
        if (success) {
            strncpy(info->ip_address, netinfo->GetIp().data(), sizeof(info->ip_address));
        } else {
            LOG_WARNING(Lib_NetCtl, "local ip: failed to retrieve");
        }
        break;
    }
    case ORBIS_NET_CTL_INFO_NETMASK: {
        auto success = netinfo->RetrieveNetmask();
        if (success) {
            strncpy(info->netmask, netinfo->GetNetmask().data(), sizeof(info->netmask));
            LOG_DEBUG(Lib_NetCtl, "netmask: {}", info->netmask);
        } else {
            LOG_WARNING(Lib_NetCtl, "netmask: failed to retrieve");
        }
        break;
    }
    case ORBIS_NET_CTL_INFO_DEFAULT_ROUTE: {
        auto success = netinfo->RetrieveDefaultGateway();
        if (success) {
            strncpy(info->default_route, netinfo->GetDefaultGateway().data(),
                    sizeof(info->default_route));
            LOG_DEBUG(Lib_NetCtl, "default gateway: {}", info->default_route);
        } else {
            LOG_WARNING(Lib_NetCtl, "default gateway: failed to retrieve");
        }
        break;
    }
    case ORBIS_NET_CTL_INFO_HTTP_PROXY_CONFIG:
        info->http_proxy_config = 0; // off
        LOG_DEBUG(Lib_NetCtl, "http proxy config: {}", info->http_proxy_config);
        break;
    case ORBIS_NET_CTL_INFO_PRIMARY_DNS:
        strcpy(info->primary_dns, "1.1.1.1");
        LOG_DEBUG(Lib_NetCtl, "http primary dns: {}", info->primary_dns);
        break;
    case ORBIS_NET_CTL_INFO_SECONDARY_DNS:
        strcpy(info->secondary_dns, "1.1.1.1");
        LOG_DEBUG(Lib_NetCtl, "http secondary dns: {}", info->secondary_dns);
        break;
    case ORBIS_NET_CTL_INFO_HTTP_PROXY_SERVER:
        info->http_proxy_server[0] = '\0';
        LOG_DEBUG(Lib_NetCtl, "http proxy server: none");
        break;
    case ORBIS_NET_CTL_INFO_HTTP_PROXY_PORT:
        info->http_proxy_port = 0;
        LOG_DEBUG(Lib_NetCtl, "http proxy config: {}", info->http_proxy_port);
        break;
    case ORBIS_NET_CTL_INFO_IP_CONFIG:
        info->ip_config = 1; // static
        LOG_DEBUG(Lib_NetCtl, "ip config: {}", info->ip_config);
        break;
    case ORBIS_NET_CTL_INFO_DHCP_HOSTNAME:
        LOG_DEBUG(Lib_NetCtl, "dhcp hostname: none");
        break;
    default:
        LOG_ERROR(Lib_NetCtl, "{} unsupported code", code);
    }
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNetCtlGetInfoIpcInt() {
    LOG_ERROR(Lib_NetCtl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNetCtlGetInfoV6IpcInt() {
    LOG_ERROR(Lib_NetCtl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNetCtlGetNatInfo(OrbisNetCtlNatInfo* nat_info) {
    if (!nat_info) {
        return ORBIS_NET_CTL_ERROR_INVALID_ADDR;
    }
    if (nat_info->size != sizeof(OrbisNetCtlNatInfo)) {
        return ORBIS_NET_CTL_ERROR_INVALID_SIZE;
    }

    auto* netinfo = Common::Singleton<NetUtil::NetUtilInternal>::Instance();
    nat_info->nat_type = netinfo->GetNatType();
    const u32 ext_ip = netinfo->GetExternalIp();
    if (ext_ip != 0) {
        nat_info->stun_status = 1;
        nat_info->mapped_addr = ext_ip;
    } else {
        nat_info->stun_status = 0;
        nat_info->mapped_addr = inet_addr("127.0.0.1");
        if (netinfo->RetrieveIp()) {
            nat_info->mapped_addr = inet_addr(netinfo->GetIp().c_str());
        }
    }

    LOG_DEBUG(Lib_NetCtl, "stun_status={} nat_type={} mapped_addr={:#x}", nat_info->stun_status,
              nat_info->nat_type, nat_info->mapped_addr);
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNetCtlGetNatInfoIpcInt() {
    LOG_ERROR(Lib_NetCtl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNetCtlGetNetEvConfigInfoIpcInt() {
    LOG_ERROR(Lib_NetCtl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNetCtlGetResult(int eventType, int* errorCode) {
    if (!errorCode) {
        return ORBIS_NET_CTL_ERROR_INVALID_ADDR;
    }
    LOG_DEBUG(Lib_NetCtl, "(STUBBED) called eventType = {} ", eventType);
    *errorCode = 0;
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNetCtlGetResultIpcInt() {
    LOG_ERROR(Lib_NetCtl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNetCtlGetResultV6IpcInt() {
    LOG_ERROR(Lib_NetCtl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNetCtlGetScanInfoBssidForSsidListScanIpcInt() {
    LOG_ERROR(Lib_NetCtl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNetCtlGetScanInfoBssidIpcInt() {
    LOG_ERROR(Lib_NetCtl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNetCtlGetScanInfoByBssidIpcInt() {
    LOG_ERROR(Lib_NetCtl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNetCtlGetScanInfoForSsidListScanIpcInt() {
    LOG_ERROR(Lib_NetCtl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNetCtlGetScanInfoForSsidScanIpcInt() {
    LOG_ERROR(Lib_NetCtl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNetCtlGetState(int* state) {
    const auto connected = EmulatorSettings.IsConnectedToNetwork();
    LOG_DEBUG(Lib_NetCtl, "connected = {}", connected);
    const auto current_state =
        connected ? ORBIS_NET_CTL_STATE_IPOBTAINED : ORBIS_NET_CTL_STATE_DISCONNECTED;
    *state = current_state;
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNetCtlGetState2IpcInt() {
    LOG_ERROR(Lib_NetCtl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNetCtlGetStateIpcInt() {
    LOG_ERROR(Lib_NetCtl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNetCtlGetStateV6IpcInt() {
    LOG_ERROR(Lib_NetCtl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNetCtlGetWifiType() {
    LOG_ERROR(Lib_NetCtl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNetCtlInit() {
    LOG_ERROR(Lib_NetCtl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNetCtlIsBandwidthManagementEnabledIpcInt() {
    LOG_ERROR(Lib_NetCtl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNetCtlRegisterCallback(OrbisNetCtlCallback func, void* arg, int* cid) {
    if (!func || !cid) {
        return ORBIS_NET_CTL_ERROR_INVALID_ADDR;
    }
    s32 result = netctl.RegisterCallback(func, arg);
    if (result < 0) {
        return result;
    } else {
        *cid = result;
    }
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNetCtlRegisterCallbackForLibIpcInt() {
    LOG_ERROR(Lib_NetCtl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNetCtlRegisterCallbackIpcInt() {
    LOG_ERROR(Lib_NetCtl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNetCtlRegisterCallbackV6IpcInt() {
    LOG_ERROR(Lib_NetCtl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNetCtlScanIpcInt() {
    LOG_ERROR(Lib_NetCtl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNetCtlSetErrorNotificationEnabledIpcInt() {
    LOG_ERROR(Lib_NetCtl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNetCtlSetStunWithPaddingFlagIpcInt() {
    LOG_ERROR(Lib_NetCtl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNetCtlTerm() {
    LOG_ERROR(Lib_NetCtl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNetCtlUnregisterCallback(int cid) {
    return netctl.UnregisterCallback(cid);
}

int PS4_SYSV_ABI sceNetCtlUnregisterCallbackForLibIpcInt() {
    LOG_ERROR(Lib_NetCtl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNetCtlUnregisterCallbackIpcInt() {
    LOG_ERROR(Lib_NetCtl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNetCtlUnregisterCallbackV6IpcInt() {
    LOG_ERROR(Lib_NetCtl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNetCtlUnsetStunWithPaddingFlagIpcInt() {
    LOG_ERROR(Lib_NetCtl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI Func_D8DCB6973537A3DC() {
    LOG_ERROR(Lib_NetCtl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNetCtlCheckCallbackForNpToolkit() {
    netctl.CheckNpToolkitCallback();
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNetCtlClearEventForNpToolkit() {
    LOG_ERROR(Lib_NetCtl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNetCtlRegisterCallbackForNpToolkit(OrbisNetCtlCallbackForNpToolkit func,
                                                       void* arg, int* cid) {
    if (!func || !cid) {
        return ORBIS_NET_CTL_ERROR_INVALID_ADDR;
    }
    s32 result = netctl.RegisterNpToolkitCallback(func, arg);
    if (result < 0) {
        return result;
    } else {
        *cid = result;
    }
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNetCtlUnregisterCallbackForNpToolkit(int cid) {
    return netctl.UnregisterNpToolkitCallback(cid);
}

int PS4_SYSV_ABI sceNetCtlApCheckCallback() {
    LOG_ERROR(Lib_NetCtl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNetCtlApClearEvent() {
    LOG_ERROR(Lib_NetCtl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNetCtlApGetConnectInfo() {
    LOG_ERROR(Lib_NetCtl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNetCtlApGetInfo() {
    LOG_ERROR(Lib_NetCtl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNetCtlApGetResult() {
    LOG_ERROR(Lib_NetCtl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNetCtlApGetState() {
    LOG_ERROR(Lib_NetCtl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNetCtlApInit() {
    LOG_ERROR(Lib_NetCtl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNetCtlApRegisterCallback() {
    LOG_ERROR(Lib_NetCtl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNetCtlApStop() {
    LOG_ERROR(Lib_NetCtl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNetCtlApTerm() {
    LOG_ERROR(Lib_NetCtl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNetCtlApUnregisterCallback() {
    LOG_ERROR(Lib_NetCtl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNetCtlApAppInitWpaKey() {
    LOG_ERROR(Lib_NetCtl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNetCtlApAppInitWpaKeyForQa() {
    LOG_ERROR(Lib_NetCtl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNetCtlApAppStartWithRetry() {
    LOG_ERROR(Lib_NetCtl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNetCtlApAppStartWithRetryPid() {
    LOG_ERROR(Lib_NetCtl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNetCtlApRestart() {
    LOG_ERROR(Lib_NetCtl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNetCtlApRpCheckCallback() {
    LOG_ERROR(Lib_NetCtl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNetCtlApRpClearEvent() {
    LOG_ERROR(Lib_NetCtl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNetCtlApRpGetInfo() {
    LOG_ERROR(Lib_NetCtl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNetCtlApRpGetResult() {
    LOG_ERROR(Lib_NetCtl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNetCtlApRpGetState() {
    LOG_ERROR(Lib_NetCtl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNetCtlApRpRegisterCallback() {
    LOG_ERROR(Lib_NetCtl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNetCtlApRpStart() {
    LOG_ERROR(Lib_NetCtl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNetCtlApRpStartConf() {
    LOG_ERROR(Lib_NetCtl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNetCtlApRpStartWithRetry() {
    LOG_ERROR(Lib_NetCtl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNetCtlApRpStop() {
    LOG_ERROR(Lib_NetCtl, "(STUBBED) called");
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceNetCtlApRpUnregisterCallback() {
    LOG_ERROR(Lib_NetCtl, "(STUBBED) called");
    return ORBIS_OK;
}

void RegisterLib(HleModuleDefinition& module) {
    auto& libSceNetBwe = module.AddLibrary("libSceNetBwe", 1, "libSceNetCtl");
    auto& libSceNetCtlV6 = module.AddLibrary("libSceNetCtlV6", 1, "libSceNetCtl");
    auto& libSceNetCtl = module.AddLibrary("libSceNetCtl", 1, "libSceNetCtl");
    auto& libSceNetCtlForNpToolkit = module.AddLibrary("libSceNetCtlForNpToolkit", 1, "libSceNetCtl");
    auto& libSceNetCtlAp = module.AddLibrary("libSceNetCtlAp", 1, "libSceNetCtl");
    auto& libSceNetCtlApIpcInt = module.AddLibrary("libSceNetCtlApIpcInt", 1, "libSceNetCtl");
    LIB_FUNCTION(libSceNetBwe, "XtClSOC1xcU", sceNetBweCheckCallbackIpcInt);
    LIB_FUNCTION(libSceNetBwe, "YALqoY4aeY0", sceNetBweClearEventIpcInt);
    LIB_FUNCTION(libSceNetBwe, "ouyROWhGUbM", sceNetBweFinishInternetConnectionTestIpcInt);
    LIB_FUNCTION(libSceNetBwe, "G4vltQ0Vs+0", sceNetBweGetInfoIpcInt);
    LIB_FUNCTION(libSceNetBwe, "GqETL5+INhU", sceNetBweRegisterCallbackIpcInt);
    LIB_FUNCTION(libSceNetBwe, "mEUt-phGd5E", sceNetBweSetInternetConnectionTestResultIpcInt);
    LIB_FUNCTION(libSceNetBwe, "pQLJV5SEAqk", sceNetBweStartInternetConnectionTestBandwidthTestIpcInt);
    LIB_FUNCTION(libSceNetBwe, "c+aYh130SV0", sceNetBweStartInternetConnectionTestIpcInt);
    LIB_FUNCTION(libSceNetBwe, "0lViPaTB-R8", sceNetBweUnregisterCallbackIpcInt);
    LIB_FUNCTION(libSceNetCtlV6, "Jy1EO5GdlcM", sceNetCtlGetInfoV6);
    LIB_FUNCTION(libSceNetCtlV6, "H5yARg37U5g", sceNetCtlGetResultV6);
    LIB_FUNCTION(libSceNetCtlV6, "+lxqIKeU9UY", sceNetCtlGetStateV6);
    LIB_FUNCTION(libSceNetCtlV6, "1NE9OWdBIww", sceNetCtlRegisterCallbackV6);
    LIB_FUNCTION(libSceNetCtlV6, "hIUVeUNxAwc", sceNetCtlUnregisterCallbackV6);
    LIB_FUNCTION(libSceNetCtl, "iQw3iQPhvUQ", sceNetCtlCheckCallback);
    LIB_FUNCTION(libSceNetCtl, "UF6H6+kjyQs", sceNetCtlCheckCallbackForLibIpcInt);
    LIB_FUNCTION(libSceNetCtl, "vv6g8zoanL4", sceNetCtlClearEventForLibIpcInt);
    LIB_FUNCTION(libSceNetCtl, "8OJ86vFucfo", sceNetCtlClearEventIpcInt);
    LIB_FUNCTION(libSceNetCtl, "HCD46HVTyQg", sceNetCtlConnectConfIpcInt);
    LIB_FUNCTION(libSceNetCtl, "ID+Gq3Ddzbg", sceNetCtlConnectIpcInt);
    LIB_FUNCTION(libSceNetCtl, "aPpic8K75YA", sceNetCtlConnectWithRetryIpcInt);
    LIB_FUNCTION(libSceNetCtl, "9y4IcsJdTCc", sceNetCtlDisableBandwidthManagementIpcInt);
    LIB_FUNCTION(libSceNetCtl, "qOefcpoSs0k", sceNetCtlDisconnectIpcInt);
    LIB_FUNCTION(libSceNetCtl, "x9bSmRSE+hc", sceNetCtlEnableBandwidthManagementIpcInt);
    LIB_FUNCTION(libSceNetCtl, "eCUIlA2t5CE", sceNetCtlGetBandwidthInfoIpcInt);
    LIB_FUNCTION(libSceNetCtl, "2EfjPXVPk3s", sceNetCtlGetEtherLinkMode);
    LIB_FUNCTION(libSceNetCtl, "teuK4QnJTGg", sceNetCtlGetIfStat);
    LIB_FUNCTION(libSceNetCtl, "obuxdTiwkF8", sceNetCtlGetInfo);
    LIB_FUNCTION(libSceNetCtl, "xstcTqAhTys", sceNetCtlGetInfoIpcInt);
    LIB_FUNCTION(libSceNetCtl, "Jy1EO5GdlcM", sceNetCtlGetInfoV6);
    LIB_FUNCTION(libSceNetCtl, "arAQRFlwqaA", sceNetCtlGetInfoV6IpcInt);
    LIB_FUNCTION(libSceNetCtl, "JO4yuTuMoKI", sceNetCtlGetNatInfo);
    LIB_FUNCTION(libSceNetCtl, "x+cnsAxKSHo", sceNetCtlGetNatInfoIpcInt);
    LIB_FUNCTION(libSceNetCtl, "hhTsdv99azU", sceNetCtlGetNetEvConfigInfoIpcInt);
    LIB_FUNCTION(libSceNetCtl, "0cBgduPRR+M", sceNetCtlGetResult);
    LIB_FUNCTION(libSceNetCtl, "NEtnusbZyAs", sceNetCtlGetResultIpcInt);
    LIB_FUNCTION(libSceNetCtl, "H5yARg37U5g", sceNetCtlGetResultV6);
    LIB_FUNCTION(libSceNetCtl, "vdsTa93atXY", sceNetCtlGetResultV6IpcInt);
    LIB_FUNCTION(libSceNetCtl, "wP0Ab2maR1Y", sceNetCtlGetScanInfoBssidForSsidListScanIpcInt);
    LIB_FUNCTION(libSceNetCtl, "Wn-+887Lt2s", sceNetCtlGetScanInfoBssidIpcInt);
    LIB_FUNCTION(libSceNetCtl, "FEdkOG1VbQo", sceNetCtlGetScanInfoByBssidIpcInt);
    LIB_FUNCTION(libSceNetCtl, "irV8voIAHDw", sceNetCtlGetScanInfoForSsidListScanIpcInt);
    LIB_FUNCTION(libSceNetCtl, "L97eAHI0xxs", sceNetCtlGetScanInfoForSsidScanIpcInt);
    LIB_FUNCTION(libSceNetCtl, "uBPlr0lbuiI", sceNetCtlGetState);
    LIB_FUNCTION(libSceNetCtl, "JXlI9EZVjf4", sceNetCtlGetState2IpcInt);
    LIB_FUNCTION(libSceNetCtl, "gvnJPMkSoAY", sceNetCtlGetStateIpcInt);
    LIB_FUNCTION(libSceNetCtl, "+lxqIKeU9UY", sceNetCtlGetStateV6);
    LIB_FUNCTION(libSceNetCtl, "O8Fk4w5MWss", sceNetCtlGetStateV6IpcInt);
    LIB_FUNCTION(libSceNetCtl, "BXW9b3R1Nw4", sceNetCtlGetWifiType);
    LIB_FUNCTION(libSceNetCtl, "gky0+oaNM4k", sceNetCtlInit);
    LIB_FUNCTION(libSceNetCtl, "YtAnCkTR0K4", sceNetCtlIsBandwidthManagementEnabledIpcInt);
    LIB_FUNCTION(libSceNetCtl, "UJ+Z7Q+4ck0", sceNetCtlRegisterCallback);
    LIB_FUNCTION(libSceNetCtl, "WRvDk2syatE", sceNetCtlRegisterCallbackForLibIpcInt);
    LIB_FUNCTION(libSceNetCtl, "rqkh2kXvLSw", sceNetCtlRegisterCallbackIpcInt);
    LIB_FUNCTION(libSceNetCtl, "1NE9OWdBIww", sceNetCtlRegisterCallbackV6);
    LIB_FUNCTION(libSceNetCtl, "ipqlpcIqRsQ", sceNetCtlRegisterCallbackV6IpcInt);
    LIB_FUNCTION(libSceNetCtl, "reIsHryCDx4", sceNetCtlScanIpcInt);
    LIB_FUNCTION(libSceNetCtl, "LJYiiIS4HB0", sceNetCtlSetErrorNotificationEnabledIpcInt);
    LIB_FUNCTION(libSceNetCtl, "DjuqqqV08Nk", sceNetCtlSetStunWithPaddingFlagIpcInt);
    LIB_FUNCTION(libSceNetCtl, "Z4wwCFiBELQ", sceNetCtlTerm);
    LIB_FUNCTION(libSceNetCtl, "Rqm2OnZMCz0", sceNetCtlUnregisterCallback);
    LIB_FUNCTION(libSceNetCtl, "urWaUWkEGZg", sceNetCtlUnregisterCallbackForLibIpcInt);
    LIB_FUNCTION(libSceNetCtl, "by9cbB7JGJE", sceNetCtlUnregisterCallbackIpcInt);
    LIB_FUNCTION(libSceNetCtl, "hIUVeUNxAwc", sceNetCtlUnregisterCallbackV6);
    LIB_FUNCTION(libSceNetCtl, "Hjxpy28aID8", sceNetCtlUnregisterCallbackV6IpcInt);
    LIB_FUNCTION(libSceNetCtl, "1HSvkN9oxO4", sceNetCtlUnsetStunWithPaddingFlagIpcInt);
    LIB_FUNCTION(libSceNetCtl, "2Ny2lzU3o9w", Func_D8DCB6973537A3DC);
    LIB_FUNCTION(libSceNetCtlForNpToolkit, "u5oqtlIP+Fw", sceNetCtlCheckCallbackForNpToolkit);
    LIB_FUNCTION(libSceNetCtlForNpToolkit, "saYB0b2ZWtI", sceNetCtlClearEventForNpToolkit);
    LIB_FUNCTION(libSceNetCtlForNpToolkit, "wIsKy+TfeLs", sceNetCtlRegisterCallbackForNpToolkit);
    LIB_FUNCTION(libSceNetCtlForNpToolkit, "2oUqKR5odGc", sceNetCtlUnregisterCallbackForNpToolkit);
    LIB_FUNCTION(libSceNetCtlAp, "19Ec7WkMFfQ", sceNetCtlApCheckCallback);
    LIB_FUNCTION(libSceNetCtlAp, "meFMaDpdsVI", sceNetCtlApClearEvent);
    LIB_FUNCTION(libSceNetCtlAp, "hfkLVdXmfnU", sceNetCtlApGetConnectInfo);
    LIB_FUNCTION(libSceNetCtlAp, "LXADzTIzM9I", sceNetCtlApGetInfo);
    LIB_FUNCTION(libSceNetCtlAp, "4jkLJc954+Q", sceNetCtlApGetResult);
    LIB_FUNCTION(libSceNetCtlAp, "AKZOzsb9whc", sceNetCtlApGetState);
    LIB_FUNCTION(libSceNetCtlAp, "FdN+edNRtiw", sceNetCtlApInit);
    LIB_FUNCTION(libSceNetCtlAp, "pmjobSVHuY0", sceNetCtlApRegisterCallback);
    LIB_FUNCTION(libSceNetCtlAp, "r-pOyN6AhsM", sceNetCtlApStop);
    LIB_FUNCTION(libSceNetCtlAp, "cv5Y2efOTeg", sceNetCtlApTerm);
    LIB_FUNCTION(libSceNetCtlAp, "NpTcFtaQ-0E", sceNetCtlApUnregisterCallback);
    LIB_FUNCTION(libSceNetCtlApIpcInt, "R-4a9Yh4tG8", sceNetCtlApAppInitWpaKey);
    LIB_FUNCTION(libSceNetCtlApIpcInt, "5oLJoOVBbGU", sceNetCtlApAppInitWpaKeyForQa);
    LIB_FUNCTION(libSceNetCtlApIpcInt, "YtTwZ3pa4aQ", sceNetCtlApAppStartWithRetry);
    LIB_FUNCTION(libSceNetCtlApIpcInt, "sgWeDrEt24U", sceNetCtlApAppStartWithRetryPid);
    LIB_FUNCTION(libSceNetCtlApIpcInt, "amqSGH8l--s", sceNetCtlApRestart);
    LIB_FUNCTION(libSceNetCtlApIpcInt, "DufQZgH5ISc", sceNetCtlApRpCheckCallback);
    LIB_FUNCTION(libSceNetCtlApIpcInt, "qhZbOi+2qLY", sceNetCtlApRpClearEvent);
    LIB_FUNCTION(libSceNetCtlApIpcInt, "VQl16Q+qXeY", sceNetCtlApRpGetInfo);
    LIB_FUNCTION(libSceNetCtlApIpcInt, "3pxwYqHzGcw", sceNetCtlApRpGetResult);
    LIB_FUNCTION(libSceNetCtlApIpcInt, "LEn8FGztKWc", sceNetCtlApRpGetState);
    LIB_FUNCTION(libSceNetCtlApIpcInt, "ofGsK+xoAaM", sceNetCtlApRpRegisterCallback);
    LIB_FUNCTION(libSceNetCtlApIpcInt, "mjFgpqNavHg", sceNetCtlApRpStart);
    LIB_FUNCTION(libSceNetCtlApIpcInt, "HMvaHoZWsn8", sceNetCtlApRpStartConf);
    LIB_FUNCTION(libSceNetCtlApIpcInt, "9Dxg7XSlr2s", sceNetCtlApRpStartWithRetry);
    LIB_FUNCTION(libSceNetCtlApIpcInt, "6uvAl4RlEyk", sceNetCtlApRpStop);
    LIB_FUNCTION(libSceNetCtlApIpcInt, "8eyH37Ns8tk", sceNetCtlApRpUnregisterCallback);
};

} // namespace Libraries::NetCtl
