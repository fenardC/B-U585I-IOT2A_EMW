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
#include "EmwApiEmw.hpp"
#include "EmwCoreIpc.hpp"
#include <cstdint>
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


EmwApiEmw::EmwApiEmw(void) noexcept
  : EmwApiCore()
{
  DEBUG_API_LOG("\n EmwApiEmw::EmwApiEmw()>\n")
  DEBUG_API_LOG("\n EmwApiEmw::EmwApiEmw()< %p\n\n", static_cast<const void*>(this))
}

EmwApiEmw::~EmwApiEmw(void)
{
  DEBUG_API_LOG("\n EmwApiEmw::~EmwApiEmw()> %p\n\n", static_cast<const void*>(this))
  DEBUG_API_LOG("\n EmwApiEmw::~EmwApiEmw()<\n\n")
}

std::int32_t EmwApiEmw::socketClose(const std::int32_t socketFd) noexcept
{
  std::int32_t status = -4;

  DEBUG_API_LOG("\n EmwApiEmw::socketClose()>\n")

  if ((0 <= socketFd)) {
    EmwCoreIpc::IpcSocketCloseParams_t command;
    EmwCoreIpc::SocketCloseResponseParams_t response;
    std::uint16_t response_size = sizeof(response);

    status = -1;
    command.closeParams.filedes = socketFd;
    if (this->::EmwCoreIpc::request(BYTES_REF_CAST(&command), sizeof(command),
                                    BYTES_REF_CAST(&response), response_size,
                                    EmwCoreIpc::EMW_CMD_TIMEOUT) == EmwCoreIpc::eSUCCESS) {
      if (response.status == 0) {
        status = 0;
      }
    }
  }
  DEBUG_API_LOG(" EmwApiEmw::socketClose()< %" PRIi32 "\n\n", status)
  return status;
}

std::int32_t EmwApiEmw::socketCreate(const std::int32_t domain, const std::int32_t type,
                                     const std::int32_t protocol) noexcept
{
  std::int32_t ret_fd = -1;
  EmwCoreIpc::EmwCoreIpc::IpcSocketCreateParams_t command(domain, type, protocol);
  EmwCoreIpc::SocketCreateResponseParams_t response;
  std::uint16_t response_size = sizeof(response);

  DEBUG_API_LOG("\n EmwApiEmw::socketCreate()>\n")

  if (this->::EmwCoreIpc::request(BYTES_REF_CAST(&command), sizeof(command),
                                  BYTES_REF_CAST(&response), response_size,
                                  EmwCoreIpc::EMW_CMD_TIMEOUT) == EmwCoreIpc::eSUCCESS) {
    ret_fd = response.fd;
  }
  DEBUG_API_LOG(" EmwApiEmw::socketCreate()< %" PRIi32 "\n\n", ret_fd)
  return ret_fd;
}

std::int32_t EmwApiEmw::socketConnect(const std::int32_t socketFd,
                                      const EmwAddress::SockAddr_t &socketAddress,
                                      const std::int32_t socketAddressSize) noexcept
{
  std::int32_t status = -4;

  DEBUG_API_LOG("\n EmwApiEmw::socketConnect()>\n")

  if ((0 <= socketFd) && (0 < socketAddressSize)) {
    EmwCoreIpc::IpcSocketConnectParams_t command;
    bool is_to_do_ipc_request = true;

    status = -1;
    if ((EMW_AF_INET == socketAddress.family) && (socketAddressSize == sizeof(EmwAddress::SockAddrIn_t))) {
      command.connectParams.addr = SocketAddressToPacked(socketAddress);
    }
    else if ((EMW_AF_INET6 == socketAddress.family) \
             && (socketAddressSize == sizeof(EmwAddress::SockAddrIn6_t))) {
      command.connectParams.addr = SocketAddressIn6ToPacked(socketAddress);
    }
    else {
      is_to_do_ipc_request = false;
    }
    if (is_to_do_ipc_request) {
      EmwCoreIpc::SocketConnectResponseParams_t response;
      std::uint16_t response_size = sizeof(response);

      command.connectParams.socket = socketFd;
      command.connectParams.length = static_cast<EmwAddress::SockLen_t>(socketAddressSize);
      if (this->::EmwCoreIpc::request(BYTES_REF_CAST(&command), sizeof(command),
                                      BYTES_REF_CAST(&response), response_size,
                                      EmwCoreIpc::EMW_CMD_TIMEOUT) == EmwCoreIpc::eSUCCESS) {
        if (response.status == 0) {
          status = 0;
        }
        else {
          DEBUG_API_LOG(" EmwApiEmw::socketConnect(): %" PRIi32 "\n\n",
                        static_cast<std::int32_t>(response.status))
        }
      }
    }
  }
  return status;
}

