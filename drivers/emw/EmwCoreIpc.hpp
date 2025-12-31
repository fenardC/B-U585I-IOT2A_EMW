/**
  ******************************************************************************
  * Copyright (C) 2025-2026 C.Fenard.
  *
  * This program is free software: you can redistribute it and/or modify
  * it under the terms of the GNU General Public License as published by
  * the Free Software Foundation, either version 3 of the License, or
  * (at your option) any later version.
  *
  * This program is distributed in the hope that it will be useful,
  * but WITHOUT ANY WARRANTY; without even the implied warranty of
  * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
  * GNU General Public License for more details.
  *
  * You should have received a copy of the GNU General Public License
  * along with this program. If not, see <http://www.gnu.org/licenses/>.
  ******************************************************************************
  */
#pragma once

#include "EmwApiBase.hpp"
#include "EmwRtalInterface.hpp"
#include "EmwNetworkStack.hpp"
#if defined(EMW_NETWORK_EMW_MODE)
#include "EmwAddress.hpp"
#endif /* EMW_NETWORK_EMW_MODE */
#include <cstdint>

#ifndef __PACKED_STRUCT
#define __PACKED_STRUCT struct __attribute__((packed, aligned(1)))
#endif /* __PACKED_STRUCT */

class EmwApiCore;

#define EMW_API_VERSION ("2.4.0")

class EmwCoreIpc final {
  private:
    EmwCoreIpc(void) noexcept;
  private:
    EmwCoreIpc(const EmwCoreIpc &other) = delete;
  public:
    enum Status {
      eSUCCESS = (0),
      eERROR = (-1),
      eTIMEOUT = (-2),
      eNO_MEMORY = (-3)
    };

#define ID_NONE (static_cast<std::uint16_t>(0x0000U))
#define CMD_BASE (static_cast<std::uint16_t>(ID_NONE))
  public:
    enum ApiId : std::uint16_t {
      eSYS_CMD_BASE = static_cast<std::uint16_t>(0U),
      eSYS_ECHO_CMD,
      eSYS_REBOOT_CMD,
      eSYS_VERSION_CMD,
      eSYS_RESET_CMD,
      eSYS_FOTA_START_CMD,
      eSYS_CFG_SERVER_START_CMD,
      eSYS_CFG_SERVER_STOP_CMD,

      eWIFI_CMD_BASE = static_cast<std::uint16_t>(CMD_BASE + 0x0100U),
      eWIFI_GET_MAC_CMD,
      eWIFI_SCAN_CMD,
      eWIFI_CONNECT_CMD,
      eWIFI_DISCONNECT_CMD,
      eWIFI_SOFTAP_START_CMD,
      eWIFI_SOFTAP_STOP_CMD,
      eWIFI_GET_IP_CMD,
      eWIFI_GET_LINKINFO_CMD,
      eWIFI_PS_ON_CMD,
      eWIFI_PS_OFF_CMD,
      eWIFI_PING_CMD,
      eWIFI_BYPASS_SET_CMD,
      eWIFI_BYPASS_GET_CMD,
      eWIFI_BYPASS_OUT_CMD,
      eWIFI_EAP_SET_CERT_CMD,
      eWIFI_EAP_CONNECT_CMD,
      eWIFI_WPS_CONNECT_CMD,
      eWIFI_WPS_STOP_CMD,
      eWIFI_GET_IP6_STATE_CMD,
      eWIFI_GET_IP6_ADDR_CMD,
      eWIFI_GET_SOFT_MAC_CMD,
      eWIFI_PING6_CMD,

      eSOCKET_CMD_BASE = static_cast<std::uint16_t>(CMD_BASE + 0x0200U),
      eSOCKET_CREATE_CMD,
      eSOCKET_CONNECT_CMD,
      eSOCKET_SEND_CMD,
      eSOCKET_SENDTO_CMD,
      eSOCKET_RECV_CMD,
      eSOCKET_RECVFROM_CMD,
      eSOCKET_SHUTDOWN_CMD,
      eSOCKET_CLOSE_CMD,
      eSOCKET_GETSOCKOPT_CMD,
      eSOCKET_SETSOCKOPT_CMD,
      eSOCKET_BIND_CMD,
      eSOCKET_LISTEN_CMD,
      eSOCKET_ACCEPT_CMD,
      eSOCKET_SELECT_CMD,
      eSOCKET_GETSOCKNAME_CMD,
      eSOCKET_GETPEERNAME_CMD,
      eSOCKET_GETHOSTBYNAME_CMD,
      eSOCKET_GETADDRINFO_CMD,

      eTLS_SET_VERSION_CMD = static_cast<std::uint16_t>(eSOCKET_CMD_BASE + 0x0081U),
      eTLS_SET_CLIENT_CERTIFICATE_CMD,
      eTLS_SET_SERVER_CERTIFICATE_CMD,
      eTLS_ACCEPT_CMD,
      eTLS_CONNECT_SNI_CMD,
      eTLS_SEND_CMD,
      eTLS_RECEIVE_CMD,
      eTLS_CLOSE_CMD,
      eTLS_SET_NONBLOCK_CMD
    };
  public:
    static void construct(const EmwApiCore *corePtr) noexcept;
  public:
    static void destruct(void) noexcept;
  public:
    static void Poll(void *THIS, const void *argumentPtr, std::uint32_t timeoutInMs) noexcept;
  public:
    static Status Request(const EmwApiCore &core,
                          std::uint8_t (&command)[], std::uint16_t commandSize,
                          std::uint8_t (&response)[], std::uint16_t &responseSize,
                          std::uint32_t timeoutInMs) noexcept;
  public:
    static void ResetIo(void) noexcept;
  public:
    static Status testEcho(const EmwApiCore &core,
                           std::uint8_t (&dataIn)[], std::uint16_t dataInLength,
                           std::uint8_t (&dataOut)[], std::uint16_t &dataOutLength) noexcept;


