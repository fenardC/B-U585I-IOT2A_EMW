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
#include "emw_conf.hpp"
#include "EmwApiCore.hpp"
#include "EmwAddress.hpp"
#include "EmwRtalInterface.hpp"
#include <cinttypes>
#include <cstring>
#include <memory>

#if !defined(EMW_API_DEBUG)
#define DEBUG_API_LOG(...)
#endif /* EMW_API_DEBUG */

#define BYTES_REF_CAST(data) reinterpret_cast<std::uint8_t (&)[]>(*reinterpret_cast<std::uint8_t *>(data))

template<typename T> void copyStringToArray(T destination[], const std::size_t destinationCount,
    const char *const sourceStringPtr);

#define STRING_COPY_TO_ARRAY_CHAR(DEST, SRC)                          \
  do {                                                                \
    copyStringToArray<char>((DEST), sizeof((DEST)), (SRC));           \
  } while(false)

#define STRING_COPY_TO_ARRAY_INT8(DEST, SRC)                          \
  do {                                                                \
    copyStringToArray<std::int8_t>((DEST), sizeof((DEST)), (SRC));    \
  } while(false)

#define STRING_COPY_TO_ARRAY_UINT8(DEST, SRC)                         \
  do {                                                                \
    copyStringToArray<std::uint8_t>((DEST), sizeof((DEST)), (SRC));   \
  } while(false)

#define VOID_MEMSET_ARRAY(DEST, VAL) \
static_cast<void>(std::memset(static_cast<void *>(DEST), (VAL), sizeof((DEST))))

EMW_STATS_DECLARE()

const char *EmwApiCore::ProductName = "MXCHIP-WIFI";
const char *EmwApiCore::ProductIdentifier = "EMW3080B";

static EmwRtalInterface::Mutex_t DeviceAvailableLock;

static std::uint8_t ToIpcInterface(const EmwApiBase::EmwInterface interface);

const char *EmwApiCore::GetConfigurationString(void) noexcept
{
  static const char configuration_string[] = {
    EMW_IO_NAME_STRING ", " RTAL_NAME_STRING ", " NETWORK_NAME_STRING
  };
  return configuration_string;
}

void EmwApiCore::GetStatistics(void) noexcept
{
  EMW_STATS_LOG()
}

EmwApiCore::EmwApiCore() noexcept
  : EmwCoreIpc()
  , callbacks()
  , systemInformations()
  , stationSettings()
  , timeoutInMsForIPC(10000U)
  , softAccessPointSettings()
  , lastScanResults()
{
  DEBUG_API_LOG("\n EmwApiCore::EmwApiCore()>\n")
  DEBUG_API_LOG("\n EmwApiCore::EmwApiCore()< %p\n\n", static_cast<const void*>(this))
}

EmwApiCore::~EmwApiCore(void) noexcept
{
  DEBUG_API_LOG("\n EmwApiCore::~EmwApiCore()>\n")
  DEBUG_API_LOG("\n EmwApiCore::~EmwApiCore()<%p\n\n", static_cast<const void*>(this))
}

EmwApiBase::Status EmwApiCore::checkNotified(std::uint32_t timeoutInMs) noexcept
{
  DEBUG_API_LOG(" EmwApiCore::checkNotified()>\n")

  if (EmwApiCore::Interfaces > 0U) {
    this->::EmwCoreIpc::Poll(static_cast<EmwCoreIpc*>(this), nullptr, timeoutInMs);
  }
  DEBUG_API_LOG(" EmwApiCore::checkNotified()<\n")

  return EmwApiBase::eEMW_STATUS_OK;
}

EmwApiBase::Status EmwApiCore::connect(const char (&ssidString)[33], const char (&passwordString)[65],
                                       const EmwApiBase::ConnectAttributes_t &attributes,
                                       const EmwApiBase::IpAttributes_t &ipAttributes) noexcept
{
  EmwApiBase::Status status = EmwApiBase::eEMW_STATUS_ERROR;
  const std::size_t ssid_string_length = std::strlen(ssidString);
  const std::size_t password_string_length = std::strlen(passwordString);
  const std::size_t ssid_length_max \
    = sizeof((static_cast<EmwCoreIpc::IpcWiFiConnectParams_t *>(nullptr)) ->connectParams.ssid) - 1;
  const std::size_t password_length_max \
    = sizeof((static_cast<EmwCoreIpc::IpcWiFiConnectParams_t *>(nullptr)) ->connectParams.key) - 1;

  DEBUG_API_LOG("\n EmwApiCore::connect()>\n");

  if ((ssid_string_length > ssid_length_max) || (password_string_length > password_length_max)) {
    status = EmwApiBase::eEMW_STATUS_PARAM_ERROR;
  }
  else {
    EmwCoreIpc::IpcWiFiConnectParams_t command;
    EmwCoreIpc::SysCommonResponseParams_t response;
    std::uint16_t response_size = sizeof(response);

    STRING_COPY_TO_ARRAY_CHAR(command.connectParams.ssid, ssidString);
    STRING_COPY_TO_ARRAY_CHAR(command.connectParams.key, passwordString);
    command.connectParams.keyLength = static_cast<std::int32_t>(password_string_length);

    if (attributes.bssid[0] != 0U) {
      command.connectParams.useAttribute = 1U;
      static_cast<void>(std::memcpy(&command.connectParams.attr.bssid, &attributes.bssid,
                                    sizeof(command.connectParams.attr.bssid)));
      command.connectParams.attr.channel = attributes.channel;
      command.connectParams.attr.security = attributes.security;
    }

    if (ipAttributes.ipAddressLocal[0] != '\0') {
      command.connectParams.useIp = 1U;
      STRING_COPY_TO_ARRAY_CHAR(command.connectParams.ip.ipAddressLocal, ipAttributes.ipAddressLocal);
      STRING_COPY_TO_ARRAY_CHAR(command.connectParams.ip.networkMask, ipAttributes.networkMask);
      STRING_COPY_TO_ARRAY_CHAR(command.connectParams.ip.gatewayAddress, ipAttributes.gatewayAddress);
      STRING_COPY_TO_ARRAY_CHAR(command.connectParams.ip.dnsAddress, ipAttributes.dnsAddress);
    }

    if (this->::EmwCoreIpc::request(BYTES_REF_CAST(&command), sizeof(command),
                                    BYTES_REF_CAST(&response), response_size,
                                    EmwCoreIpc::EMW_CMD_TIMEOUT) == EmwCoreIpc::eSUCCESS) {
      if (response.status == 0) {
        status = EmwApiBase::eEMW_STATUS_OK;
      }
    }
    DEBUG_API_LOG(" EmwApiCore::connect()< %" PRIi32 "\n\n",
                  static_cast<std::int32_t>(response.status))
  }
  return status;
}