std::int32_t EmwApiEmw::socketGetAddrInfo(const char (&nodeNameString)[255],
    const char(&serviceNameString)[255],
    const EmwAddress::AddrInfo_t &hints, EmwAddress::AddrInfo_t &result) noexcept
{
  std::int32_t ret = -1;
  EmwCoreIpc::IpcSocketGetAddrInfoParam_t command;
  EmwCoreIpc::SocketGetAddrInfoResponseParam_t response;
  std::uint16_t response_size = sizeof(response);

  DEBUG_API_LOG("\n EmwApiEmw::socketGetAddrInfo()>\n")

  STRING_COPY_TO_ARRAY_CHAR(command.getAddrInfoParams.nodeName, nodeNameString);
  STRING_COPY_TO_ARRAY_CHAR(command.getAddrInfoParams.serviceName, serviceNameString);
  command.getAddrInfoParams.hints = hints;

  if (this->::EmwCoreIpc::request(BYTES_REF_CAST(&command), sizeof(command),
                                  BYTES_REF_CAST(&response), response_size,
                                  EmwCoreIpc::EMW_CMD_TIMEOUT) == EmwCoreIpc::eSUCCESS) {
    if (response.status == 0) {
      result.flags = response.res.flags;
      result.family = response.res.family;
      result.sockType = response.res.sockType;
      result.protocol = response.res.protocol;
      result.addrLen = response.res.addrLen;
      result.sAddr.length = response.res.sAddr.length;
      result.sAddr.family = response.res.sAddr.family;
      /* Keep port possibly set as it is. */
      result.sAddr.data2[0] = response.res.sAddr.data2[0];
      result.sAddr.data2[1] = response.res.sAddr.data2[1];
      result.sAddr.data2[2] = response.res.sAddr.data2[2];
      result.sAddr.data3[0] = response.res.sAddr.data3[0];
      result.sAddr.data3[1] = response.res.sAddr.data3[1];
      result.sAddr.data3[2] = response.res.sAddr.data3[2];
      static_cast<void>(std::memcpy(result.canonName, response.res.canonName,
                                    sizeof(result.canonName)));
      result.canonName[sizeof(result.canonName) - 1] = '\0';
      ret = 0;
    }
    else {
      DEBUG_API_LOG(" EmwApiEmw::socketGetAddrInfo(): %" PRIi32 "\n\n",
                    static_cast<std::int32_t>(response.status))
    }
  }
  return ret;
}

std::int32_t EmwApiEmw::socketGetHostByName(EmwAddress::SockAddr_t &socketAddress,
    const char(&nameString)[255]) noexcept
{
  std::int32_t status = -4;
  EmwCoreIpc::IpcSocketGetHostByNameParams_t command;

  DEBUG_API_LOG("\n EmwApiEmw::socketGetHostByName()>\n")

  if (std::strlen(nameString) < sizeof(command.getHostByNameParams.name)) {
    EmwCoreIpc::SocketGetHostByNameResponseParams_t response;
    std::uint16_t response_size = sizeof(response);

    status = -1;
    STRING_COPY_TO_ARRAY_CHAR(command.getHostByNameParams.name, nameString);
    if (this->::EmwCoreIpc::request(BYTES_REF_CAST(&command), sizeof(command),
                                    BYTES_REF_CAST(&response), response_size,
                                    EmwCoreIpc::EMW_CMD_TIMEOUT) == EmwCoreIpc::eSUCCESS) {
      if (response.status == 0) {
        /* Only for IPv4 address. */
        EmwAddress::SockAddrIn_t &socket_address_in \
          = reinterpret_cast<EmwAddress::SockAddrIn_t &>(socketAddress);

        socket_address_in.length = sizeof(socket_address_in);
        socket_address_in.family = EMW_AF_INET;
        socket_address_in.inAddr.addr = response.s_addr;
        status = 0;
      }
    }
  }
  DEBUG_API_LOG(" EmwApiEmw::socketGetHostByName()< %" PRIi32 "\n\n", status)
  return status;
}

std::int32_t EmwApiEmw::socketGetSockOpt(const std::int32_t socketFd, const std::int32_t level,
    const std::int32_t optionName, void *const optionValuePtr, std::uint32_t &optionLength) noexcept
{
  std::int32_t status = -4;

  DEBUG_API_LOG("\n EmwApiEmw::socketGetSockOpt()>\n")

  if ((socketFd >= 0) && (optionValuePtr != nullptr)) {
    EmwCoreIpc::EmwCoreIpc::IpcSocketGetSockOptParams_t command(socketFd, level, optionName);
    EmwCoreIpc::SocketGetSockOptResponseParams_t response;
    std::uint16_t response_size = sizeof(response);

    status = -1;
    if (this->::EmwCoreIpc::request(BYTES_REF_CAST(&command), sizeof(command),
                                    BYTES_REF_CAST(&response), response_size,
                                    EmwCoreIpc::EMW_CMD_TIMEOUT) == EmwCoreIpc::eSUCCESS) {
      if (response.status == 0) {
        optionLength = (response.length > optionLength) ? optionLength : response.length;
        if (optionLength > sizeof(response.value)) {
          optionLength = sizeof(response.value);
        }
        static_cast<void>(std::memcpy(optionValuePtr, &response.value[0], optionLength));
        status = 0;
      }
    }
  }
  DEBUG_API_LOG(" EmwApiEmw::socketGetSockOpt()< %" PRIi32 "\n\n", status)
  return status;
}