  public:
    typedef __PACKED_STRUCT CmdParams_s {
      constexpr CmdParams_s(void) noexcept = default;
      constexpr explicit CmdParams_s(std::uint16_t apiIdentifier) noexcept
        : apiId{
        static_cast<std::uint8_t>(apiIdentifier & 0x00FFU),
        static_cast<std::uint8_t>((apiIdentifier & 0xFF00U) >> 8)
      } {}
      std::uint8_t reqId[4] {};
      std::uint8_t apiId[2] {};
    } CmdParams_t;

  public:
    typedef __PACKED_STRUCT SysCommonResponseParams_s {
      std::int32_t status {-1};
    } SysCommonResponseParams_t;

  public:
    typedef __PACKED_STRUCT SysFotaStartParams_s {
      char url[256] {};
      char md5[64] {};
    } SysFotaStartParams_t;

  public:
    typedef __PACKED_STRUCT IpcSysFotaStartParams_s {
      CmdParams_t ipcParams {EmwCoreIpc::eSYS_FOTA_START_CMD};
      SysFotaStartParams_t fotaStartParams {};
    } IpcSysFotaStartParams_t;

  public:
    typedef __PACKED_STRUCT IpcInterfaceParams_s {
      constexpr explicit IpcInterfaceParams_s(std::uint8_t interfaceNumber) noexcept
        : interfaceNum{interfaceNumber} {}
      CmdParams_t ipcParams {EmwCoreIpc::eWIFI_GET_IP_CMD};
      std::uint8_t interfaceNum;
    } IpcInterfaceParams_t;

  public:
    typedef __PACKED_STRUCT IpcAddressSlotInterfaceParams_s {
      CmdParams_t ipcParams {EmwCoreIpc::eWIFI_GET_IP6_STATE_CMD};
      struct {
        std::uint8_t addressSlot;
        std::uint8_t interfaceNum;
      } addressSlotInterfaceNum {};
    } IpcAddressSlotInterfaceParams_t;

  public:
    typedef __PACKED_STRUCT IpcNoParams_s {
      constexpr IpcNoParams_s(void) noexcept = default;
      constexpr explicit IpcNoParams_s(EmwCoreIpc::ApiId apiIdentifier) noexcept
        : ipcParams(apiIdentifier) {}
      CmdParams_t ipcParams {};
    } IpcNoParams_t;

  public:
    typedef __PACKED_STRUCT WiFiScanParams_s {
      constexpr WiFiScanParams_s(void) noexcept = default;
      std::int8_t ssid[33] {};
    } WiFiScanParams_t;

  public:
    typedef __PACKED_STRUCT IpcWiFiScanParams_s {
      constexpr IpcWiFiScanParams_s(void) noexcept = default;
      CmdParams_t ipcParams {EmwCoreIpc::eWIFI_SCAN_CMD};
      WiFiScanParams_t scanParams {};
    } IpcWiFiScanParams_t;

  public:
    typedef __PACKED_STRUCT WiFiScanResponseParams_s {
      constexpr WiFiScanResponseParams_s(void) noexcept = default;
      std::uint8_t numberOf {};
      EmwApiBase::ApInfo_t ap[1] {};
    } WiFiScanResponseParams_t;

  public:
    typedef __PACKED_STRUCT WiFiConnectParams_s {
      constexpr WiFiConnectParams_s(void) noexcept = default;
      char ssid[33] {};
      char key[65] {};
      std::int32_t keyLength {};
      std::uint8_t useAttribute {};
      std::uint8_t useIp {};
      EmwApiBase::ConnectAttributes_t attr {};
      EmwApiBase::IpAttributes_t ip {};
    } WiFiConnectParams_t;

  public:
    typedef __PACKED_STRUCT IpcWiFiConnectParams_s {
      constexpr IpcWiFiConnectParams_s(void) noexcept = default;
      CmdParams_t ipcParams {EmwCoreIpc::eWIFI_CONNECT_CMD};
      WiFiConnectParams_t connectParams {};
    } IpcWiFiConnectParams_t;

  public:
    typedef __PACKED_STRUCT WiFiLinkInfo_s{
      constexpr WiFiLinkInfo_s(void) noexcept = default;
      std::int32_t isConnected {};
      std::int32_t rssi {};
      std::int8_t ssid[33] {};
      std::uint8_t bssid[6] {};
      std::int8_t key[65] {};
      std::int32_t channel {};
      EmwApiBase::Security_t security {};
    } WiFiLinkInfo_t;

  public:
    typedef __PACKED_STRUCT WiFiGetLinkInfoResponseParams_s {
      constexpr WiFiGetLinkInfoResponseParams_s(void) noexcept = default;
      std::int32_t status {-1};
      WiFiLinkInfo_t info {};
    } WiFiGetLinkInfoResponseParams_t;

  public:
    typedef __PACKED_STRUCT WiFiGetIpResponseParams_s {
      constexpr WiFiGetIpResponseParams_s(void) noexcept = default;
      std::int32_t status {-1};
      EmwApiBase::IpAttributes_t ip {};
    } WiFiGetIpResponseParams_t;

  public:
    typedef __PACKED_STRUCT WiFiSoftApStartParams_s {
      constexpr WiFiSoftApStartParams_s(void) noexcept = default;
      std::int8_t ssid[32] {};
      std::int8_t key[64] {};
      std::int32_t channel {};
      EmwApiBase::IpAttributes_t ip {};
    } WiFiSoftApStartParams_t;

  public:
    typedef __PACKED_STRUCT IpcWiFiSoftApStartParams_s {
      constexpr IpcWiFiSoftApStartParams_s(void) noexcept = default;
      CmdParams_t ipcParams {EmwCoreIpc::eWIFI_SOFTAP_START_CMD};
      WiFiSoftApStartParams_t softApStartParams {};
    } IpcWiFiSoftApStartParams_t;