EmwApiBase::Status EmwApiCore::connectAdvance(const char (&ssidString)[33], const char (&passwordString)[65],
    const EmwApiBase::ConnectAttributes_t &attributes,
    const EmwApiBase::IpAttributes_t &ipAttributes) noexcept
{
  EmwApiBase::Status status = EmwApiBase::eEMW_STATUS_ERROR;
  const std::size_t ssid_string_length = std::strlen(ssidString);
  const std::size_t password_string_length = std::strlen(passwordString);
  const std::size_t ssid_length_max \
    = sizeof((static_cast<EmwCoreIpc::IpcWiFiConnectParams_t *>(nullptr)) ->connectParams.ssid) - 1;
  const std::size_t password_length_max \
    = sizeof((static_cast<EmwCoreIpc::IpcWiFiConnectParams_t *>(nullptr)) ->connectParams.key) - 1;

  DEBUG_API_LOG("\n EmwApiCore::connectAdvance()>\n")

  if ((ssid_string_length > ssid_length_max) || (password_string_length > password_length_max)) {
    status = EmwApiBase::eEMW_STATUS_PARAM_ERROR;
  }
  else {
    EmwCoreIpc::IpcWiFiConnectParams_t command;
    EmwCoreIpc::SysCommonResponseParams_t response;
    std::uint16_t response_size = sizeof(response);

    STRING_COPY_TO_ARRAY_CHAR(command.connectParams.ssid, ssidString);
    STRING_COPY_TO_ARRAY_CHAR(command.connectParams.key, passwordString);
    command.connectParams.keyLength = static_cast<std::int32_t>(password_string_length);

    if (attributes.bssid[0] != 0U) {
      command.connectParams.useAttribute = 1U;
      static_cast<void>(memcpy(&command.connectParams.attr.bssid, &attributes.bssid,
                               sizeof(command.connectParams.attr.bssid)));
      command.connectParams.attr.channel = attributes.channel;
      command.connectParams.attr.security = attributes.security;
    }
    if (ipAttributes.ipAddressLocal[0] != '\0') {
      command.connectParams.useIp = 1U;
      command.connectParams.ip = ipAttributes;
    }
    if (this->::EmwCoreIpc::request(BYTES_REF_CAST(&command), sizeof(command),
                                    BYTES_REF_CAST(&response), response_size,
                                    EmwCoreIpc::EMW_CMD_TIMEOUT) == EmwCoreIpc::eSUCCESS) {
      if (response.status == 0) {
        status = EmwApiBase::eEMW_STATUS_OK;
      }
    }
    DEBUG_API_LOG(" EmwApiCore::connectAdvance()< %" PRIi32 "\n\n",
                  static_cast<std::int32_t>(response.status))
  }
  return status;
}

EmwApiBase::Status EmwApiCore::connectEAP(const char (&ssidString)[33], const char (&identityString)[33],
    const char (&passwordString)[65], const EmwApiBase::EapAttributes_t &eapAttributes,
    const EmwApiBase::IpAttributes_t &ipAttributes) noexcept
{
  EmwApiBase::Status status = EmwApiBase::eEMW_STATUS_ERROR;
  const std::size_t ssid_string_length = std::strlen(ssidString);
  const std::size_t identity_string_length = std::strlen(identityString);
  const std::size_t password_string_length = std::strlen(passwordString);
  const std::size_t ssid_length_max \
    = sizeof((static_cast<EmwCoreIpc::WiFiEapConnectParams_t *>(nullptr)) ->ssid) - 1;
  const std::size_t identity_length_max \
    = sizeof((static_cast<EmwCoreIpc::WiFiEapConnectParams_t *>(nullptr)) ->identity) - 1;
  const std::size_t password_length_max \
    = sizeof((static_cast<EmwCoreIpc::WiFiEapConnectParams_t *>(nullptr)) ->password) - 1;

  DEBUG_API_LOG("\n EmwApiCore::connectEAP()>\n")

  if ((ssid_string_length > ssid_length_max) || (identity_string_length > identity_length_max) \
      || (password_string_length > password_length_max)) {
    status = EmwApiBase::eEMW_STATUS_PARAM_ERROR;
  }
  else {
    EmwCoreIpc::IpcWiFiEapConnectParams_t command;

    status = EmwApiBase::eEMW_STATUS_OK;
    STRING_COPY_TO_ARRAY_CHAR(command.eapConnectParams.ssid, ssidString);
    STRING_COPY_TO_ARRAY_CHAR(command.eapConnectParams.identity, identityString);
    STRING_COPY_TO_ARRAY_CHAR(command.eapConnectParams.password, passwordString);

    if (eapAttributes.eapType != 0U) {
      if ((eapAttributes.eapType != EmwApiBase::eEAP_TYPE_TLS) \
          && (eapAttributes.eapType != EmwApiBase::eEAP_TYPE_TTLS) \
          && (eapAttributes.eapType != EmwApiBase::eEAP_TYPE_PEAP)) {
        status = EmwApiBase::eEMW_STATUS_PARAM_ERROR;
      }
      else {
        command.eapConnectParams.attr.eapType = eapAttributes.eapType;
        if (eapAttributes.rootCaPtr != nullptr) {
          status = this->setEapCert(EmwCoreIpc::EAP_ROOTCA,
                                    eapAttributes.rootCaPtr, std::strlen(eapAttributes.rootCaPtr));

          if (status == EmwApiBase::eEMW_STATUS_OK) {
            command.eapConnectParams.attrUsed = 1U;
          }
        }
        if ((status == EmwApiBase::eEMW_STATUS_OK) && (eapAttributes.clientCertificatePtr != nullptr)) {
          status = this->setEapCert(EmwCoreIpc::EAP_CLIENT_CERT,
                                    eapAttributes.clientCertificatePtr,
                                    std::strlen(eapAttributes.clientCertificatePtr));

          if (status == EmwApiBase::eEMW_STATUS_OK) {
            command.eapConnectParams.attrUsed = 1U;
          }
        }
        if ((status == EmwApiBase::eEMW_STATUS_OK) && (eapAttributes.clientKeyPtr != nullptr)) {
          status = this->setEapCert(EmwCoreIpc::EAP_CLIENT_KEY,
                                    eapAttributes.clientKeyPtr, std::strlen(eapAttributes.clientKeyPtr));

          if (status == EmwApiBase::eEMW_STATUS_OK) {
            command.eapConnectParams.attrUsed = 1U;
          }
        }
      }
    }
    else {
      command.eapConnectParams.attr.eapType = EmwApiBase::eEAP_TYPE_PEAP;
    }
    if (status == EmwApiBase::eEMW_STATUS_OK) {
      EmwCoreIpc::SysCommonResponseParams_t response;
      std::uint16_t response_size = sizeof(response);

      if (ipAttributes.ipAddressLocal[0] != '\0') {
        command.eapConnectParams.ip = ipAttributes;
        command.eapConnectParams.ipUsed = 1U;
      }
      status = EmwApiBase::eEMW_STATUS_ERROR;
      if (this->::EmwCoreIpc::request(BYTES_REF_CAST(&command), sizeof(command),
                                      BYTES_REF_CAST(&response), response_size,
                                      EmwCoreIpc::EMW_CMD_TIMEOUT) == EmwCoreIpc::eSUCCESS) {
        if (response.status == 0) {
          status = EmwApiBase::eEMW_STATUS_OK;
        }
      }
      DEBUG_API_LOG(" EmwApiCore::connectEAP()< %" PRIi32 "\n\n",
                    static_cast<std::int32_t>(response.status))
    }
  }
  return status;
}