std::int32_t EmwApiEmw::socketPing(const char (&hostnameString)[16],
                                   std::int32_t count, std::int32_t delayInMs,
                                   std::int32_t (&responses)[10]) noexcept
{
  DEBUG_API_LOG("\n EmwApiEmw::socketPing()>\n")

  return this->doSocketPing(EmwCoreIpc::eWIFI_PING_CMD, hostnameString, count, delayInMs, responses);
}

std::int32_t EmwApiEmw::socketPing6(const char (&hostnameString)[40],
                                    std::int32_t count, std::int32_t delayInMs,
                                    std::int32_t (&responses)[10]) noexcept
{
  DEBUG_API_LOG("\n EmwApiEmw::socketPing6()>\n")

  return this->doSocketPing(EmwCoreIpc::eWIFI_PING6_CMD, hostnameString, count, delayInMs, responses);
}

std::int32_t EmwApiEmw::socketSend(const std::int32_t socketDesciptor, const std::uint8_t (&data)[],
                                   const std::int32_t dataLength, const std::int32_t flags) noexcept
{
  std::int32_t status = -4;

  DEBUG_API_LOG("\nEmwApiEmw::socketSend()> %" PRIi32 "\n", dataLength)

  if ((0 <= socketDesciptor) && (0 < dataLength)) {
    EmwCoreIpc::SocketSendResponseParams_t response;
    std::uint16_t response_size = sizeof(response);
    std::size_t data_length = static_cast<std::size_t>(dataLength);

    status = -1;
    if ((data_length + sizeof(EmwCoreIpc::IpcSocketSendParams_t) - 1U) >
        EmwNetworkStack::NETWORK_BUFFER_SIZE) {
      data_length = EmwNetworkStack::NETWORK_BUFFER_SIZE - (sizeof(EmwCoreIpc::IpcSocketSendParams_t) - 1U);
    }
    {
      const std::uint16_t command_size \
        = static_cast<std::uint16_t>(sizeof(EmwCoreIpc::IpcSocketSendParams_t) - 1U + data_length);
      const std::unique_ptr<EmwCoreIpc::IpcSocketSendParams_t, decltype(&EmwRtalInterface::Free)> \
      command_ptr(static_cast<EmwCoreIpc::IpcSocketSendParams_t *>\
                  (EmwRtalInterface::Malloc(command_size)), &EmwRtalInterface::Free);
      const EmwCoreIpc::CmdParams_s ipc_params(EmwCoreIpc::eSOCKET_SEND_CMD);

      command_ptr->ipcParams = ipc_params;
      command_ptr->sendParams.socket = socketDesciptor;
      static_cast<void>(std::memcpy(&command_ptr->sendParams.buffer[0], data, data_length));
      command_ptr->sendParams.size = data_length;
      command_ptr->sendParams.flags = flags;
      if (this->::EmwCoreIpc::request(BYTES_REF_CAST(command_ptr.get()), command_size,
                                      BYTES_REF_CAST(&response), response_size,
                                      EmwCoreIpc::EMW_CMD_TIMEOUT) == EmwCoreIpc::eSUCCESS) {
        status = response.sent;
      }
    }
  }
  DEBUG_API_LOG(" EmwApiEmw::socketSend()< %" PRIi32 "\n\n", status)
  return status;
}

std::int32_t EmwApiEmw::socketSetSockOpt(const std::int32_t socketDesciptor, const std::int32_t level,
    const std::int32_t optionName, const void *const optionValuePtr,
    const std::uint32_t optionLength) noexcept
{
  std::int32_t status = -4;

  DEBUG_API_LOG("\n EmwApiEmw::socketSetSockOpt()>\n")

  if ((socketDesciptor >= 0) && (optionValuePtr != nullptr) && (optionLength > 0U)) {
    EmwCoreIpc::IpcSocketSetSockOptParams_t command(socketDesciptor, level, optionName);
    EmwCoreIpc::SocketSetSockOptResponseParams_t response;
    uint16_t response_size = sizeof(response);

    status = -1;
    command.setSockOptParams.length =
      (static_cast<size_t>(optionLength) > sizeof(command.setSockOptParams.value)) \
      ? static_cast<EmwAddress::SockLen_t>(sizeof(command.setSockOptParams.value)) \
      : static_cast<EmwAddress::SockLen_t>(optionLength);
    static_cast<void>(std::memcpy(&command.setSockOptParams.value[0], optionValuePtr,
                                  command.setSockOptParams.length));

    if (this->::EmwCoreIpc::request(BYTES_REF_CAST(&command), sizeof(command),
                                    BYTES_REF_CAST(&response), response_size,
                                    EmwCoreIpc::EMW_CMD_TIMEOUT) == EmwCoreIpc::eSUCCESS) {
      if (response.status == 0) {
        status = 0;
      }
    }
  }
  DEBUG_API_LOG(" EmwApiEmw::socketSetSockOpt()< %" PRIi32 "\n\n", status)
  return status;
}