  public:
    typedef __PACKED_STRUCT WiFiBypassSetParams_s {
      constexpr WiFiBypassSetParams_s(void) noexcept = default;
      std::int32_t mode {};
    } WiFiBypassSetParams_t;

  public:
    typedef __PACKED_STRUCT IpcWiFiBypassSetParams_s {
      constexpr IpcWiFiBypassSetParams_s(void) noexcept = default;
      CmdParams_t ipcParams {EmwCoreIpc::eWIFI_BYPASS_SET_CMD};
      WiFiBypassSetParams_t bypassSetParams {};
    } IpcWiFiBypassSetParams_t;

  public:
    typedef __PACKED_STRUCT WiFiBypassGetResponseParams_s {
      constexpr WiFiBypassGetResponseParams_s(void) noexcept = default;
      std::int32_t mode {};
    } WiFiBypassGetResponseParams_t;

  public:
    typedef __PACKED_STRUCT WiFiBypassOutParams_s {
      constexpr WiFiBypassOutParams_s(void) noexcept = default;
      std::int32_t idx {};
      std::uint8_t useless[16] {};
      std::uint16_t dataLength {};
    } WiFiBypassOutParams_t;

  public:
    typedef __PACKED_STRUCT IpcWiFiBypassOutParams_s {
      constexpr IpcWiFiBypassOutParams_s(void) noexcept = default;
      CmdParams_t ipcParams {EmwCoreIpc::eWIFI_BYPASS_OUT_CMD};
      WiFiBypassOutParams_t bypassOutParams {};
    } IpcWiFiBypassOutParams_t;

  public:
    typedef __PACKED_STRUCT WiFiBypassInParams_s {
      constexpr WiFiBypassInParams_s(void) noexcept = default;
      std::int32_t idx {};
      std::uint8_t useless[16] {};
      std::uint16_t totalLength {};
    } WiFiBypassInParams_t;

  public:
    enum {
      EAP_ROOTCA = 0x01,
      EAP_CLIENT_CERT,
      EAP_CLIENT_KEY,
      EAP_CERT_TYPE_MAX
    };

  public:
    typedef __PACKED_STRUCT WiFiEapSetCertParams_s {
      constexpr WiFiEapSetCertParams_s(void) noexcept = default;
      std::uint8_t type {};
      std::uint16_t length {};
      char cert[1] {};
    } WiFiEapSetCertParams_t;

  public:
    typedef __PACKED_STRUCT IpcWiFiEapSetCertParams_s {
      constexpr IpcWiFiEapSetCertParams_s(void) noexcept = default;
      CmdParams_t ipcParams {EmwCoreIpc::eWIFI_EAP_SET_CERT_CMD};
      WiFiEapSetCertParams_t eapSetCertParams {};
    } IpcWiFiEapSetCertParams_t;

  public:
    typedef __PACKED_STRUCT WiFiEapConnectParams_s {
      constexpr WiFiEapConnectParams_s(void) noexcept = default;
      char ssid[32] {};
      char identity[32] {};
      char password[64] {};
      std::uint8_t attrUsed {};
      EmwApiBase::EapAttributes_t attr {};
      std::uint8_t ipUsed {};
      EmwApiBase::IpAttributes_t ip {};
    } WiFiEapConnectParams_t;

  public:
    typedef __PACKED_STRUCT IpcWiFiEapConnectParams_s {
      constexpr IpcWiFiEapConnectParams_s(void) noexcept = default;
      CmdParams_t ipcParams {EmwCoreIpc::eWIFI_EAP_CONNECT_CMD};
      WiFiEapConnectParams_t eapConnectParams {};
    } IpcWiFiEapConnectParams_t;

  public:
    typedef __PACKED_STRUCT WiFiGetIp6StateParams_s {
      constexpr WiFiGetIp6StateParams_s(void) noexcept = default;
      std::uint8_t addressSlot {};
      std::uint8_t interfaceNum {};
    } WiFiGetIp6StateParams_t;

  public:
    typedef __PACKED_STRUCT WiFiGetIp6StateResponseParams_s {
      constexpr WiFiGetIp6StateResponseParams_s(void) noexcept = default;
      std::uint8_t state {};
    } WiFiGetIp6StateResponseParams_t;

  public:
    typedef __PACKED_STRUCT WiFiGetIp6AddrParams_s {
      constexpr WiFiGetIp6AddrParams_s(void) noexcept = default;
      constexpr explicit WiFiGetIp6AddrParams_s(std::uint8_t addressSlot, std::uint8_t interfaceNumber) noexcept
        : slot{addressSlot}, interface{interfaceNumber} {}
      std::uint8_t slot {};
      std::uint8_t interface {};
    } WiFiGetIp6AddrParams_t;

  public:
    typedef __PACKED_STRUCT IpcWiFiGetIp6AddrParams_s {
      constexpr IpcWiFiGetIp6AddrParams_s(void) noexcept = default;
      constexpr explicit IpcWiFiGetIp6AddrParams_s(std::uint8_t addressSlot,
          std::uint8_t interfaceNumber) noexcept
        : getIp6AddrParams(addressSlot, interfaceNumber) {}
      CmdParams_t ipcParams {EmwCoreIpc::eWIFI_GET_IP6_ADDR_CMD};
      WiFiGetIp6AddrParams_t getIp6AddrParams {};
    } IpcWiFiGetIp6AddrParams_t;

  public:
    typedef __PACKED_STRUCT WiFiGetIp6AddrResponseParams_s {
      constexpr WiFiGetIp6AddrResponseParams_s(void) noexcept = default;
      std::int32_t status {-1};
      std::uint8_t ip6[16] {};
    } WiFiGetIp6AddrResponseParams_t;

#if defined(EMW_NETWORK_EMW_MODE)
  public:
    typedef __PACKED_STRUCT WiFiPingParams_s {
      constexpr WiFiPingParams_s(void) noexcept = default;
      char hostname[255] {};
      std::int32_t count {};
      std::int32_t delayInMs {};
    } WiFiPingParams_t;