EmwApiBase::Status EmwApiCore::connectWPS(void) noexcept
{
  EmwApiBase::Status status = EmwApiBase::eEMW_STATUS_ERROR;
  EmwCoreIpc::IpcNoParams_t command(EmwCoreIpc::eWIFI_WPS_CONNECT_CMD);
  EmwCoreIpc::SysCommonResponseParams_t response;
  std::uint16_t response_size = sizeof(response);

  DEBUG_API_LOG("\n EmwApiCore::connectWPS()>\n")

  if (this->::EmwCoreIpc::request(BYTES_REF_CAST(&command), sizeof(command),
                                  BYTES_REF_CAST(&response), response_size,
                                  15000U) == EmwCoreIpc::eSUCCESS) {
    if (response.status == 0) {
      status = EmwApiBase::eEMW_STATUS_OK;
    }
  }
  DEBUG_API_LOG(" EmwApiCore::connectWPS()< %" PRIi32 "\n\n",
                static_cast<std::int32_t>(response.status))
  return status;
}

EmwApiBase::Status EmwApiCore::disconnect(void) noexcept
{
  EmwApiBase::Status status = EmwApiBase::eEMW_STATUS_ERROR;
  EmwCoreIpc::IpcNoParams_t command(EmwCoreIpc::eWIFI_DISCONNECT_CMD);
  EmwCoreIpc::SysCommonResponseParams_t response;
  std::uint16_t response_size = sizeof(response.status);

  DEBUG_API_LOG("\n EmwApiCore::disconnect()>\n")

  if (this->::EmwCoreIpc::request(BYTES_REF_CAST(&command), sizeof(command),
                                  BYTES_REF_CAST(&response), response_size,
                                  15000U) == EmwCoreIpc::eSUCCESS) {
    if (response.status == 0) {
      status = EmwApiBase::eEMW_STATUS_OK;
    }
  }
  DEBUG_API_LOG(" EmwApiCore::disconnect()< %" PRIi32 "\n\n",
                static_cast<std::int32_t>(response.status))

  return status;
}

EmwApiBase::Status EmwApiCore::getIPAddress(std::uint8_t (&ipAddressBytes)[4],
    EmwApiBase::EmwInterface interface) noexcept
{
  EmwApiBase::Status status = EmwApiBase::eEMW_STATUS_ERROR;
  EmwCoreIpc::WiFiGetIpResponseParams_t response;
  std::uint16_t response_size = sizeof(response);
  EmwCoreIpc::IpcInterfaceParams_t command(ToIpcInterface(interface));

  DEBUG_API_LOG("\n EmwApiCore::getIPAddress()>\n");

  if (this->::EmwCoreIpc::request(BYTES_REF_CAST(&command), sizeof(command),
                                  BYTES_REF_CAST(&response), response_size,
                                  EmwApiCore::GET_IP_ADDRESS_TIMEOUT) == EmwCoreIpc::eSUCCESS) {
    if (response.status == 0) {
      {
        EmwAddress::IpAddr_t ip;
        EmwAddress::AsciiToNetwork(&response.ip.ipAddressLocal[0], ip);
        static_cast<void>(std::memcpy(&this->stationSettings.ipAddress[0], &ip.addr,
                                      sizeof(this->stationSettings.ipAddress)));
      }
      {
        EmwAddress::IpAddr_t netmask;
        EmwAddress::AsciiToNetwork(&response.ip.networkMask[0], netmask);
        static_cast<void>(std::memcpy(&this->stationSettings.ipMask[0], &netmask.addr,
                                      sizeof(this->stationSettings.ipMask)));
      }
      {
        EmwAddress::IpAddr_t gw;
        EmwAddress::AsciiToNetwork(&response.ip.gatewayAddress[0], gw);
        static_cast<void>(std::memcpy(&this->stationSettings.gatewayAddress[0], &gw.addr,
                                      sizeof(this->stationSettings.gatewayAddress)));
      }
      {
        EmwAddress::IpAddr_t dns;
        EmwAddress::AsciiToNetwork(&response.ip.dnsAddress[0], dns);
        static_cast<void>(std::memcpy(&this->stationSettings.dns1[0], &dns.addr,
                                      sizeof(this->stationSettings.dns1)));
      }
      static_cast<void>(std::memcpy(ipAddressBytes, this->stationSettings.ipAddress,
                                    sizeof(this->stationSettings.ipAddress)));
      status = EmwApiBase::eEMW_STATUS_OK;
    }
  }
  DEBUG_API_LOG(" EmwApiCore::getIPAddress< %" PRIi32 "\n\n",
                static_cast<std::int32_t>(response.status))
  return status;
}

EmwApiBase::Status EmwApiCore::getIP6Address(std::uint8_t (&ip6AddressBytes)[16], std::uint8_t addressSlot,
    EmwApiBase::EmwInterface interface) noexcept
{
  EmwApiBase::Status status = EmwApiBase::eEMW_STATUS_ERROR;

  DEBUG_API_LOG("\n EmwApiCore::getIP6Address()>\n")

  if (addressSlot < 3U) {
    EmwCoreIpc::IpcWiFiGetIp6AddrParams_t command(addressSlot, ToIpcInterface(interface));
    EmwCoreIpc::WiFiGetIp6AddrResponseParams_t response;
    std::uint16_t response_size = sizeof(response);

    if (this->EmwCoreIpc::request(BYTES_REF_CAST(&command), sizeof(command),
                                  BYTES_REF_CAST(&response), response_size,
                                  EmwApiCore::GET_IP_ADDRESS_TIMEOUT) == EmwCoreIpc::eSUCCESS) {
      if (response.status == 0) {
        static_cast<void>(std::memcpy(this->stationSettings.ipv6Address[addressSlot], response.ip6,
                                      sizeof(this->stationSettings.ipv6Address[addressSlot]))); /* size of an
                                        array of 16 bytes. */
        static_cast<void>(std::memcpy(ip6AddressBytes, response.ip6, sizeof(response.ip6)));
        status = EmwApiBase::eEMW_STATUS_OK;
      }
    }
    DEBUG_API_LOG(" EmwApiCore::getIP6Address()< %" PRIi32 "\n\n",
                  static_cast<std::int32_t>(response.status))
  }
  return status;
}

int32_t EmwApiCore::getIP6AddressState(std::uint8_t addressSlot, EmwApiBase::EmwInterface interface) noexcept
{
  std::int32_t state = -1;
  EmwCoreIpc::IpcAddressSlotInterfaceParams_t command;
  EmwCoreIpc::WiFiGetIp6StateResponseParams_t response;
  std::uint16_t response_size = sizeof(response);

  DEBUG_API_LOG("\n EmwApiCore::getIP6AddressState()>\n")

  command.addressSlotInterfaceNum.addressSlot = addressSlot;
  command.addressSlotInterfaceNum.interfaceNum = ToIpcInterface(interface);

  if (this->::EmwCoreIpc::request(BYTES_REF_CAST(&command), sizeof(command),
                                  BYTES_REF_CAST(&response), response_size,
                                  EmwCoreIpc::EMW_CMD_TIMEOUT) == EmwCoreIpc::eSUCCESS) {
    state = static_cast<std::int32_t>(response.state);
  }
  DEBUG_API_LOG(" EmwApiCore::getIP6AddressState()< %" PRIi32 "\n\n", state)
  return state;
}

EmwApiBase::Status EmwApiCore::getStationMacAddress(EmwApiCore::MacAddress_t &mac) const noexcept
{
  EmwApiBase::Status status = EmwApiBase::eEMW_STATUS_ERROR;

  DEBUG_API_LOG("\n EmwApiCore::getStationMacAddress()>\n")

  if (EmwApiCore::Interfaces > 0U) {
    static_cast<void>(std::memcpy(mac.bytes, &this->systemInformations.mac48bitsStation[0],
                                  sizeof(mac.bytes)));
    status = EmwApiBase::eEMW_STATUS_OK;
  }
  DEBUG_API_LOG(" EmwApiCore::getStationMacAddress()< %" PRIi32 "\n\n", static_cast<std::int32_t>(status))
  return status;
}