std::int32_t EmwApiEmw::socketShutDown(const std::int32_t socketDesciptor, const std::int32_t mode) noexcept
{
  std::int32_t status = -4;

  DEBUG_API_LOG("\n EmwApiEmw::socketShutDown()>\n")

  if (socketDesciptor >= 0) {
    EmwCoreIpc::IpcSocketShutDownParams_t command(socketDesciptor, mode);
    EmwCoreIpc::SocketShutDownResponseParams_t response;
    std::uint16_t response_size = sizeof(response);

    status = -1;
    if (this->::EmwCoreIpc::request(BYTES_REF_CAST(&command), sizeof(command),
                                    BYTES_REF_CAST(&response), response_size,
                                    EmwCoreIpc::EMW_CMD_TIMEOUT) == EmwCoreIpc::eSUCCESS) {
      if (response.status == 0) {
        status = 0;
      }
    }
  }
  DEBUG_API_LOG(" EmwApiEmw::socketShutDown()< %" PRIi32 "\n\n", status)
  return status;
}

std::int32_t EmwApiEmw::socketReceive(const std::int32_t socketDesciptor, std::uint8_t (&buffer)[],
                                      const std::int32_t bufferLength, const std::int32_t flags) noexcept
{
  std::int32_t status = -4;

  DEBUG_API_LOG("\n EmwApiEmw::socketReceive()> %" PRIi32 "\n", bufferLength)

  if ((socketDesciptor >= 0) && (bufferLength > 0)) {
    std::size_t data_length = static_cast<std::size_t>(bufferLength);
    std::uint16_t response_size;

    status = -1;
    if ((data_length + sizeof(EmwCoreIpc::SocketReceiveResponseParams_t) - 1U) >
        EmwNetworkStack::NETWORK_IPC_PAYLOAD_SIZE) {
      data_length = EmwNetworkStack::NETWORK_IPC_PAYLOAD_SIZE \
                    - (sizeof(EmwCoreIpc::SocketReceiveResponseParams_t) - 1U);
    }
    response_size = static_cast<std::uint16_t>(sizeof(EmwCoreIpc::SocketReceiveResponseParams_t) - 1U \
                    + data_length);
    {
      const std::unique_ptr<EmwCoreIpc::SocketReceiveResponseParams_t, decltype(&EmwRtalInterface::Free)> \
      response_ptr(static_cast<EmwCoreIpc::SocketReceiveResponseParams_t *> \
                   (EmwRtalInterface::Malloc(response_size)), &EmwRtalInterface::Free);
      EmwCoreIpc::IpcSocketReceiveParams_t command(socketDesciptor, data_length, flags);

      response_ptr->received = 0;
      if (this->::EmwCoreIpc::request(BYTES_REF_CAST(&command), sizeof(command),
                                      BYTES_REF_CAST(response_ptr.get()), response_size,
                                      EmwCoreIpc::EMW_CMD_TIMEOUT) == EmwCoreIpc::eSUCCESS) {
        if (response_ptr->received > 0) {
          const std::size_t received_length = static_cast<std::size_t>(response_ptr->received);

          if (received_length <= data_length) {
            static_cast<void>(std::memcpy(&buffer[0], &response_ptr->buffer[0], received_length));
          }
        }
        status = response_ptr->received;
      }
    }
  }
  DEBUG_API_LOG(" EmwApiEmw::socketReceive()< %" PRIi32 "\n\n", status)

  return status;
}

std::int32_t EmwApiEmw::tlsSetVersion(const EmwApiEmw::TlsVersion version) noexcept
{
  std::int32_t status = -1;
  EmwCoreIpc::IpcTlsSetVersionParams_t command(static_cast<std::uint8_t>(version));
  EmwCoreIpc::TlsSetVersionResponseParams_t response;
  std::uint16_t response_size = sizeof(response);

  DEBUG_API_LOG("\n EmwApiEmw::tlsSetVersion()>\n")

  if (this->::EmwCoreIpc::request(BYTES_REF_CAST(&command), sizeof(command),
                                  BYTES_REF_CAST(&response), response_size,
                                  EmwCoreIpc::EMW_CMD_TIMEOUT) == EmwCoreIpc::eSUCCESS) {
    if (response.status == 0) {
      status = 0;
    }
  }
  DEBUG_API_LOG(" EmwApiEmw::tlsSetVersion()< %" PRIi32 "\n\n", status)
  return status;
}

std::int32_t EmwApiEmw::tlsSetClientCertificate(const std::uint8_t (&certificate)[],
    const std::uint16_t certificateLength) noexcept
{
  std::int32_t status = -1;
  const std::uint16_t command_size = sizeof(EmwCoreIpc::TlsSetClientCertificateParams_t) - 1U \
                                     + certificateLength;

  DEBUG_API_LOG("\n EmwApiEmw::tlsSetClientCertificate()>\n")

  if ((certificateLength == 0U) || (command_size > EmwNetworkStack::NETWORK_IPC_PAYLOAD_SIZE)) {
    status = -4;
  }
  else {
    EmwCoreIpc::TlsSetClientCertificateResponseParams_t response;
    std::uint16_t response_size = sizeof(response);
    const std::uint16_t command_ipc_data_size = sizeof(EmwCoreIpc::CmdParams_t) + command_size;
    const std::unique_ptr<EmwCoreIpc::IpcTlsSetClientCertificateParams_t, decltype(&EmwRtalInterface::Free)> \
    command_ptr(static_cast<EmwCoreIpc::IpcTlsSetClientCertificateParams_t *>\
                (EmwRtalInterface::Malloc(command_ipc_data_size)), &EmwRtalInterface::Free);
    const EmwCoreIpc::CmdParams_s ipc_params(EmwCoreIpc::eTLS_SET_CLIENT_CERTIFICATE_CMD);

    command_ptr->ipcParams = ipc_params;

    command_ptr->setClientCertificateParams.certificatePemSize = certificateLength;
    command_ptr->setClientCertificateParams.privateKeyPemSize = 0U;
    static_cast<void>(std::memcpy(&command_ptr->setClientCertificateParams.certificateData[0],
                                  certificate,
                                  certificateLength));

    if (this->::EmwCoreIpc::request(BYTES_REF_CAST(command_ptr.get()), command_ipc_data_size,
                                    BYTES_REF_CAST(&response), response_size,
                                    EmwCoreIpc::EMW_CMD_TIMEOUT) == EmwCoreIpc::eSUCCESS) {
      if (response.status == 0) {
        status = 0;
      }
    }
  }
  DEBUG_API_LOG(" EmwApiEmw::tlsSetClientCertificate()< %" PRIi32 "\n\n", status)

  return status;
}