  public:
    typedef __PACKED_STRUCT IpcWiFiPingParams_s {
      constexpr explicit IpcWiFiPingParams_s(std::uint16_t apiIdentifier) noexcept
        : ipcParams(apiIdentifier) {}
      CmdParams_t ipcParams {};
      WiFiPingParams_t pingParams {};
    } IpcWiFiPingParams_t;

  public:
    typedef __PACKED_STRUCT WiFiPingResponseParams_s {
      constexpr WiFiPingResponseParams_s(void) noexcept = default;
      std::int32_t numberOf {};
      std::int32_t delaysInMs[10] {};
    } WiFiPingResponseParams_t;

  public:
    typedef __PACKED_STRUCT SocketCreateParams_s {
      constexpr SocketCreateParams_s(void) noexcept = default;
      constexpr SocketCreateParams_s(std::int32_t internetDomain, std::int32_t socketType, std::int32_t protocolIdentifier) noexcept
        : domain{internetDomain}, type{socketType}, protocol{protocolIdentifier} {}
      std::int32_t domain {};
      std::int32_t type {};
      std::int32_t protocol {};
    } SocketCreateParams_t;

  public:
    typedef __PACKED_STRUCT IpcSocketCreateParams_s {
      constexpr IpcSocketCreateParams_s(void) noexcept = default;
      constexpr explicit IpcSocketCreateParams_s(std::int32_t internetDomain, std::int32_t socketType,
          std::int32_t protocolIdentifier) noexcept
        : createParams(internetDomain, socketType, protocolIdentifier) {}
      CmdParams_t ipcParams {EmwCoreIpc::eSOCKET_CREATE_CMD};
      SocketCreateParams_t createParams {};
    } IpcSocketCreateParams_t;

  public:
    typedef __PACKED_STRUCT SocketCreateResponseParams_s {
      constexpr SocketCreateResponseParams_s(void) noexcept = default;
      std::int32_t fd {-1};
    } SocketCreateResponseParams_t;

  public:
    typedef __PACKED_STRUCT SocketSetSockOptParams_s {
      constexpr SocketSetSockOptParams_s(void) noexcept = default;
      constexpr explicit SocketSetSockOptParams_s(std::int32_t socketDescriptor, std::int32_t level,
          std::int32_t name) noexcept
        : socket{socketDescriptor}, level{level}, name{name} {}
      std::int32_t socket {-1};
      std::int32_t level {};
      std::int32_t name {};
      EmwAddress::SockLen_t length {};
      std::uint8_t value[16] {};
    } SocketSetSockOptParams_t;

  public:
    typedef __PACKED_STRUCT IpcSocketSetSockOptParams_s {
      constexpr IpcSocketSetSockOptParams_s(void) noexcept = default;
      constexpr explicit IpcSocketSetSockOptParams_s(std::int32_t socketDescriptor, std::int32_t level, std::int32_t name) noexcept
        : setSockOptParams(socketDescriptor, level, name) {}
      CmdParams_t ipcParams {EmwCoreIpc::eSOCKET_SETSOCKOPT_CMD};
      SocketSetSockOptParams_t setSockOptParams {};
    } IpcSocketSetSockOptParams_t;

  public:
    typedef __PACKED_STRUCT SocketSetSockOptResponseParams_s {
      constexpr SocketSetSockOptResponseParams_s(void) noexcept = default;
      std::int32_t status {-1};
    } SocketSetSockOptResponseParams_t;

  public:
    typedef __PACKED_STRUCT SocketGetSockOptParams_s {
      constexpr SocketGetSockOptParams_s(void) noexcept = default;
      constexpr explicit SocketGetSockOptParams_s(std::int32_t socketDescriptor, std::int32_t level,
          std::int32_t name) noexcept
        : socket{socketDescriptor}, level{level}, name{name} {}
      std::int32_t socket {-1};
      std::int32_t level {};
      std::int32_t name {};
    } SocketGetSockOptParams_t;

  public:
    typedef __PACKED_STRUCT IpcSocketGetSockOptParams_s {
      constexpr IpcSocketGetSockOptParams_s(void) noexcept = default;
      constexpr explicit IpcSocketGetSockOptParams_s(std::int32_t socketDescriptor, std::int32_t level,
          std::int32_t name) noexcept
        : getSockOptParams(socketDescriptor, level, name) {}
      CmdParams_t ipcParams {};
      SocketGetSockOptParams_t getSockOptParams {};
    } IpcSocketGetSockOptParams_t;

  public:
    typedef __PACKED_STRUCT SocketGetSockOptResponseParams_s {
      constexpr SocketGetSockOptResponseParams_s(void) noexcept = default;
      std::int32_t status {-1};
      EmwAddress::SockLen_t length {};
      std::uint8_t value[16] {};
    } SocketGetSockOptResponseParams_t;

  public:
    typedef __PACKED_STRUCT SocketBindParams_s {
      constexpr SocketBindParams_s(void) noexcept = default;
      std::int32_t socket {-1};
      EmwAddress::SockAddrStorage_t addr {};
      EmwAddress::SockLen_t length {};
    } SocketBindParams_t;

  public:
    typedef __PACKED_STRUCT IpcSocketBindParams_s {
      constexpr IpcSocketBindParams_s(void) noexcept = default;
      CmdParams_t ipcParams {EmwCoreIpc::eSOCKET_BIND_CMD};
      SocketBindParams_t bindParams {};
    } IpcSocketBindParams_t;

  public:
    typedef __PACKED_STRUCT SocketBindResponseParams_s {
      constexpr SocketBindResponseParams_s(void) noexcept = default;
      std::int32_t status {-1};
    } SocketBindResponseParams_t;

  public:
    typedef __PACKED_STRUCT SocketConnectParams_s {
      constexpr SocketConnectParams_s(void) noexcept = default;
      std::int32_t socket {-1};
      EmwAddress::SockAddrStorage_t addr {};
      EmwAddress::SockLen_t length {};
    } SocketConnectParams_t;