EmwApiBase::Status EmwApiCore::getSoftApMacAddress(EmwApiCore::MacAddress_t &mac) noexcept
{
  EmwApiBase::Status status = EmwApiBase::eEMW_STATUS_ERROR;
  EmwCoreIpc::IpcNoParams_t command(EmwCoreIpc::eWIFI_GET_SOFT_MAC_CMD);
  std::uint16_t response_size = sizeof(mac.bytes);

  DEBUG_API_LOG("\nEmwApiCore::getSoftApMacAddress()>\n")

  if (this->::EmwCoreIpc::request(BYTES_REF_CAST(&command), sizeof(command),
                                  BYTES_REF_CAST(&this->systemInformations.mac48bitsSoftAp[0]),
                                  response_size,
                                  EMW_CMD_TIMEOUT) == EmwCoreIpc::eSUCCESS) {
    static_cast<void>(std::memcpy(mac.bytes, &this->systemInformations.mac48bitsSoftAp[0],
                                  sizeof(mac.bytes)));
    status = EmwApiBase::eEMW_STATUS_OK;
  }
  DEBUG_API_LOG("EmwApiCore::getSoftApMacAddress()< %" PRIi32 "\n\n", static_cast<std::int32_t>(status))
  return status;
}

EmwApiBase::Status EmwApiCore::getVersion(char (&version)[25], const std::uint32_t versionSize) noexcept
{
  EmwApiBase::Status status = EmwApiBase::eEMW_STATUS_ERROR;

  if ((versionSize > 0U) && (versionSize <= 25U)) {
    EmwCoreIpc::IpcNoParams_t command(EmwCoreIpc::eSYS_VERSION_CMD);
    std::uint8_t firmware_revision[24];
    std::uint16_t response_size = sizeof(firmware_revision);

    VOID_MEMSET_ARRAY(firmware_revision, 0);
    if (this->::EmwCoreIpc::request(BYTES_REF_CAST(&command), sizeof(command),
                                    BYTES_REF_CAST(&firmware_revision[0]), response_size,
                                    EmwCoreIpc::EMW_CMD_TIMEOUT) == EmwCoreIpc::eSUCCESS) {
      const std::size_t copy_size = (versionSize < sizeof(firmware_revision))
                                    ? versionSize : sizeof(firmware_revision);
      static_cast<void>(std::memcpy(version, &firmware_revision[0], copy_size));
      version[versionSize - 1U] = '\0';
      status = EmwApiBase::eEMW_STATUS_OK;
    }
  }
  return status;
}

int8_t EmwApiCore::getScanResults(std::uint8_t (&results)[480], std::uint8_t number) const noexcept
{
  const std::uint8_t max_count \
    = sizeof(this->lastScanResults.accessPoints) / sizeof(this->lastScanResults.accessPoints[0]);
  const std::uint8_t requested_count \
    = (this->lastScanResults.count < number) ? this->lastScanResults.count : number;
  const std::uint8_t copy_number = (requested_count < max_count) ? requested_count : max_count;

  if (copy_number != 0U) {
    static_cast<void>(std::memcpy(results, this->lastScanResults.accessPoints,
                                  copy_number * sizeof(this->lastScanResults.accessPoints[0])));
  }
  DEBUG_API_LOG(" EmwApiCore::getScanResults()< %" PRIi32 "\n\n", static_cast<std::int32_t>(copy_number))
  return static_cast<std::int8_t>(copy_number);
}

EmwApiBase::Status EmwApiCore::initialize(void) noexcept
{
  EmwApiBase::Status status = EmwApiBase::eEMW_STATUS_ERROR;

  DEBUG_API_LOG("\n EmwApiCore::initialize()>\n")

  {
    EmwRtalScopedLock lock(DeviceAvailableLock);

    if (EmwApiCore::Interfaces == 0U) {
      this->::EmwCoreIpc::construct();

#if defined(EMW_WITH_RTOS)
      {
        static const char receive_thread_name[] = {"EMW-ReceiveThread"};
        const EmwRtalInterface::Status os_status = EmwRtalInterface::CreateThread(EmwApiCore::ReceiveThread,
          receive_thread_name,
          EmwApiCore::ReceiveThreadFunction, static_cast<EmwRtalInterface::ThreadFunctionArgument_t>(this),
          EMW_RECEIVED_THREAD_STACK_SIZE, EMW_RECEIVED_THREAD_PRIORITY);
        EmwRtalInterface::AssertAlways(os_status == EmwRtalInterface::eOK);
      }
      EmwRtalInterface::DelayTicks(1U);
#endif /* EMW_WITH_RTOS */
      EmwApiCore::Interfaces = 1U;
    }
    else {
      EmwApiCore::Interfaces = EmwApiCore::Interfaces + 1;
      status = EmwApiBase::eEMW_STATUS_OK;
    }
  }
  {
    EmwCoreIpc::IpcNoParams_t command(EmwCoreIpc::eSYS_VERSION_CMD);
    std::uint16_t response_size = sizeof(this->systemInformations.firmwareRevision);

    if (this->::EmwCoreIpc::request(BYTES_REF_CAST(&command), sizeof(command),
                                    BYTES_REF_CAST(&this->systemInformations.firmwareRevision[0]),
                                    response_size,
                                    EmwCoreIpc::EMW_CMD_TIMEOUT) == EmwCoreIpc::eSUCCESS) {
      {
        const char firmware_revision_required_string[] = "V2.3.4";
        const bool out_of_date = (std::strncmp(firmware_revision_required_string,
                                               static_cast<const char
                                               *>(this->systemInformations.firmwareRevision),
                                               sizeof(firmware_revision_required_string)) > 0);
        if (out_of_date) {
          DRIVER_ERROR_VERBOSE("ERROR: The Wi-Fi firmware is out of date\n")
        }
        EmwRtalInterface::AssertAlways(!out_of_date);
      }
    }
    else {
      this->unInitialize();
    }
  }
  {
    EmwCoreIpc::IpcNoParams_t command(EmwCoreIpc::eWIFI_GET_MAC_CMD);
    std::uint16_t response_size = sizeof(this->systemInformations.mac48bitsStation);

    if (this->::EmwCoreIpc::request(BYTES_REF_CAST(&command), sizeof(command),
                                    BYTES_REF_CAST(&this->systemInformations.mac48bitsStation[0]),
                                    response_size,
                                    EmwCoreIpc::EMW_CMD_TIMEOUT) == EmwCoreIpc::eSUCCESS) {
      status = EmwApiBase::eEMW_STATUS_OK;
    }
    else {
      this->unInitialize();
    }
  }
  DEBUG_API_LOG(" EmwApiCore::initialize()< %" PRIi32 "\n\n", static_cast<std::int32_t>(status))
  return status;
}