std::int32_t EmwApiEmw::tlsSetClientPrivateKey(const std::uint8_t (&privateKey)[],
    std::uint16_t privateKeyLength) noexcept
{
  std::int32_t status = -1;
  const std::uint16_t command_size = sizeof(EmwCoreIpc::TlsSetClientCertificateParams_t) - 1U \
                                     + privateKeyLength;

  DEBUG_API_LOG("\n EmwApiEmw::tlsSetClientPrivateKey()>\n")

  if ((privateKeyLength == 0U) || (command_size > EmwNetworkStack::NETWORK_IPC_PAYLOAD_SIZE)) {
    status = -4;
  }
  else {
    EmwCoreIpc::TlsSetClientCertificateResponseParams_t response;
    std::uint16_t response_size = sizeof(response);
    const std::uint16_t command_ipc_data_size = sizeof(EmwCoreIpc::CmdParams_t) + command_size;
    const std::unique_ptr<EmwCoreIpc::IpcTlsSetClientCertificateParams_t, decltype(&EmwRtalInterface::Free)> \
    command_ptr(static_cast<EmwCoreIpc::IpcTlsSetClientCertificateParams_t *> \
                (EmwRtalInterface::Malloc(command_ipc_data_size)), &EmwRtalInterface::Free);
    const EmwCoreIpc::CmdParams_s ipc_params(EmwCoreIpc::eTLS_SET_CLIENT_CERTIFICATE_CMD);

    command_ptr->ipcParams = ipc_params;

    command_ptr->setClientCertificateParams.certificatePemSize = 0U;
    command_ptr->setClientCertificateParams.privateKeyPemSize = privateKeyLength;
    static_cast<void>(std::memcpy(&command_ptr->setClientCertificateParams.certificateData[0],
                                  privateKey, privateKeyLength));

    if (this->::EmwCoreIpc::request(BYTES_REF_CAST(command_ptr.get()), command_ipc_data_size,
                                    BYTES_REF_CAST(&response), response_size,
                                    EmwCoreIpc::EMW_CMD_TIMEOUT) == EmwCoreIpc::eSUCCESS) {
      if (response.status == 0) {
        status = EmwApiBase::eEMW_STATUS_OK;
      }
    }
  }
  DEBUG_API_LOG(" EmwApiEmw::tlsSetClientPrivateKey()< %" PRIi32 "\n\n", status)

  return status;
}

EmwApiBase::Mtls_t EmwApiEmw::tlsConnect(const std::int32_t domain, const std::int32_t type,
    const std::int32_t protocol,
    const EmwAddress::SockAddrStorage_t &socketAddress,
    const std::int32_t socketAddressSize,
    const char(&caString)[2500], const std::uint16_t caStringLength) noexcept
{
  std::uint32_t tls_key = 0U;
  static_cast<void>(domain);
  static_cast<void>(type);
  static_cast<void>(protocol);

  if (0 < socketAddressSize) {
    const char(&empty)[128] = {'\0'};
    tls_key = this->tlsConnectSni(empty, 0, socketAddress, socketAddressSize, caString, caStringLength);
  }
  return tls_key;
}

EmwApiBase::Mtls_t EmwApiEmw::tlsConnectSni(const char (&serverNameInformationString)[128],
    const std::int32_t serverNameInformationLength,
    const EmwAddress::SockAddrStorage_t &socketAddress,
    const std::int32_t socketAddressSize,
    const char (&caString)[2500],
    const std::uint16_t caStringLength) noexcept

