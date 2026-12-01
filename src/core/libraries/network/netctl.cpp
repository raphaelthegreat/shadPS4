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
    if (!EmulatorSettings.IsConnectedToNetwork()) {
        return ORBIS_NET_CTL_ERROR_NOT_CONNECTED;
    }

    auto* netinfo = Common::Singleton<NetUtil::NetUtilInternal>::Instance();
    const u32 nat_type = netinfo->GetNatType();
    nat_info->nat_type =
        nat_type != 0 ? static_cast<s32>(nat_type) : ORBIS_NET_CTL_NATINFO_NAT_TYPE_2;
    const u32 ext_ip = netinfo->GetExternalIp();
    if (ext_ip != 0) {
        nat_info->stun_status = ORBIS_NET_CTL_NATINFO_STUN_OK;
        nat_info->mapped_addr = ext_ip;
    } else {
        nat_info->stun_status = ORBIS_NET_CTL_NATINFO_STUN_FAILED;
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
    module.AddExports(
        "libSceNetBwe", 1, "libSceNetCtl",
        Hle::Export::Func<&sceNetBweCheckCallbackIpcInt, "XtClSOC1xcU">,
        Hle::Export::Func<&sceNetBweClearEventIpcInt, "YALqoY4aeY0">,
        Hle::Export::Func<&sceNetBweFinishInternetConnectionTestIpcInt, "ouyROWhGUbM">,
        Hle::Export::Func<&sceNetBweGetInfoIpcInt, "G4vltQ0Vs+0">,
        Hle::Export::Func<&sceNetBweRegisterCallbackIpcInt, "GqETL5+INhU">,
        Hle::Export::Func<&sceNetBweSetInternetConnectionTestResultIpcInt, "mEUt-phGd5E">,
        Hle::Export::Func<&sceNetBweStartInternetConnectionTestBandwidthTestIpcInt, "pQLJV5SEAqk">,
        Hle::Export::Func<&sceNetBweStartInternetConnectionTestIpcInt, "c+aYh130SV0">,
        Hle::Export::Func<&sceNetBweUnregisterCallbackIpcInt, "0lViPaTB-R8">);

    module.AddExports("libSceNetCtlV6", 1, "libSceNetCtl",
                      Hle::Export::Func<&sceNetCtlGetInfoV6, "Jy1EO5GdlcM">,
                      Hle::Export::Func<&sceNetCtlGetResultV6, "H5yARg37U5g">,
                      Hle::Export::Func<&sceNetCtlGetStateV6, "+lxqIKeU9UY">,
                      Hle::Export::Func<&sceNetCtlRegisterCallbackV6, "1NE9OWdBIww">,
                      Hle::Export::Func<&sceNetCtlUnregisterCallbackV6, "hIUVeUNxAwc">);

    module.AddExports(
        "libSceNetCtl", 1, "libSceNetCtl",
        Hle::Export::Func<&sceNetCtlCheckCallback, "iQw3iQPhvUQ">,
        Hle::Export::Func<&sceNetCtlCheckCallbackForLibIpcInt, "UF6H6+kjyQs">,
        Hle::Export::Func<&sceNetCtlClearEventForLibIpcInt, "vv6g8zoanL4">,
        Hle::Export::Func<&sceNetCtlClearEventIpcInt, "8OJ86vFucfo">,
        Hle::Export::Func<&sceNetCtlConnectConfIpcInt, "HCD46HVTyQg">,
        Hle::Export::Func<&sceNetCtlConnectIpcInt, "ID+Gq3Ddzbg">,
        Hle::Export::Func<&sceNetCtlConnectWithRetryIpcInt, "aPpic8K75YA">,
        Hle::Export::Func<&sceNetCtlDisableBandwidthManagementIpcInt, "9y4IcsJdTCc">,
        Hle::Export::Func<&sceNetCtlDisconnectIpcInt, "qOefcpoSs0k">,
        Hle::Export::Func<&sceNetCtlEnableBandwidthManagementIpcInt, "x9bSmRSE+hc">,
        Hle::Export::Func<&sceNetCtlGetBandwidthInfoIpcInt, "eCUIlA2t5CE">,
        Hle::Export::Func<&sceNetCtlGetEtherLinkMode, "2EfjPXVPk3s">,
        Hle::Export::Func<&sceNetCtlGetIfStat, "teuK4QnJTGg">,
        Hle::Export::Func<&sceNetCtlGetInfo, "obuxdTiwkF8">,
        Hle::Export::Func<&sceNetCtlGetInfoIpcInt, "xstcTqAhTys">,
        Hle::Export::Func<&sceNetCtlGetInfoV6, "Jy1EO5GdlcM">,
        Hle::Export::Func<&sceNetCtlGetInfoV6IpcInt, "arAQRFlwqaA">,
        Hle::Export::Func<&sceNetCtlGetNatInfo, "JO4yuTuMoKI">,
        Hle::Export::Func<&sceNetCtlGetNatInfoIpcInt, "x+cnsAxKSHo">,
        Hle::Export::Func<&sceNetCtlGetNetEvConfigInfoIpcInt, "hhTsdv99azU">,
        Hle::Export::Func<&sceNetCtlGetResult, "0cBgduPRR+M">,
        Hle::Export::Func<&sceNetCtlGetResultIpcInt, "NEtnusbZyAs">,
        Hle::Export::Func<&sceNetCtlGetResultV6, "H5yARg37U5g">,
        Hle::Export::Func<&sceNetCtlGetResultV6IpcInt, "vdsTa93atXY">,
        Hle::Export::Func<&sceNetCtlGetScanInfoBssidForSsidListScanIpcInt, "wP0Ab2maR1Y">,
        Hle::Export::Func<&sceNetCtlGetScanInfoBssidIpcInt, "Wn-+887Lt2s">,
        Hle::Export::Func<&sceNetCtlGetScanInfoByBssidIpcInt, "FEdkOG1VbQo">,
        Hle::Export::Func<&sceNetCtlGetScanInfoForSsidListScanIpcInt, "irV8voIAHDw">,
        Hle::Export::Func<&sceNetCtlGetScanInfoForSsidScanIpcInt, "L97eAHI0xxs">,
        Hle::Export::Func<&sceNetCtlGetState, "uBPlr0lbuiI">,
        Hle::Export::Func<&sceNetCtlGetState2IpcInt, "JXlI9EZVjf4">,
        Hle::Export::Func<&sceNetCtlGetStateIpcInt, "gvnJPMkSoAY">,
        Hle::Export::Func<&sceNetCtlGetStateV6, "+lxqIKeU9UY">,
        Hle::Export::Func<&sceNetCtlGetStateV6IpcInt, "O8Fk4w5MWss">,
        Hle::Export::Func<&sceNetCtlGetWifiType, "BXW9b3R1Nw4">,
        Hle::Export::Func<&sceNetCtlInit, "gky0+oaNM4k">,
        Hle::Export::Func<&sceNetCtlIsBandwidthManagementEnabledIpcInt, "YtAnCkTR0K4">,
        Hle::Export::Func<&sceNetCtlRegisterCallback, "UJ+Z7Q+4ck0">,
        Hle::Export::Func<&sceNetCtlRegisterCallbackForLibIpcInt, "WRvDk2syatE">,
        Hle::Export::Func<&sceNetCtlRegisterCallbackIpcInt, "rqkh2kXvLSw">,
        Hle::Export::Func<&sceNetCtlRegisterCallbackV6, "1NE9OWdBIww">,
        Hle::Export::Func<&sceNetCtlRegisterCallbackV6IpcInt, "ipqlpcIqRsQ">,
        Hle::Export::Func<&sceNetCtlScanIpcInt, "reIsHryCDx4">,
        Hle::Export::Func<&sceNetCtlSetErrorNotificationEnabledIpcInt, "LJYiiIS4HB0">,
        Hle::Export::Func<&sceNetCtlSetStunWithPaddingFlagIpcInt, "DjuqqqV08Nk">,
        Hle::Export::Func<&sceNetCtlTerm, "Z4wwCFiBELQ">,
        Hle::Export::Func<&sceNetCtlUnregisterCallback, "Rqm2OnZMCz0">,
        Hle::Export::Func<&sceNetCtlUnregisterCallbackForLibIpcInt, "urWaUWkEGZg">,
        Hle::Export::Func<&sceNetCtlUnregisterCallbackIpcInt, "by9cbB7JGJE">,
        Hle::Export::Func<&sceNetCtlUnregisterCallbackV6, "hIUVeUNxAwc">,
        Hle::Export::Func<&sceNetCtlUnregisterCallbackV6IpcInt, "Hjxpy28aID8">,
        Hle::Export::Func<&sceNetCtlUnsetStunWithPaddingFlagIpcInt, "1HSvkN9oxO4">,
        Hle::Export::Func<&Func_D8DCB6973537A3DC, "2Ny2lzU3o9w">);

    module.AddExports("libSceNetCtlForNpToolkit", 1, "libSceNetCtl",
                      Hle::Export::Func<&sceNetCtlCheckCallbackForNpToolkit, "u5oqtlIP+Fw">,
                      Hle::Export::Func<&sceNetCtlClearEventForNpToolkit, "saYB0b2ZWtI">,
                      Hle::Export::Func<&sceNetCtlRegisterCallbackForNpToolkit, "wIsKy+TfeLs">,
                      Hle::Export::Func<&sceNetCtlUnregisterCallbackForNpToolkit, "2oUqKR5odGc">);

    module.AddExports("libSceNetCtlAp", 1, "libSceNetCtl",
                      Hle::Export::Func<&sceNetCtlApCheckCallback, "19Ec7WkMFfQ">,
                      Hle::Export::Func<&sceNetCtlApClearEvent, "meFMaDpdsVI">,
                      Hle::Export::Func<&sceNetCtlApGetConnectInfo, "hfkLVdXmfnU">,
                      Hle::Export::Func<&sceNetCtlApGetInfo, "LXADzTIzM9I">,
                      Hle::Export::Func<&sceNetCtlApGetResult, "4jkLJc954+Q">,
                      Hle::Export::Func<&sceNetCtlApGetState, "AKZOzsb9whc">,
                      Hle::Export::Func<&sceNetCtlApInit, "FdN+edNRtiw">,
                      Hle::Export::Func<&sceNetCtlApRegisterCallback, "pmjobSVHuY0">,
                      Hle::Export::Func<&sceNetCtlApStop, "r-pOyN6AhsM">,
                      Hle::Export::Func<&sceNetCtlApTerm, "cv5Y2efOTeg">,
                      Hle::Export::Func<&sceNetCtlApUnregisterCallback, "NpTcFtaQ-0E">);

    module.AddExports("libSceNetCtlApIpcInt", 1, "libSceNetCtl",
                      Hle::Export::Func<&sceNetCtlApAppInitWpaKey, "R-4a9Yh4tG8">,
                      Hle::Export::Func<&sceNetCtlApAppInitWpaKeyForQa, "5oLJoOVBbGU">,
                      Hle::Export::Func<&sceNetCtlApAppStartWithRetry, "YtTwZ3pa4aQ">,
                      Hle::Export::Func<&sceNetCtlApAppStartWithRetryPid, "sgWeDrEt24U">,
                      Hle::Export::Func<&sceNetCtlApRestart, "amqSGH8l--s">,
                      Hle::Export::Func<&sceNetCtlApRpCheckCallback, "DufQZgH5ISc">,
                      Hle::Export::Func<&sceNetCtlApRpClearEvent, "qhZbOi+2qLY">,
                      Hle::Export::Func<&sceNetCtlApRpGetInfo, "VQl16Q+qXeY">,
                      Hle::Export::Func<&sceNetCtlApRpGetResult, "3pxwYqHzGcw">,
                      Hle::Export::Func<&sceNetCtlApRpGetState, "LEn8FGztKWc">,
                      Hle::Export::Func<&sceNetCtlApRpRegisterCallback, "ofGsK+xoAaM">,
                      Hle::Export::Func<&sceNetCtlApRpStart, "mjFgpqNavHg">,
                      Hle::Export::Func<&sceNetCtlApRpStartConf, "HMvaHoZWsn8">,
                      Hle::Export::Func<&sceNetCtlApRpStartWithRetry, "9Dxg7XSlr2s">,
                      Hle::Export::Func<&sceNetCtlApRpStop, "6uvAl4RlEyk">,
                      Hle::Export::Func<&sceNetCtlApRpUnregisterCallback, "8eyH37Ns8tk">);
};

} // namespace Libraries::NetCtl