std::int8_t EmwApiCore::isConnected(void) noexcept
{
  std::int8_t state = 0;
  EmwCoreIpc::IpcNoParams_t command(EmwCoreIpc::eWIFI_GET_LINKINFO_CMD);
  EmwCoreIpc::WiFiGetLinkInfoResponseParams_t response;
  std::uint16_t response_size = sizeof(response);

  DEBUG_API_LOG("\n EmwApiCore::isConnected()>\n")

  if (this->::EmwCoreIpc::request(BYTES_REF_CAST(&command), sizeof(command),
                                  BYTES_REF_CAST(&response), response_size,
                                  EmwCoreIpc::EMW_CMD_TIMEOUT) == EmwCoreIpc::eSUCCESS) {
    if (response.status == 0) {
      this->stationSettings.isConnected = static_cast<std::int8_t>(response.info.isConnected);
      if (this->stationSettings.isConnected > 0) {
        state = 1;
      }
    }
  }
  DEBUG_API_LOG(" EmwApiCore::isConnected()< %" PRIi32 "\n\n",
                static_cast<std::int32_t>(response.status))
  return state;
}

EmwApiBase::Status
EmwApiCore::registerStatusCallback(const EmwApiBase::WiFiStatusCallback_t statusCallbackFunctionPtr,
                                   void *argPtr, EmwApiBase::EmwInterface interface) noexcept
{
  EmwApiBase::Status status = EmwApiBase::eEMW_STATUS_ERROR;

  DEBUG_API_LOG("\n EmwApiCore::registerStatusCallback()>\n")

  if (EmwApiCore::Interfaces > 0U) {
    const std::uint8_t interface_index = (EmwApiBase::eSTATION == interface) \
                                         ? static_cast<std::uint8_t>(EmwApiBase::eWIFI_INTERFACE_STATION_IDX) \
                                         : static_cast<std::uint8_t>(EmwApiBase::eWIFI_INTERFACE_SOFTAP_IDX);

    this->callbacks.wiFiStatusCallbacks[interface_index] = statusCallbackFunctionPtr;
    this->callbacks.wiFiStatusCallbackArgPtrs[interface_index] = argPtr;
    status = EmwApiBase::eEMW_STATUS_OK;
  }
  DEBUG_API_LOG(" EmwApiCore::registerStatusCallback()< %" PRIi32 "\n\n", static_cast<std::int32_t>(status))
  return status;
}

EmwApiBase::Status EmwApiCore::resetHardware(void) noexcept
{
  EmwApiBase::Status status = EmwApiBase::eEMW_STATUS_OK;

  EmwRtalInterface::Lock();

  DEBUG_API_LOG("\n[%6" PRIu32 "] EmwApiCore::resetHardware()>\n", HAL_GetTick())

  if (EmwApiCore::Interfaces == 0U) {
    this->::EmwCoreIpc::resetIo();
  }
  {
    static bool done_once = false;

    if (!done_once) {
      static const char device_available_lock_name[] = {"EMW-DeviceAvailableLock"};
      const EmwRtalInterface::Status os_status \
        = EmwRtalInterface::CreateMutex(DeviceAvailableLock, device_available_lock_name);
      EmwRtalInterface::AssertAlways(os_status == EmwRtalInterface::eOK);
      done_once = true;
    }
  }
  DEBUG_API_LOG("[%6" PRIu32 "] EmwApiCore::resetHardware()< %" PRIi32 "\n\n", HAL_GetTick(),
                static_cast<std::int32_t>(status))
  EmwRtalInterface::UnLock();
  return status;
}

EmwApiBase::Status EmwApiCore::resetModule(void) noexcept
{
  EmwApiBase::Status status = EmwApiBase::eEMW_STATUS_ERROR;
  EmwCoreIpc::IpcNoParams_t command(EmwCoreIpc::eSYS_REBOOT_CMD);
  EmwCoreIpc::SysCommonResponseParams_t response;
  std::uint16_t response_size = sizeof(response);

  DEBUG_API_LOG("\n[%" PRIu32 "] EmwApiCore::resetModule()>\n", HAL_GetTick())

  if (this->::EmwCoreIpc::request(BYTES_REF_CAST(&command), sizeof(command),
                                  BYTES_REF_CAST(&response), response_size,
                                  EmwCoreIpc::EMW_CMD_TIMEOUT) == EmwCoreIpc::eSUCCESS) {
    status = EmwApiBase::eEMW_STATUS_OK;
  }
  DEBUG_API_LOG(" EmwApiCore::resetModule()< %" PRIi32 "\n\n", static_cast<std::int32_t>(status))
  return status;
}

EmwApiBase::Status EmwApiCore::resetToFactoryDefault(void) noexcept
{
  EmwApiBase::Status status = EmwApiBase::eEMW_STATUS_ERROR;
  EmwCoreIpc::IpcNoParams_t command(EmwCoreIpc::eSYS_RESET_CMD);
  EmwCoreIpc::SysCommonResponseParams_t response;
  std::uint16_t response_size = sizeof(response);

  if (this->::EmwCoreIpc::request(BYTES_REF_CAST(&command), sizeof(command),
                                  BYTES_REF_CAST(&response), response_size,
                                  EmwCoreIpc::EMW_CMD_TIMEOUT) == EmwCoreIpc::eSUCCESS) {
    status = EmwApiBase::eEMW_STATUS_OK;
  }
  DEBUG_API_LOG(" EmwApiCore::resetToFactoryDefault()< %" PRIi32 "\n\n", static_cast<std::int32_t>(status))
  return status;
}

EmwApiBase::Status EmwApiCore::scan(const EmwApiBase::ScanMode scanMode,
                                    const char(&ssidString)[33],
                                    const std::int32_t ssidStringLength) noexcept
{
  EmwApiBase::Status status = EmwApiBase::eEMW_STATUS_ERROR;

  DEBUG_API_LOG("\n[%" PRIu32 "] EmwApiCore::scan()>\n", HAL_GetTick())

  this->lastScanResults.count = 0U;
  VOID_MEMSET_ARRAY(&this->lastScanResults.accessPoints, 0);
  if (((scanMode == EmwApiBase::eSCAN_ACTIVE) && ((ssidStringLength <= 0) || (ssidStringLength > 32)))) {
    status = EmwApiBase::eEMW_STATUS_PARAM_ERROR;
  }
  else {
    EmwCoreIpc::IpcWiFiScanParams_t command;
    std::uint16_t scan_results_size = sizeof(this->lastScanResults);

    if (scanMode == EmwApiBase::eSCAN_ACTIVE) {
      STRING_COPY_TO_ARRAY_INT8(command.scanParams.ssid, ssidString);
    }
    else {
      STRING_COPY_TO_ARRAY_INT8(command.scanParams.ssid, "");
    }
    if (this->::EmwCoreIpc::request(BYTES_REF_CAST(&command), sizeof(command),
                                    BYTES_REF_CAST(&this->lastScanResults), scan_results_size,
                                    EmwApiCore::SCAN_TIMEOUT_IN_MS) == EmwCoreIpc::eSUCCESS) {
      status = EmwApiBase::eEMW_STATUS_OK;
    }
  }
  DEBUG_API_LOG("[%6" PRIu32 "] EmwApiCore::scan()< %" PRIi32 "\n\n",
                HAL_GetTick(), static_cast<std::int32_t>(status))

  return status;
}

EmwApiBase::Status EmwApiCore::setTimeout(std::uint32_t timeoutInMs) noexcept
{
  EmwApiBase::Status status = EmwApiBase::eEMW_STATUS_ERROR;

  if (EmwApiCore::Interfaces > 0U) {
    this->timeoutInMsForIPC = timeoutInMs;
    status = EmwApiBase::eEMW_STATUS_OK;
  }
  return status;
}