  public:
    typedef __PACKED_STRUCT IpcSocketConnectParams_s {
      constexpr IpcSocketConnectParams_s(void) noexcept = default;
      CmdParams_t ipcParams {EmwCoreIpc::eSOCKET_CONNECT_CMD};
      SocketConnectParams_t connectParams {};
    } IpcSocketConnectParams_t;

  public:
    typedef __PACKED_STRUCT SocketConnectResponseParams_s {
      constexpr SocketConnectResponseParams_s(void) noexcept = default;
      std::int32_t status {-1};
    } SocketConnectResponseParams_t;

  public:
    typedef __PACKED_STRUCT SocketShutDownParams_s {
      constexpr SocketShutDownParams_s(void) noexcept = default;
      constexpr explicit SocketShutDownParams_s(std::int32_t fileDes, std::int32_t how) noexcept
        : filedes{fileDes}, how{how} {}
      std::int32_t filedes {-1};
      std::int32_t how {};
    } SocketShutdownParams_t;

  public:
    typedef __PACKED_STRUCT IpcSocketShutDownParams_s {
      constexpr IpcSocketShutDownParams_s(void) noexcept = default;
      constexpr explicit IpcSocketShutDownParams_s(std::int32_t fileDes, std::int32_t how) noexcept
        : shutDownParams(fileDes, how) {}
      CmdParams_t ipcParams {EmwCoreIpc::eSOCKET_SHUTDOWN_CMD};
      SocketShutdownParams_t shutDownParams {};
    } IpcSocketShutDownParams_t;

  public:
    typedef __PACKED_STRUCT SocketShutDownResponseParams_s {
      constexpr SocketShutDownResponseParams_s(void) noexcept = default;
      std::int32_t status {-1};
    } SocketShutDownResponseParams_t;

  public:
    typedef __PACKED_STRUCT SocketCloseParams_s {
      constexpr SocketCloseParams_s(void) noexcept = default;
      std::int32_t filedes {-1};
    } SocketCloseParams_t;

  public:
    typedef __PACKED_STRUCT IpcSocketCloseParams_s {
      constexpr IpcSocketCloseParams_s(void) noexcept = default;
      CmdParams_t ipcParams {EmwCoreIpc::eSOCKET_CLOSE_CMD};
      SocketCloseParams_t closeParams {};
    } IpcSocketCloseParams_t;

  public:
    typedef __PACKED_STRUCT SocketCloseResponseParams_s {
      constexpr SocketCloseResponseParams_s(void) noexcept = default;
      std::int32_t status {-1};
    } SocketCloseResponseParams_t;

  public:
    typedef __PACKED_STRUCT SocketSendParams_s {
      constexpr SocketSendParams_s(void) noexcept = default;
      std::int32_t socket {-1};
      std::size_t size {};
      std::int32_t flags {};
      std::uint8_t buffer[1] {};
    } SocketSendParams_t;

  public:
    typedef __PACKED_STRUCT IpcSocketSendParams_s {
      constexpr IpcSocketSendParams_s(void) noexcept = default;
      CmdParams_t ipcParams {EmwCoreIpc::eSOCKET_SEND_CMD};
      SocketSendParams_t sendParams {};
    } IpcSocketSendParams_t;

  public:
    typedef __PACKED_STRUCT SocketSendResponseParams_s {
      constexpr SocketSendResponseParams_s(void) noexcept = default;
      std::int32_t sent {};
    } SocketSendResponseParams_t;

  public:
    typedef __PACKED_STRUCT SocketSendToParams_s {
      constexpr SocketSendToParams_s(void) noexcept = default;
      std::int32_t socket {-1};
      std::size_t size {};
      std::int32_t flags {};
      EmwAddress::SockAddrStorage_t addr {};
      EmwAddress::SockLen_t length {};
      std::uint8_t buffer[1] {};
    } SocketSendToParams_t;

  public:
    typedef __PACKED_STRUCT IpcSocketSendToParams_s {
      constexpr IpcSocketSendToParams_s(void) noexcept = default;
      CmdParams_t ipcParams {EmwCoreIpc::eSOCKET_SENDTO_CMD};
      SocketSendToParams_t sendToParams {};
    } IpcSocketSendToParams_t;

  public:
    typedef __PACKED_STRUCT SocketSendToResponseParams_s {
      constexpr SocketSendToResponseParams_s(void) noexcept = default;
      std::int32_t sent {};
    } SocketSendToResponseParams_t;

  public:
    typedef __PACKED_STRUCT SocketReceiveParams_s {
      constexpr SocketReceiveParams_s(void) noexcept = default;
      constexpr SocketReceiveParams_s(std::int32_t socketDescriptor, std::size_t size, std::int32_t options) noexcept
        : socket{socketDescriptor}, size{size}, flags{options} {}
      std::int32_t socket {-1};
      std::size_t size {};
      std::int32_t flags {};
    } SocketReceiveParams_t;

  public:
    typedef __PACKED_STRUCT IpcSocketReceiveParams_s {
      constexpr IpcSocketReceiveParams_s(void) noexcept = default;
      constexpr explicit IpcSocketReceiveParams_s(std::int32_t socketDescriptor, std::size_t size,
          std::int32_t option) noexcept
        : receiveParams(socketDescriptor, size, option) {}
      CmdParams_t ipcParams {EmwCoreIpc::eSOCKET_RECV_CMD};
      SocketReceiveParams_t receiveParams {};
    } IpcSocketReceiveParams_t;

  public:
    typedef __PACKED_STRUCT SocketReceiveResponseParams_s {
      constexpr SocketReceiveResponseParams_s(void) noexcept = default;
      std::int32_t received {};
      std::uint8_t buffer[1] {};
    } SocketReceiveResponseParams_t;

