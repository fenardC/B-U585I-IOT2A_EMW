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
#include "AppTcpSocket.hpp"
#include "EmwApiEmw.hpp"
#include "wifi_emw.hpp"

#include <cstring>

static std::uint16_t hostToNetworkShort(std::uint16_t hostShort) noexcept
{
  return static_cast<std::uint16_t>(((hostShort & 0x00FFU) << 8U) |
                                    ((hostShort & 0xFF00U) >> 8U));
}

AppTcpSocket::AppTcpSocket(void) noexcept
  : socketFd(-1)
{
}

AppTcpSocket::~AppTcpSocket(void) noexcept
{
  static_cast<void>(this->close());
}

std::int32_t AppTcpSocket::configureTimeouts(const std::uint32_t timeoutMs) const noexcept
{
  if (this->socketFd < 0) {
    return -1;
  }

  if (Emw.socketSetSockOpt(this->socketFd, EMW_SOL_SOCKET,
                           EmwSockOptVal::eEMW_SO_RCVTIMEO,
                           &timeoutMs, sizeof(timeoutMs)) != 0) {
    return -1;
  }

  if (Emw.socketSetSockOpt(this->socketFd, EMW_SOL_SOCKET,
                           EmwSockOptVal::eEMW_SO_SNDTIMEO,
                           &timeoutMs, sizeof(timeoutMs)) != 0) {
    return -1;
  }

  return 0;
}

std::int32_t AppTcpSocket::connect4(const char *hostName, const std::uint16_t port,
                                    const std::uint32_t timeoutMs) noexcept
{
  if ((hostName == nullptr) || (hostName[0] == '\0')) {
    return -1;
  }

  char host_name_copy[255] = {};
  const std::size_t host_name_length = std::strlen(hostName);

  if (host_name_length >= sizeof(host_name_copy)) {
    return -1;
  }

  static_cast<void>(std::memcpy(host_name_copy, hostName, host_name_length + 1U));

  EmwAddress::SockAddrIn_t address(static_cast<std::uint16_t>(hostToNetworkShort(port)), 0U);
  if (Emw.socketGetHostByName(reinterpret_cast<EmwAddress::SockAddr_t &>(address),
                              reinterpret_cast<const char (&)[255]>(*host_name_copy)) < 0) {
    return -1;
  }

  return this->connect(reinterpret_cast<const EmwAddress::SockAddr_t &>(address),
                       sizeof(address), timeoutMs);
}

std::int32_t AppTcpSocket::connect6(const char *hostName, const std::uint16_t port,
                                    const std::uint32_t timeoutMs) noexcept
{
  if ((hostName == nullptr) || (hostName[0] == '\0')) {
    return -1;
  }

  char host_name_copy[255] = {};
  char service_name[255] = {};
  const std::size_t host_name_length = std::strlen(hostName);

  if (host_name_length >= sizeof(host_name_copy)) {
    return -1;
  }

  static_cast<void>(std::memcpy(host_name_copy, hostName, host_name_length + 1U));

  const EmwAddress::AddrInfo_t hints(0, EMW_AF_INET6, EMW_SOCK_STREAM, EMW_IPPROTO_TCP);
  EmwAddress::AddrInfo_t result;

  if (Emw.socketGetAddrInfo(reinterpret_cast<const char (&)[255]>(*host_name_copy),
                            reinterpret_cast<const char (&)[255]>(*service_name),
                            hints, result) < 0) {
    return -1;
  }

  EmwAddress::SockAddrIn6_t address;
  address.port = static_cast<std::uint16_t>(hostToNetworkShort(port));
  address.in6Addr.un.u32Addr[0] = result.sAddr.data2[1];
  address.in6Addr.un.u32Addr[1] = result.sAddr.data2[2];
  address.in6Addr.un.u32Addr[2] = result.sAddr.data3[0];
  address.in6Addr.un.u32Addr[3] = result.sAddr.data3[1];

  return this->connect(reinterpret_cast<const EmwAddress::SockAddr_t &>(address),
                       sizeof(address), timeoutMs);
}

std::int32_t AppTcpSocket::connect(const EmwAddress::SockAddr_t &address,
                                   const std::int32_t addressLength,
                                   const std::uint32_t timeoutMs) noexcept
{
  static_cast<void>(this->close());

  std::int32_t domain = EMW_AF_INET;
  if (address.family == EMW_AF_INET6) {
    domain = EMW_AF_INET6;
  }
  else if (address.family != EMW_AF_INET) {
    return -1;
  }

  if (addressLength <= 0) {
    return -1;
  }

  this->socketFd = Emw.socketCreate(domain, EMW_SOCK_STREAM, EMW_IPPROTO_TCP);
  if (this->socketFd < 0) {
    return -1;
  }

  if (this->configureTimeouts(timeoutMs) != 0) {
    static_cast<void>(this->close());
    return -1;
  }

  if (Emw.socketConnect(this->socketFd, address, addressLength) != 0) {
    static_cast<void>(this->close());
    return -1;
  }

  return 0;
}

std::int32_t AppTcpSocket::send(const std::uint8_t *data,
                                const std::int32_t dataLength,
                                const std::int32_t flags) const noexcept
{
  if ((this->socketFd < 0) || (data == nullptr) || (dataLength < 0)) {
    return -1;
  }

  return Emw.socketSend(this->socketFd, reinterpret_cast<const std::uint8_t (&)[]>(*data),
                        dataLength, flags);
}

std::int32_t AppTcpSocket::receive(std::uint8_t *buffer,
                                   const std::int32_t bufferLength,
                                   const std::int32_t flags) const noexcept
{
  if ((this->socketFd < 0) || (buffer == nullptr) || (bufferLength < 0)) {
    return -1;
  }

  return Emw.socketReceive(this->socketFd, reinterpret_cast<std::uint8_t (&)[]>(*buffer),
                           bufferLength, flags);
}

std::int32_t AppTcpSocket::shutDown(const std::int32_t mode) const noexcept
{
  if (this->socketFd < 0) {
    return -1;
  }

  return Emw.socketShutDown(this->socketFd, mode);
}

std::int32_t AppTcpSocket::close(void) noexcept
{
  if (this->socketFd < 0) {
    return 0;
  }

  const std::int32_t status = Emw.socketClose(this->socketFd);
  this->socketFd = -1;
  return status;
}

std::int32_t AppTcpSocket::getFd(void) const noexcept
{
  return this->socketFd;
}