EmwApiBase::Status EmwApiCore::startSoftAp(const EmwApiBase::SoftApSettings_t &accessPointSettings) noexcept
{
  EmwApiBase::Status status = EmwApiBase::eEMW_STATUS_ERROR;
  EmwCoreIpc::IpcWiFiSoftApStartParams_t command;
  EmwCoreIpc::SysCommonResponseParams_t response;
  std::uint16_t response_size = sizeof(response);

  static_cast<void>(std::memcpy(command.softApStartParams.ssid, accessPointSettings.ssidString,
                                sizeof(command.softApStartParams.ssid)));
  static_cast<void>(std::memcpy(command.softApStartParams.key, accessPointSettings.passwordString,
                                sizeof(command.softApStartParams.key)));
  command.softApStartParams.channel = accessPointSettings.channel;
  STRING_COPY_TO_ARRAY_CHAR(command.softApStartParams.ip.ipAddressLocal,
                            accessPointSettings.ip.ipAddressLocal);
  STRING_COPY_TO_ARRAY_CHAR(command.softApStartParams.ip.networkMask,
                            accessPointSettings.ip.networkMask);
  STRING_COPY_TO_ARRAY_CHAR(command.softApStartParams.ip.gatewayAddress,
                            accessPointSettings.ip.gatewayAddress);
  STRING_COPY_TO_ARRAY_CHAR(command.softApStartParams.ip.dnsAddress,
                            accessPointSettings.ip.dnsAddress);

  if (this->::EmwCoreIpc::request(BYTES_REF_CAST(&command), sizeof(command),
                                  BYTES_REF_CAST(&response), response_size,
                                  3000U) == EmwCoreIpc::eSUCCESS) {
    if (response.status == 0) {
      status = EmwApiBase::eEMW_STATUS_OK;
    }
  }
  DEBUG_API_LOG(" EmwApiCore::startSoftAp()< %" PRIi32 "\n\n", static_cast<std::int32_t>(status))
  return status;
}

EmwApiBase::Status EmwApiCore::stopSoftAp(void) noexcept
{
  EmwApiBase::Status status = EmwApiBase::eEMW_STATUS_ERROR;
  EmwCoreIpc::IpcNoParams_t command(EmwCoreIpc::eWIFI_SOFTAP_STOP_CMD);
  EmwCoreIpc::SysCommonResponseParams_t response;
  std::uint16_t response_size = sizeof(response);

  if (this->::EmwCoreIpc::request(BYTES_REF_CAST(&command), sizeof(command),
                                  BYTES_REF_CAST(&response), response_size,
                                  EmwCoreIpc::EMW_CMD_TIMEOUT) == EmwCoreIpc::eSUCCESS) {
    if (response.status == 0) {
      status = EmwApiBase::eEMW_STATUS_OK;
    }
  }
  DEBUG_API_LOG(" EmwApiCore::stopSoftAp()< %" PRIi32 "\n\n", static_cast<std::int32_t>(status))
  return status;
}

EmwApiBase::Status EmwApiCore::stopWPS(void) noexcept
{
  EmwApiBase::Status status = EmwApiBase::eEMW_STATUS_ERROR;
  EmwCoreIpc::IpcNoParams_t command(EmwCoreIpc::eWIFI_WPS_STOP_CMD);
  EmwCoreIpc::SysCommonResponseParams_t response;
  std::uint16_t response_size = sizeof(response);

  if (this->::EmwCoreIpc::request(BYTES_REF_CAST(&command), sizeof(command),
                                  BYTES_REF_CAST(&response), response_size,
                                  EmwCoreIpc::EMW_CMD_TIMEOUT) == EmwCoreIpc::eSUCCESS) {
    if (response.status == 0) {
      status = EmwApiBase::eEMW_STATUS_OK;
    }
  }
  DEBUG_API_LOG(" EmwApiCore::stopWPS()< %" PRIi32 "\n\n", static_cast<std::int32_t>(status))
  return status;
}

EmwApiBase::Status EmwApiCore::unRegisterStatusCallback(EmwApiBase::EmwInterface interface) noexcept
{
  EmwApiBase::Status status = EmwApiBase::eEMW_STATUS_ERROR;

  if (EmwApiCore::Interfaces > 0U) {
    const std::uint8_t interface_index = (interface == EmwApiBase::eSTATION) \
                                         ? static_cast<std::uint8_t>(EmwApiBase::eWIFI_INTERFACE_STATION_IDX) \
                                         : static_cast<std::uint8_t>(EmwApiBase::eWIFI_INTERFACE_SOFTAP_IDX);
    this->callbacks.wiFiStatusCallbacks[interface_index] = nullptr;
    this->callbacks.wiFiStatusCallbackArgPtrs[interface_index] = nullptr;
    status = EmwApiBase::eEMW_STATUS_OK;
  }
  DEBUG_API_LOG(" EmwApiCore::unRegisterStatusCallback()< %" PRIi32 "\n\n", static_cast<std::int32_t>(status))
  return status;
}

EmwApiBase::Status EmwApiCore::setEapCert(const std::uint8_t certificateType,
    const char *const certificateStringPtr, const std::uint32_t length) noexcept
{
  EmwApiBase::Status status = EmwApiBase::eEMW_STATUS_ERROR;

  if ((certificateStringPtr != nullptr) && (length > 0U)
      && (certificateType >= EmwCoreIpc::EAP_ROOTCA)
      && (certificateType < EmwCoreIpc::EAP_CERT_TYPE_MAX)) {
    const std::size_t command_base_size = sizeof(EmwCoreIpc::IpcWiFiEapSetCertParams_t) - 1U;

    if (length < (2500U - command_base_size)) {
      const std::uint16_t command_size \
        = static_cast<std::uint16_t>(command_base_size + length);
      const std::unique_ptr<EmwCoreIpc::IpcWiFiEapSetCertParams_t, decltype(&EmwRtalInterface::Free)> \
      command_ptr(static_cast<EmwCoreIpc::IpcWiFiEapSetCertParams_t *> \
                  (EmwRtalInterface::Malloc(command_size)), &EmwRtalInterface::Free);

      if (command_ptr != nullptr) {
        const EmwCoreIpc::CmdParams_s ipc_params(EmwCoreIpc::eWIFI_EAP_SET_CERT_CMD);
        EmwCoreIpc::SysCommonResponseParams_t response;
        uint16_t response_size = sizeof(response);

        command_ptr->ipcParams = ipc_params;
        command_ptr->eapSetCertParams.type = certificateType;
        command_ptr->eapSetCertParams.length = static_cast<std::uint16_t>(length);
        static_cast<void>(std::memcpy(command_ptr->eapSetCertParams.cert, certificateStringPtr, length));

        if (this->::EmwCoreIpc::request(BYTES_REF_CAST(command_ptr.get()), command_size,
                                        BYTES_REF_CAST(&response), response_size,
                                        EmwCoreIpc::EMW_CMD_TIMEOUT) == EmwCoreIpc::eSUCCESS) {
          if (response.status == 0) {
            status = EmwApiBase::eEMW_STATUS_OK;
          }
        }
      }
    }
  }
  DEBUG_API_LOG(" EmwApiCore::setEapCert()< %" PRIi32 "\n\n", static_cast<std::int32_t>(status))
  return status;
}