{
  std::uint32_t tls_key = 0U;
  const bool ca_length_valid = static_cast<std::size_t>(caStringLength) <= sizeof(caString);
  const std::size_t ca_length = static_cast<std::size_t>(caStringLength);
  const std::size_t command_ipc_data_size = sizeof(EmwCoreIpc::IpcTlsConnectSniParams_t) - 1U + ca_length;

  DEBUG_API_LOG("\n EmwApiEmw::tlsConnectSni()> %" PRIu16 "\n", caStringLength)

  if ((socketAddressSize <= 0) || (static_cast<std::size_t>(socketAddressSize) > sizeof(socketAddress))
      || !ca_length_valid
      || (command_ipc_data_size > EmwNetworkStack::NETWORK_BUFFER_SIZE)) {
    tls_key = 0U;
  }
  else {
    EmwCoreIpc::TlsConnectSniResponseParams_t response;
    std::uint16_t response_size = sizeof(response);

    const std::unique_ptr<EmwCoreIpc::IpcTlsConnectSniParams_t, decltype(&EmwRtalInterface::Free)> \
    command_ptr(static_cast<EmwCoreIpc::IpcTlsConnectSniParams_t *>\
                (EmwRtalInterface::Malloc(command_ipc_data_size)), &EmwRtalInterface::Free);
    if (command_ptr == nullptr) {
      return 0U;
    }
    const EmwCoreIpc::CmdParams_s ipc_params(EmwCoreIpc::eTLS_CONNECT_SNI_CMD);
    const EmwAddress::SockAddrStorage_t socket_address_default;

    command_ptr->ipcParams = ipc_params;
    command_ptr->connectSniParams.addr = socket_address_default;
    std::memcpy(&command_ptr->connectSniParams.addr, &socketAddress, socketAddressSize);
    command_ptr->connectSniParams.length = socketAddressSize;

    STRING_COPY_TO_ARRAY_CHAR(command_ptr->connectSniParams.sniServerName, "");
    command_ptr->connectSniParams.caLength = 0;
    STRING_COPY_TO_ARRAY_CHAR(command_ptr->connectSniParams.ca, "");

    if (serverNameInformationLength > 0) {
      STRING_COPY_TO_ARRAY_CHAR(command_ptr->connectSniParams.sniServerName,
                                serverNameInformationString);
    }
    if (caStringLength > 0) {
      command_ptr->connectSniParams.caLength = caStringLength;
      static_cast<void>(std::memcpy(&command_ptr->connectSniParams.ca[0], caString, caStringLength));
    }
    if (this->::EmwCoreIpc::request(BYTES_REF_CAST(command_ptr.get()),
                                    static_cast<std::uint16_t>(command_ipc_data_size),
                                    BYTES_REF_CAST(&response), response_size,
                                    EmwCoreIpc::EMW_CMD_TIMEOUT) == EmwCoreIpc::eSUCCESS) {
      if (response.tlsPtr == 0U) {
        tls_key = 0U;
        DEBUG_API_LOG(" EmwApiEmw::tlsConnectSni(): errno: %" PRIi32 "\n\n", response.emwErrno)
      }
      else {
        tls_key = response.tlsPtr;
      }
    }
  }
  DEBUG_API_LOG(" EmwApiEmw::tlsConnectSni()< 0x%08" PRIx32 "\n\n", tls_key)

  return static_cast<EmwApiBase::Mtls_t>(tls_key);
}

std::int32_t EmwApiEmw::tlsSend(const EmwApiBase::Mtls_t tlsKey, const std::uint8_t (&data)[],
                                const std::size_t dataLength) noexcept
{
  std::int32_t status = -4;

  DEBUG_API_LOG("\n EmwApiEmw::tlsSend()> tls: 0x%08" PRIx32 "\n", tlsKey)

  if ((0U == tlsKey) || (dataLength == 0)) {
    status = -1;
  }
  else {
    EmwCoreIpc::TlsSendResponseParams_t response;
    std::uint16_t response_size = sizeof(response);
    std::size_t data_length = static_cast<std::size_t>(dataLength);

    if ((data_length + sizeof(EmwCoreIpc::IpcTlsSendParams_t) - 1U) >
        EmwNetworkStack::NETWORK_IPC_PAYLOAD_SIZE) {
      data_length = EmwNetworkStack::NETWORK_IPC_PAYLOAD_SIZE - (sizeof(EmwCoreIpc::IpcTlsSendParams_t) - 1U);
    }

    {
      const std::uint16_t command_size \
        = static_cast<std::uint16_t>(sizeof(EmwCoreIpc::IpcTlsSendParams_t) - 1U + data_length);
      const std::uint16_t command_ipc_data_size = sizeof(EmwCoreIpc::CmdParams_t) + command_size;
      const std::unique_ptr<EmwCoreIpc::IpcTlsSendParams_t, decltype(&EmwRtalInterface::Free)> \
      command_ptr(static_cast<EmwCoreIpc::IpcTlsSendParams_t *>\
                  (EmwRtalInterface::Malloc(command_ipc_data_size)), &EmwRtalInterface::Free);
      if (command_ptr == nullptr) {
        status = -1;
      }
      else {
        const EmwCoreIpc::CmdParams_s ipc_params(EmwCoreIpc::eTLS_SEND_CMD);

        command_ptr->ipcParams = ipc_params;
        command_ptr->sendParams.tlsPtr = tlsKey;
        static_cast<void>(std::memcpy(&command_ptr->sendParams.buffer[0], data, data_length));
        command_ptr->sendParams.size = data_length;

        if (this->::EmwCoreIpc::request(BYTES_REF_CAST(command_ptr.get()), command_ipc_data_size,
                                        BYTES_REF_CAST(&response), response_size,
                                        EmwCoreIpc::EMW_CMD_TIMEOUT) == EmwCoreIpc::eSUCCESS) {
          status = response.sent;
        }
      }
    }
  }
  DEBUG_API_LOG(" EmwApiEmw::tlsSend()< %" PRIi32 "\n\n", status)

  return status;
}