  public:
    typedef __PACKED_STRUCT SocketReceivefromParams_s {
      constexpr SocketReceivefromParams_s(void) noexcept = default;
      std::int32_t socket {-1};
      std::size_t size {};
      std::int32_t flags {};
    } SocketReceivefromParams_t;

  public:
    typedef __PACKED_STRUCT IpcSocketReceiveFromParams_s {
      constexpr IpcSocketReceiveFromParams_s(void) noexcept = default;
      CmdParams_t ipcParams {EmwCoreIpc::eSOCKET_RECVFROM_CMD};
      SocketReceivefromParams_t receiveFromParams {};
    } IpcSocketReceiveFromParams_t;

  public:
    typedef __PACKED_STRUCT SocketReceiveFromResponseParams_s {
      constexpr SocketReceiveFromResponseParams_s(void) noexcept = default;
      std::int32_t received {};
      EmwAddress::SockAddrStorage_t addr {};
      EmwAddress::SockLen_t length {};
      std::uint8_t buffer[1] {};
    } SocketReceiveFromResponseParams_t;

  public:
    typedef __PACKED_STRUCT SocketGetHostByNameParams_s {
      constexpr SocketGetHostByNameParams_s(void) noexcept = default;
      char name[253] {};
    } SocketGetHostByNameParams_t;

  public:
    typedef __PACKED_STRUCT IpcSocketGetHostByNameParams_s {
      constexpr IpcSocketGetHostByNameParams_s(void) noexcept = default;
      CmdParams_t ipcParams {EmwCoreIpc::eSOCKET_GETHOSTBYNAME_CMD};
      SocketGetHostByNameParams_t getHostByNameParams {};
    } IpcSocketGetHostByNameParams_t;

  public:
    typedef __PACKED_STRUCT SocketGetHostByNameResponseParams_s {
      constexpr SocketGetHostByNameResponseParams_s(void) noexcept = default;
      std::int32_t status {-1};
      std::uint32_t s_addr {};
    } SocketGetHostByNameResponseParams_t;

  public:
    typedef __PACKED_STRUCT SocketGetAddrInfoParams_s {
      constexpr SocketGetAddrInfoParams_s(void) noexcept = default;
      char nodeName[255 + 1] {};
      char serviceName[255 + 1] {};
      EmwAddress::AddrInfo_t hints {};
    } SocketGetAddrInfoParams_t;

  public:
    typedef __PACKED_STRUCT IpcSocketGetAddrInfoParam_s {
      constexpr IpcSocketGetAddrInfoParam_s(void) noexcept = default;
      CmdParams_t ipcParams {EmwCoreIpc::eSOCKET_GETADDRINFO_CMD};
      SocketGetAddrInfoParams_t getAddrInfoParams {};
    } IpcSocketGetAddrInfoParam_t;

  public:
    typedef __PACKED_STRUCT SocketGetAddrInfoResponseParam_s {
      constexpr SocketGetAddrInfoResponseParam_s(void) noexcept = default;
      std::int32_t status {-1};
      EmwAddress::AddrInfo_t res {};
    } SocketGetAddrInfoResponseParam_t;

  public:
    typedef __PACKED_STRUCT SocketGetPeerNameParams_s {
      constexpr SocketGetPeerNameParams_s(void) noexcept = default;
      std::int32_t sockfd {-1};
    } SocketGetPeerNameParams_t;

  public:
    typedef __PACKED_STRUCT IpcSocketGetPeerNameParams_s {
      constexpr IpcSocketGetPeerNameParams_s(void) noexcept = default;
      CmdParams_t ipcParams {EmwCoreIpc::eSOCKET_GETPEERNAME_CMD};
      SocketGetPeerNameParams_t getPeerNameParams {};
    } IpcSocketGetPeerNameParams_t;

  public:
    typedef __PACKED_STRUCT SocketGetPeerNameResponseParams_s {
      constexpr SocketGetPeerNameResponseParams_s(void) noexcept = default;
      std::int32_t status {-1};
      EmwAddress::SockAddrStorage_t name {};
      EmwAddress::SockLen_t nameLength {};
    } SocketGetPeerNameResponseParams_t;

  public:
    typedef __PACKED_STRUCT SocketGetSockNameParams_s {
      constexpr SocketGetSockNameParams_s(void) noexcept = default;
      std::int32_t sockfd {-1};
    } SocketGetSockNameParams_t;

  public:
    typedef __PACKED_STRUCT IpcSocketGetSockNameParams_s {
      constexpr IpcSocketGetSockNameParams_s(void) noexcept = default;
      CmdParams_t ipcParams {EmwCoreIpc::eSOCKET_GETSOCKNAME_CMD};
      SocketGetSockNameParams_t getSockNameParams {};
    } IpcSocketGetSockNameParams_t;

  public:
    typedef __PACKED_STRUCT SocketGetSockNameResponseParams_s {
      constexpr SocketGetSockNameResponseParams_s(void) noexcept = default;
      std::int32_t status {-1};
      EmwAddress::SockAddrStorage_t name {};
      EmwAddress::SockLen_t nameLength {};
    } SocketGetSockNameResponseParams_t;

  public:
    typedef __PACKED_STRUCT {
      std::int32_t socket {};
      std::int32_t backlog {};
    } SocketListenParams_t;

  public:
    typedef __PACKED_STRUCT {
      CmdParams_t ipcParams {};
      SocketListenParams_t listenParams {};
    } IpcSocketListenParams_t;

  public:
    typedef __PACKED_STRUCT {
      std::int32_t status {};
    } SocketListenResponseParams_t;

  public:
    typedef __PACKED_STRUCT {
      std::int32_t socket {};
    } SocketAcceptParams_t;

  public:
    typedef __PACKED_STRUCT {
      CmdParams_t ipcParams {};
      SocketAcceptParams_t acceptParams {};
    } IpcSocketAcceptParams_t;