std::int32_t EmwApiCore::stationPowerSave(std::int32_t onOff) noexcept
{
  std::int32_t status = -1;
  EmwCoreIpc::IpcNoParams_t command(EmwCoreIpc::eWIFI_PS_OFF_CMD);
  EmwCoreIpc::SysCommonResponseParams_t response;
  std::uint16_t response_size = sizeof(response);

  if (onOff != 0) {
    const EmwCoreIpc::CmdParams_s ipc_params(EmwCoreIpc::eWIFI_PS_ON_CMD);
    command.ipcParams = ipc_params;
  }
  if (this->::EmwCoreIpc::request(BYTES_REF_CAST(&command), sizeof(command),
                                  BYTES_REF_CAST(&response), response_size,
                                  EmwCoreIpc::EMW_CMD_TIMEOUT) == EmwCoreIpc::eSUCCESS) {
    if (response.status == 0) {
      status = 0;
    }
  }
  DEBUG_API_LOG(" EmwApiCore::stationPowerSave()< %" PRIi32 "\n\n", static_cast<std::int32_t>(status))
  return status;
}

EmwApiBase::Status EmwApiCore::testIpcEcho(std::uint8_t (&dataIn)[], std::uint16_t dataInLength,
    std::uint8_t (&dataOut)[], std::uint16_t &dataOutLength) noexcept
{
  EmwApiBase::Status status;

  if (this->::EmwCoreIpc::testEcho(dataIn, dataInLength, dataOut, dataOutLength) == EmwCoreIpc::eSUCCESS) {
    status = EmwApiBase::eEMW_STATUS_OK;
  }
  else {
    status = EmwApiBase::eEMW_STATUS_ERROR;
  }
  return status;
}

void EmwApiCore::unInitialize(void) noexcept
{
  EmwRtalScopedLock lock(DeviceAvailableLock);

  DEBUG_API_LOG("\n EmwApiCore::unInitialize()>\n")

  if (EmwApiCore::Interfaces == 1U) {
    EmwApiCore::Interfaces = 0U;
#if defined(EMW_WITH_RTOS)
    EmwApiCore::ReceiveThreadQuitFlag = true;
    while (EmwApiCore::ReceiveThreadQuitFlag) {
      EmwRtalInterface::Delay(50U);
    }
    EmwRtalInterface::TerminateThread(EmwApiCore::ReceiveThread);
#endif /* EMW_WITH_RTOS */
    this->EmwCoreIpc::destruct();
  }
  else {
    if (EmwApiCore::Interfaces > 0U) {
      EmwApiCore::Interfaces = EmwApiCore::Interfaces - 1;
    }
  }
  DEBUG_API_LOG(" EmwApiCore::unInitialize()<\n\n")
  EMW_STATS_LOG()
}

#if defined(EMW_WITH_RTOS)
volatile bool EmwApiCore::ReceiveThreadQuitFlag;
EmwRtalInterface::Thread_t EmwApiCore::ReceiveThread;

void EmwApiCore::ReceiveThreadFunction(EmwRtalInterface::ThreadFunctionArgument_t argument) noexcept
{
  EmwApiCore *const THIS = reinterpret_cast<EmwApiCore *>(const_cast<void*>(argument));

#if defined(EMW_API_DEBUG)
  std::setbuf(stdout, nullptr);
#endif /* EMW_API_DEBUG */
  DEBUG_API_LOG("\n[%" PRIu32 "] EmwApiCore::ReceiveThreadFunction(%p)>\n", HAL_GetTick(),
                static_cast<const void *>(argument))

  EmwApiCore::ReceiveThreadQuitFlag = false;
  while (!EmwApiCore::ReceiveThreadQuitFlag) {
    EmwCoreIpc::Poll(static_cast<::EmwCoreIpc*>(THIS), nullptr, 500U);
  }
  EmwApiCore::ReceiveThreadQuitFlag = false;
  EmwRtalInterface::ExitThread();
}
#endif /* EMW_WITH_RTOS */

void EmwApiCore::processEvent(EmwNetworkStack::Buffer_t *const networkBufferPtr,
                              const std::uint16_t apiId) noexcept
{
  if (networkBufferPtr == nullptr) {
    DRIVER_ERROR_VERBOSE("IPC event without buffer!\n")
    return;
  }

  std::uint32_t buffer_payload_size = 0U;
  std::uint8_t *const buffer_payload_ptr \
    = EmwNetworkStack::GetBufferPayload(networkBufferPtr, buffer_payload_size);
  const std::size_t ipc_header_size = sizeof(EmwCoreIpc::CmdParams_t);

#if defined(EMW_NETWORK_BYPASS_MODE)
  if (apiId == EmwCoreIpc::eWIFI_BYPASS_INPUT_EVENT) {
    if ((buffer_payload_ptr == nullptr)
        || (buffer_payload_size < (ipc_header_size + sizeof(EmwCoreIpc::WiFiBypassInParams_t)))) {
      DRIVER_ERROR_VERBOSE("IPC bypass event payload too short!\n")
      EmwNetworkStack::FreeBuffer(networkBufferPtr);
      return;
    }

    const EmwCoreIpc::WiFiBypassInParams_t *const parameters_ptr \
      = reinterpret_cast<const EmwCoreIpc::WiFiBypassInParams_t *>(buffer_payload_ptr + ipc_header_size);
    const std::size_t available_data_size \
      = buffer_payload_size - ipc_header_size - sizeof(EmwCoreIpc::WiFiBypassInParams_t);
    if (parameters_ptr->totalLength > available_data_size) {
      DRIVER_ERROR_VERBOSE("IPC bypass event length invalid!\n")
      EmwNetworkStack::FreeBuffer(networkBufferPtr);
      return;
    }
  }
#endif /* EMW_NETWORK_BYPASS_MODE */

  if (buffer_payload_ptr == nullptr || buffer_payload_size < ipc_header_size) {
    DRIVER_ERROR_VERBOSE("IPC event header too short!\n")
    EmwNetworkStack::FreeBuffer(networkBufferPtr);
    return;
  }

  if (((apiId == EmwCoreIpc::eWIFI_STATUS_EVENT)
       && (buffer_payload_size - ipc_header_size < sizeof(EmwApiBase::WiFiStatus_t)))
      || ((apiId == EmwCoreIpc::eSYS_FOTA_STATUS_EVENT)
          && (buffer_payload_size - ipc_header_size < sizeof(EmwApiBase::FotaStatus)))) {
    DRIVER_ERROR_VERBOSE("IPC event payload too short!\n")
    EmwNetworkStack::FreeBuffer(networkBufferPtr);
    return;
  }

  struct Entry_s {
    std::uint16_t eventId;
    EventCallback_t callback;
  };
  static constexpr struct Entry_s EVENTS_TABLE[] = {
#if defined(EMW_NETWORK_BYPASS_MODE)
    {EmwCoreIpc::eWIFI_BYPASS_INPUT_EVENT, EmwApiCore::ProcessWiFiNetlinkInput},
#endif /* EMW_NETWORK_BYPASS_MODE */
    {EmwCoreIpc::eWIFI_STATUS_EVENT, EmwApiCore::ProcessWiFiStatusEvent},
    {EmwCoreIpc::eSYS_REBOOT_EVENT, EmwApiCore::ProcessRebootEvent},
    {EmwCoreIpc::eSYS_FOTA_STATUS_EVENT, EmwApiCore::ProcessFotaStatusEvent}
  };

  DEBUG_API_LOG("    EmwApiCore::processEvent(%p)> api_id: 0x%04" PRIx32 "\n",
                static_cast<const void *>(this), static_cast<std::uint32_t>(apiId))

  for (const auto& entry : EVENTS_TABLE) {
    if (apiId == entry.eventId) {
      entry.callback(this, networkBufferPtr);
      return;
    }
  }

  DRIVER_ERROR_VERBOSE("IPC with Unknown event!\n")

  if (networkBufferPtr != nullptr) {
    EmwNetworkStack::FreeBuffer(networkBufferPtr);
  }
}