std::int32_t EmwApiEmw::tlsReceive(const EmwApiBase::Mtls_t tlsKey, std::uint8_t (&data)[],
                                   const std::int32_t dataLength) noexcept
{
  std::int32_t status;

  DEBUG_API_LOG("\n EmwApiEmw::tlsReceive()> tls: 0x%08" PRIx32 "\n", tlsKey)

  if ((tlsKey == 0U) || (dataLength <= 0)) {
    status = -4;
  }
  else {
    EmwCoreIpc::IpcTlsReceiveParams_t command(tlsKey);
    std::uint16_t response_size;
    std::size_t data_length = dataLength;

    status = -1;

    if ((data_length + sizeof(EmwCoreIpc::TlsReceiveParams_t) - 1U) >
        EmwNetworkStack::NETWORK_IPC_PAYLOAD_SIZE) {
      data_length = EmwNetworkStack::NETWORK_IPC_PAYLOAD_SIZE - (sizeof(EmwCoreIpc::TlsReceiveParams_t) - 1U);
    }

    response_size = static_cast<std::uint16_t>(sizeof(EmwCoreIpc::TlsReceiveParams_t) - 1U \
                    + data_length);
    {
      const std::unique_ptr<EmwCoreIpc::TlsReceiveResponseParams_t, decltype(&EmwRtalInterface::Free)> \
      response_ptr(static_cast<EmwCoreIpc::TlsReceiveResponseParams_t *>\
                   (EmwRtalInterface::Malloc(response_size)), &EmwRtalInterface::Free);

      if (response_ptr == nullptr) {
        status = -1;
      }
      else {
        response_ptr->received = 0;
        command.receiveParams.size = data_length;

        if (this->::EmwCoreIpc::request(BYTES_REF_CAST(&command), sizeof(command),
                                        BYTES_REF_CAST(response_ptr.get()), response_size,
                                        EmwCoreIpc::EMW_CMD_TIMEOUT) == EmwCoreIpc::eSUCCESS) {
          if ((response_ptr->received < 0)
              || (static_cast<std::size_t>(response_ptr->received) > data_length)) {
            status = -1;
          }
          else {
            const std::size_t received_length = static_cast<std::size_t>(response_ptr->received);
            static_cast<void>(std::memcpy(data, &response_ptr->buffer[0], received_length));
            status = response_ptr->received;
          }
        }
      }
    }
  }
  DEBUG_API_LOG(" EmwApiEmw::tlsReceive()< %" PRIi32 "\n\n", status)

  return status;
}

std::int32_t EmwApiEmw::tlsClose(const EmwApiBase::Mtls_t tlsKey) noexcept
{
  std::int32_t status = -1;

  DEBUG_API_LOG("\n EmwApiEmw::tlsClose()> tls: 0x%08" PRIx32 "\n", tlsKey)

  if (0U == tlsKey) {
    status = -4;
  }
  else {
    EmwCoreIpc::IpcTlsCloseParams_t command(tlsKey);
    EmwCoreIpc::TlsCloseResponseParams_t response;
    std::uint16_t response_size = sizeof(response);

    if (this->::EmwCoreIpc::request(BYTES_REF_CAST(&command), sizeof(command),
                                    BYTES_REF_CAST(&response), response_size,
                                    EmwCoreIpc::EMW_CMD_TIMEOUT) == EmwCoreIpc::eSUCCESS) {
      if (response.status == 0) {
        status = 0;
      }
    }
  }
  DEBUG_API_LOG(" EmwApiEmw::tlsClose()< %" PRIi32 "\n\n", status)

  return status;
}

std::int32_t EmwApiEmw::tlsSetNonBlocking(const EmwApiBase::Mtls_t tlsKey,
    const std::int32_t nonblock) noexcept
{
  std::int32_t status = -1;

  DEBUG_API_LOG("\n EmwApiEmw::tlsSetNonBlocking()> tls: 0x%08" PRIx32 "\n", tlsKey)

  if (0U == tlsKey) {
    status = -4;
  }
  else {
    EmwCoreIpc::IpcTlsSetNonblockParams_t command(tlsKey, nonblock);
    EmwCoreIpc::TlsSetNonblockResponseParams_t response;
    std::uint16_t response_size = sizeof(response);

    if (this->::EmwCoreIpc::request(BYTES_REF_CAST(&command), sizeof(command),
                                    BYTES_REF_CAST(&response), response_size,
                                    EmwCoreIpc::EMW_CMD_TIMEOUT) == EmwCoreIpc::eSUCCESS) {
      if (response.status == 0) {
        status = 0;
      }
    }
  }
  DEBUG_API_LOG(" EmwApiEmw::tlsSetNonBlocking()< %" PRIi32 "\n\n", status)

  return status;
}