  public:
    typedef __PACKED_STRUCT {
      std::int32_t socket {};
      EmwAddress::SockAddrStorage_t addr {};
      EmwAddress::SockLen_t length {};
    } SocketAcceptResponseParams_t;

  public:
    typedef __PACKED_STRUCT TlsSetVersionParams_s {
      constexpr TlsSetVersionParams_s(void) noexcept = default;
      constexpr explicit TlsSetVersionParams_s(std::uint8_t setVersion) noexcept
        : version{setVersion} {}
      std::uint8_t version {};
    } TlsSetVersionParams_t;

  public:
    typedef __PACKED_STRUCT IpcTlsSetVersionParams_s {
      constexpr IpcTlsSetVersionParams_s(void) noexcept = default;
      constexpr explicit IpcTlsSetVersionParams_s(std::uint8_t setVersion) noexcept
        : setVersionParams(setVersion) {}
      CmdParams_t ipcParams {EmwCoreIpc::eTLS_SET_VERSION_CMD};
      TlsSetVersionParams_t setVersionParams {};
    } IpcTlsSetVersionParams_t;

  public:
    typedef __PACKED_STRUCT TlsSetVersionResponseParams_s {
      constexpr TlsSetVersionResponseParams_s(void) noexcept = default;
      std::int32_t status {-1};
    } TlsSetVersionResponseParams_t;

  public:
    typedef __PACKED_STRUCT TlsSetClientCertificateParams_s {
      constexpr TlsSetClientCertificateParams_s(void) noexcept = default;
      std::uint16_t certificatePemSize {};
      std::uint16_t privateKeyPemSize {};
      char certificateData[1] {};
    } TlsSetClientCertificateParams_t;

  public:
    typedef __PACKED_STRUCT IpcTlsSetClientCertificateParams_s {
      constexpr IpcTlsSetClientCertificateParams_s(void) noexcept = default;
      CmdParams_t ipcParams {EmwCoreIpc::eTLS_SET_CLIENT_CERTIFICATE_CMD};
      TlsSetClientCertificateParams_t setClientCertificateParams {};
    } IpcTlsSetClientCertificateParams_t;

  public:
    typedef __PACKED_STRUCT TlsSetClientCertificateResponseParams_s {
      constexpr TlsSetClientCertificateResponseParams_s(void) noexcept = default;
      std::int32_t status {-1};
    } TlsSetClientCertificateResponseParams_t;

  public:
    typedef __PACKED_STRUCT TlsSetServerCertificateParams_s {
      constexpr TlsSetServerCertificateParams_s(void) noexcept = default;
      std::uint16_t certificatePemSize {};
      std::uint16_t privateKeyPemSize {};
      std::uint16_t verifyCaSize {};
      char certificateData[1] {};
    } TlsSetServerCertificateParams_t;

  public:
    typedef __PACKED_STRUCT IpcTlsSetServerCertificateParams_s {
      constexpr IpcTlsSetServerCertificateParams_s(void) noexcept = default;
      CmdParams_t ipcParams {EmwCoreIpc::eTLS_SET_SERVER_CERTIFICATE_CMD};
      TlsSetServerCertificateParams_t setServerCertificateParams {};
    } IpcTlsSetServerCertificateParams_t;

  public:
    typedef __PACKED_STRUCT TlsSetServerCertificateResponseParams_s {
      constexpr TlsSetServerCertificateResponseParams_s(void) noexcept = default;
      std::int32_t status {-1};
    } TlsSetServerCertificateResponseParams_t;

  public:
    typedef __PACKED_STRUCT TlsAcceptParams_s {
      constexpr TlsAcceptParams_s(void) noexcept = default;
      std::int32_t fd {-1};
    } TlsAcceptParams_t;

  public:
    typedef __PACKED_STRUCT TlsAcceptResponseParams_s {
      constexpr TlsAcceptResponseParams_s(void) noexcept = default;
      EmwApiBase::Mtls_t tlsPtr {};
    } TlsAcceptResponseParams_t;

  public:
    typedef __PACKED_STRUCT TlsConnectSniParams_s {
      constexpr TlsConnectSniParams_s(void) noexcept = default;
      EmwAddress::SockAddrStorage_t addr {};
      EmwAddress::SockLen_t length {};
      char sniServerName[128] {};
      std::int32_t caLength {};
      char ca[1] {};
    } TlsConnectSniParams_t;

  public:
    typedef __PACKED_STRUCT IpcTlsConnectSniParams_s {
      constexpr IpcTlsConnectSniParams_s(void) noexcept = default;
      CmdParams_t ipcParams {EmwCoreIpc::eTLS_CONNECT_SNI_CMD};
      TlsConnectSniParams_t connectSniParams {};
    } IpcTlsConnectSniParams_t;

  public:
    typedef __PACKED_STRUCT TlsConnectSniResponseParams_s {
      constexpr TlsConnectSniResponseParams_s(void) noexcept = default;
      EmwApiBase::Mtls_t tlsPtr {};
      std::int32_t emwErrno {};
    } TlsConnectSniResponseParams_t;

  public:
    typedef __PACKED_STRUCT TlsSendParams_s {
      constexpr TlsSendParams_s(void) noexcept = default;
      EmwApiBase::Mtls_t tlsPtr {};
      std::size_t size {};
      std::uint8_t buffer[1] {};
    } TlsSendParams_t;

  public:
    typedef __PACKED_STRUCT IpcTlsSendParams_s {
      constexpr IpcTlsSendParams_s(void) noexcept = default;
      CmdParams_t ipcParams {EmwCoreIpc::eTLS_SEND_CMD};
      TlsSendParams_t sendParams {};
    } IpcTlsSendParams_t;

  public:
    typedef __PACKED_STRUCT TlsSendResponseParams_s {
      constexpr TlsSendResponseParams_s(void) noexcept = default;
      std::int32_t sent {-1};
    } TlsSendResponseParams_t;