void EmwApiCore::ProcessRebootEvent(const EmwApiCore *const THIS,
                                    EmwNetworkStack::Buffer_t *const networkBufferPtr) noexcept
{
  static_cast<void>(THIS);

  if (networkBufferPtr != nullptr) {
    EmwNetworkStack::FreeBuffer(networkBufferPtr);
  }
  DEBUG_API_LOG("\n     EmwApiCore::ProcessRebootEvent(): EVENT: reboot done.\n")
}

void EmwApiCore::ProcessFotaStatusEvent(const EmwApiCore *const THIS,
                                        EmwNetworkStack::Buffer_t *const networkBufferPtr) noexcept
{
  std::uint8_t *const buffer_payload_ptr = EmwNetworkStack::GetBufferPayload(networkBufferPtr);

  const EmwApiBase::FotaStatus status \
    = *(reinterpret_cast<EmwApiBase::FotaStatus *>(EmwCoreIpc::SkipHeader(buffer_payload_ptr)));

  DEBUG_API_LOG("\n     EmwApiCore::ProcessFotaStatusEvent(): EVENT: FOTA status: %02" PRIX32 "\n",
                static_cast<std::uint32_t>(status))

  if (networkBufferPtr != nullptr) {
    EmwNetworkStack::FreeBuffer(networkBufferPtr);
  }

  {
    EmwApiBase::FotaStatusCallback_t const status_callback_function = THIS->callbacks.fotaStatusCallback;
    const std::uint32_t callback_arg = THIS->callbacks.fotaStatusCallbackArg;

    if (status_callback_function != nullptr) {
      status_callback_function(status, callback_arg);
    }
  }
}

void EmwApiCore::ProcessWiFiStatusEvent(const EmwApiCore *const THIS,
                                        EmwNetworkStack::Buffer_t *const networkBufferPtr) noexcept
{
  EmwApiBase::EmwInterface wifi_interface;
  EmwApiBase::WiFiStatusCallback_t status_callback_function = nullptr;
  void *callback_arg = nullptr;
  std::uint8_t (&buffer_payload)[] \
    = reinterpret_cast<std::uint8_t (&)[]>(* EmwNetworkStack::GetBufferPayload(networkBufferPtr));
  const EmwApiBase::WiFiStatus_t status \
    = *(static_cast<EmwApiBase::WiFiStatus_t *>(EmwCoreIpc::SkipHeader(buffer_payload)));
  const enum EmwApiBase::WiFiEvent event = static_cast<enum EmwApiBase::WiFiEvent>(status);

  DEBUG_API_LOG("\n     EmwApiCore::ProcessWiFiStatusEvent(%p): EVENT: Wi-Fi status: %02x\n",
                static_cast<const void *>(THIS), status)

  if (networkBufferPtr != nullptr) {
    EmwNetworkStack::FreeBuffer(networkBufferPtr);
  }
  switch (event) {
    case EmwApiBase::eWIFI_EVENT_STA_UP:
    case EmwApiBase::eWIFI_EVENT_STA_DOWN:
    case EmwApiBase::eWIFI_EVENT_STA_GOT_IP: {
        wifi_interface = EmwApiBase::eSTATION;
        status_callback_function \
          = THIS->callbacks.wiFiStatusCallbacks[EmwApiBase::eWIFI_INTERFACE_STATION_IDX];
        callback_arg = THIS->callbacks.wiFiStatusCallbackArgPtrs[EmwApiBase::eWIFI_INTERFACE_STATION_IDX];
        break;
      }
    case EmwApiBase::eWIFI_EVENT_AP_UP:
    case EmwApiBase::eWIFI_EVENT_AP_DOWN: {
        wifi_interface = EmwApiBase::eSOFTAP;
        status_callback_function \
          = THIS->callbacks.wiFiStatusCallbacks[EmwApiBase::eWIFI_INTERFACE_SOFTAP_IDX];
        callback_arg = THIS->callbacks.wiFiStatusCallbackArgPtrs[EmwApiBase::eWIFI_INTERFACE_SOFTAP_IDX];
        break;
      }
    case EmwApiBase::eWIFI_EVENT_NONE:
    default: {
        wifi_interface = EmwApiBase::eSOFTAP;
        EmwRtalInterface::AssertAlways(false);
        break;
      }
  }
  if (status_callback_function != nullptr) {
    EMW_STATS_INCREMENT(callback)
    status_callback_function(wifi_interface, event, callback_arg);
    DEBUG_API_LOG("\n     EmwApiCore::ProcessWiFiStatusEvent()<\n")
  }
}

#if defined(EMW_NETWORK_BYPASS_MODE)
void EmwApiCore::ProcessWiFiNetlinkInput(const EmwApiCore *THIS,
    EmwNetworkStack::Buffer_t *networkBufferPtr) noexcept
{
  std::uint8_t (&payload)[] \
    = reinterpret_cast<std::uint8_t (&)[]>(* EmwNetworkStack::GetBufferPayload(networkBufferPtr));
  const WiFiBypassInParams_t *const parameters_ptr \
    = reinterpret_cast<const WiFiBypassInParams_t *>(EmwCoreIpc::SkipHeader(payload));

  EMW_STATS_INCREMENT(callback)
  DEBUG_API_LOG("\n     EmwApiCore::ProcessWiFiNetlinkInput() %p>\n",
                static_cast<const void *>(networkBufferPtr));

  if ((THIS->callbacks.netlinkInputCallback != nullptr) && (parameters_ptr->totalLength > 0U)) {
    const std::uint32_t low_level_netif_idx = static_cast<std::uint32_t>(parameters_ptr->idx);
    EmwNetworkStack::HideBufferHeader(networkBufferPtr);
    THIS->callbacks.netlinkInputCallback(networkBufferPtr, low_level_netif_idx);
  }
  else {
    EmwNetworkStack::FreeBuffer(networkBufferPtr);
  }
}
#endif /* EMW_NETWORK_BYPASS_MODE */

volatile std::uint8_t EmwApiCore::Interfaces = 0U;

static std::uint8_t ToIpcInterface(const EmwApiBase::EmwInterface interface)
{
  const std::uint8_t interface_num = (interface == EmwApiBase::eSOFTAP) ? 0U : 1U;
  return interface_num;
}

template<typename T> void copyStringToArray(T destination[], const std::size_t destinationCount,
    const char *const sourceStringPtr)
{
  const std::size_t index_max = destinationCount;
  const char *source_char_ptr = sourceStringPtr;
  std::size_t index;

  for (index = 0U; index < (index_max - 1); index++) {
    const char source_char = *source_char_ptr;
    destination[index] = static_cast<T>(source_char);
    source_char_ptr++;
    if (source_char == '\0') {
      break;
    }
  }
  for (; index < index_max; index++) {
    destination[index] = '\0';
  }
}