std::int32_t EmwApiEmw::doSocketPing(const std::uint16_t apiId,
                                     const char *const hostnameStringPtr,
                                     const std::int32_t count, const std::int32_t delayInMs,
                                     std::int32_t (&responses)[10]) noexcept
{
  std::int32_t status = -4;

  DEBUG_API_LOG("\n EmwApiEmw::doSocketPing()>\n")

  if (count > 0) {
    EmwCoreIpc::IpcWiFiPingParams_t command(apiId);
    EmwCoreIpc::WiFiPingResponseParams_t response;
    std::uint16_t response_size = sizeof(response);
    const std::int32_t count_max = sizeof(response.delaysInMs) / sizeof(response.delaysInMs[0]);

    status = -1;
    STRING_COPY_TO_ARRAY_CHAR(command.pingParams.hostname, hostnameStringPtr);
    command.pingParams.count = (count <= count_max) ? count : count_max;
    command.pingParams.delayInMs = delayInMs;
    response.numberOf = 0;
    if (this->::EmwCoreIpc::request(BYTES_REF_CAST(&command), sizeof(command),
                                    BYTES_REF_CAST(&response), response_size,
                                    EmwCoreIpc::EMW_CMD_TIMEOUT) == EmwCoreIpc::eSUCCESS) {
      const std::int32_t response_count = response.numberOf;
      if ((response_count < 0) || (response_count > command.pingParams.count)) {
        status = -1;
      }
      else if (response_count > 0) {
        for (std::int32_t i = 0; i < response_count; i++) {
          responses[i] = response.delaysInMs[i];
        }
        status = 0;
      }
    }
  }
  DEBUG_API_LOG(" EmwApiEmw::doSocketPing()< %" PRIi32 "\n", status)
  return status;
}

EmwAddress::SockAddrIn_t
EmwApiEmw::SocketAddressFromPacked(const EmwAddress::SockAddrStorage_t &address)
noexcept
{
  EmwAddress::SockAddrIn_t sock_address_in;

  sock_address_in.length = address.length;
  sock_address_in.family = address.family;
  sock_address_in.port = static_cast<std::uint16_t>(address.data1[0] | (address.data1[1] << 8));
  sock_address_in.inAddr.addr = address.data2[0];
  return sock_address_in;
}

EmwAddress::SockAddrIn6_t
EmwApiEmw::SocketAddressIn6FromPacked(const EmwAddress::SockAddrStorage_t &address) noexcept
{
  EmwAddress::SockAddrIn6_t sock_address_in6;

  sock_address_in6.length = address.length;
  sock_address_in6.family = address.family;
  sock_address_in6.port = static_cast<std::uint16_t>(address.data1[0] | (address.data1[1] << 8));
  sock_address_in6.flowInfo = address.data2[0];
  sock_address_in6.in6Addr.un.u32Addr[0] = address.data2[1];
  sock_address_in6.in6Addr.un.u32Addr[1] = address.data2[2];
  sock_address_in6.in6Addr.un.u32Addr[2] = address.data3[0];
  sock_address_in6.in6Addr.un.u32Addr[3] = address.data3[1];
  sock_address_in6.scopeId = address.data3[2];
  return sock_address_in6;
}

EmwAddress::SockAddrStorage_t
EmwApiEmw::SocketAddressToPacked(const EmwAddress::SockAddr_t &address) noexcept
{
  EmwAddress::SockAddrStorage_t sock_address_storage;
  const EmwAddress::SockAddrIn_t *const sock_address_in_ptr \
    = reinterpret_cast<const EmwAddress::SockAddrIn_t *>(&address);

  sock_address_storage.length = sock_address_in_ptr->length;
  sock_address_storage.family = sock_address_in_ptr->family;
  sock_address_storage.data1[0] = static_cast<std::uint8_t>(sock_address_in_ptr->port);
  sock_address_storage.data1[1] = static_cast<std::uint8_t>(sock_address_in_ptr->port >> 8);
  sock_address_storage.data2[0] = sock_address_in_ptr->inAddr.addr;
  return sock_address_storage;
}

EmwAddress::SockAddrStorage_t
EmwApiEmw::SocketAddressIn6ToPacked(const EmwAddress::SockAddr_t &address) noexcept
{
  EmwAddress::SockAddrStorage_t sock_address_storage;
  const EmwAddress::SockAddrIn6_t *const sock_address_in6_ptr \
    = reinterpret_cast<const EmwAddress::SockAddrIn6_t *>(&address);

  sock_address_storage.length = sock_address_in6_ptr->length;
  sock_address_storage.family = sock_address_in6_ptr->family;
  sock_address_storage.data1[0] = static_cast<std::uint8_t>(sock_address_in6_ptr->port);
  sock_address_storage.data1[1] = static_cast<std::uint8_t>(sock_address_in6_ptr->port >> 8);
  sock_address_storage.data2[0] = sock_address_in6_ptr->flowInfo;
  sock_address_storage.data2[1] = sock_address_in6_ptr->in6Addr.un.u32Addr[0];
  sock_address_storage.data2[2] = sock_address_in6_ptr->in6Addr.un.u32Addr[1];
  sock_address_storage.data3[0] = sock_address_in6_ptr->in6Addr.un.u32Addr[2];
  sock_address_storage.data3[1] = sock_address_in6_ptr->in6Addr.un.u32Addr[3];
  sock_address_storage.data3[2] = sock_address_in6_ptr->scopeId;
  return sock_address_storage;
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