  public:
    typedef __PACKED_STRUCT TlsReceiveParams_s {
      constexpr TlsReceiveParams_s(void) noexcept = default;
      constexpr explicit TlsReceiveParams_s(EmwApiBase::Mtls_t tlsKey) noexcept
        : tlsPtr{tlsKey} {}
      EmwApiBase::Mtls_t tlsPtr {};
      std::size_t size {};
    } TlsReceiveParams_t;

  public:
    typedef __PACKED_STRUCT IpcTlsReceiveParams_s {
      constexpr IpcTlsReceiveParams_s(void) noexcept = default;
      constexpr explicit IpcTlsReceiveParams_s(EmwApiBase::Mtls_t tlsKey) noexcept
        : receiveParams(tlsKey) {}
      CmdParams_t ipcParams {EmwCoreIpc::eTLS_RECEIVE_CMD};
      TlsReceiveParams_t receiveParams {};
    } IpcTlsReceiveParams_t;

  public:
    typedef __PACKED_STRUCT TlsReceiveResponseParams_s {
      constexpr TlsReceiveResponseParams_s(void) noexcept = default;
      std::int32_t received {-1};
      std::uint8_t buffer[1] {};
    } TlsReceiveResponseParams_t;

  public:
    typedef __PACKED_STRUCT TlsCloseParams_s {
      constexpr TlsCloseParams_s(void) noexcept = default;
      constexpr explicit TlsCloseParams_s(EmwApiBase::Mtls_t tlsKey) noexcept
        : tlsPtr{tlsKey} {}
      EmwApiBase::Mtls_t tlsPtr {};
    } TlsCloseParams_t;

  public:
    typedef __PACKED_STRUCT IpcTlsCloseParams_s {
      constexpr IpcTlsCloseParams_s(void) noexcept = default;
      constexpr explicit IpcTlsCloseParams_s(EmwApiBase::Mtls_t tlsKey) noexcept
        : closeParams(tlsKey) {}
      CmdParams_t ipcParams {EmwCoreIpc::eTLS_CLOSE_CMD};
      TlsCloseParams_t closeParams {};
    } IpcTlsCloseParams_t;

  public:
    typedef __PACKED_STRUCT TlsCloseResponseParams_s {
      constexpr TlsCloseResponseParams_s(void) noexcept = default;
      std::int32_t status {-1};
    } TlsCloseResponseParams_t;

  public:
    typedef __PACKED_STRUCT TlsSetNonblockParams_s {
      constexpr TlsSetNonblockParams_s(void) noexcept = default;
      constexpr explicit TlsSetNonblockParams_s(EmwApiBase::Mtls_t tlsKey, std::int32_t setNonblocking) noexcept
        : tlsPtr{tlsKey}, nonblock{setNonblocking} {}
      EmwApiBase::Mtls_t tlsPtr {};
      std::int32_t nonblock {-1};
    } TlsSetNonblockParams_t;

  public:
    typedef __PACKED_STRUCT IpcTlsSetNonblockParams_s {
      constexpr IpcTlsSetNonblockParams_s(void) noexcept = default;
      constexpr explicit IpcTlsSetNonblockParams_s(EmwApiBase::Mtls_t tlsKey, std::int32_t setNonblocking) noexcept
        : setNonblockParams(tlsKey, setNonblocking) {}
      CmdParams_t ipcParams {EmwCoreIpc::eTLS_SET_NONBLOCK_CMD};
      TlsSetNonblockParams_t setNonblockParams {};
    } IpcTlsSetNonblockParams_t;

  public:
    typedef __PACKED_STRUCT TlsSetNonblockResponseParams_s {
      constexpr TlsSetNonblockResponseParams_s(void) noexcept = default;
      std::int32_t status {-1};
    } TlsSetNonblockResponseParams_t;
#endif /* EMW_NETWORK_EMW_MODE */

  private:
    typedef void (*EventCallback_t)(const EmwApiCore &core, EmwNetworkStack::Buffer_t *networkBufferPtr);

#define MIPC_API_EVENT_BASE (static_cast<std::uint16_t>(0x8000U))
  private:
    enum EventId : std::uint16_t {
      eSYS_EVENT_BASE = static_cast<std::uint16_t>(MIPC_API_EVENT_BASE + 0x0000U),
      eSYS_REBOOT_EVENT,
      eSYS_FOTA_STATUS_EVENT,
      eWIFI_EVENT_BASE = static_cast<std::uint16_t>(MIPC_API_EVENT_BASE + 0x0100U),
      eWIFI_STATUS_EVENT,
      eWIFI_BYPASS_INPUT_EVENT
    };


  protected:
    static const std::uint32_t EMW_CMD_TIMEOUT = 10000U;

  private:
    typedef struct {
      EventId eventId;
      EventCallback_t callback;
    } EventItem_t;
  private:
    static void ProcessEvent(const EmwApiCore & core,
                             EmwNetworkStack::Buffer_t *networkBufferPtr) noexcept;
  private:
    static void FotaStatusEventCallback(const EmwApiCore & core,
                                        EmwNetworkStack::Buffer_t *networkBufferPtr) noexcept;
  private:
    static void RebootEventCallback(const EmwApiCore & core,
                                    EmwNetworkStack::Buffer_t *networkBufferPtr) noexcept;
  private:
    static void WiFiStatusEventCallback(const EmwApiCore & core,
                                        EmwNetworkStack::Buffer_t *networkBufferPtr) noexcept;
#if defined(EMW_NETWORK_BYPASS_MODE)
  private:
    static void WiFiNetlinkInputCallback(const EmwApiCore & core,
                                         EmwNetworkStack::Buffer_t *networkBufferPtr) noexcept;
#endif /* EMW_NETWORK_BYPASS_MODE */


  private:
    bool isUsable;
  private:
    static const std::uint16_t HEADER_SIZE = 6U;
  private:
    static const std::uint16_t PACKET_MIN_SIZE = EmwCoreIpc::HEADER_SIZE;
};
