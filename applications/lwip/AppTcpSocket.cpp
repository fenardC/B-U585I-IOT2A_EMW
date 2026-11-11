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
#include "lwip/netdb.h"

#include <cstring>

AppTcpSocket::AppTcpSocket(void) noexcept
  : socketFd(-1)
{
}

AppTcpSocket::~AppTcpSocket(void) noexcept
{
  static_cast<void>(this->close());
}

std::int32_t AppTcpSocket::configureTimeouts(const std::uint32_t timeoutMs) noexcept
{
  if (this->socketFd < 0) {
    return -1;
  }

  if (lwip_setsockopt(this->socketFd, SOL_SOCKET, SO_RCVTIMEO,
                      &timeoutMs, sizeof(timeoutMs)) < 0) {
    return -1;
  }

  if (lwip_setsockopt(this->socketFd, SOL_SOCKET, SO_SNDTIMEO,
                      &timeoutMs, sizeof(timeoutMs)) < 0) {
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

  struct sockaddr_in address {};
  address.sin_len = sizeof(address);
  address.sin_family = AF_INET;
  address.sin_port = lwip_htons(port);

  struct addrinfo *host_info_ptr = nullptr;
  const struct addrinfo hints =
  {AI_PASSIVE, AF_INET, SOCK_STREAM, IPPROTO_TCP, 0, nullptr, nullptr, nullptr};

  if (lwip_getaddrinfo(hostName, nullptr, &hints, &host_info_ptr) != 0) {
    return -1;
  }

  if ((host_info_ptr == nullptr) || (host_info_ptr->ai_addr == nullptr)) {
    lwip_freeaddrinfo(host_info_ptr);
    return -1;
  }

  std::memcpy(&address.sin_addr,
              &reinterpret_cast<struct sockaddr_in *>(host_info_ptr->ai_addr)->sin_addr,
              sizeof(address.sin_addr));
  lwip_freeaddrinfo(host_info_ptr);

  return this->connect(reinterpret_cast<const struct sockaddr &>(address),
                       sizeof(address), timeoutMs);
}

std::int32_t AppTcpSocket::connect6(const char *hostName, const std::uint16_t port,
                                    const std::uint32_t timeoutMs) noexcept
{
  if ((hostName == nullptr) || (hostName[0] == '\0')) {
    return -1;
  }

  struct sockaddr_in6 address {};
  address.sin6_len = sizeof(address);
  address.sin6_family = AF_INET6;
  address.sin6_port = lwip_htons(port);

  struct addrinfo *host_info_ptr = nullptr;
  const struct addrinfo hints =
  {AI_PASSIVE, AF_INET6, SOCK_STREAM, IPPROTO_TCP, 0, nullptr, nullptr, nullptr};

  if (lwip_getaddrinfo(hostName, nullptr, &hints, &host_info_ptr) != 0) {
    return -1;
  }

  if ((host_info_ptr == nullptr) || (host_info_ptr->ai_addr == nullptr)) {
    lwip_freeaddrinfo(host_info_ptr);
    return -1;
  }

  std::memcpy(&address.sin6_addr,
              &reinterpret_cast<struct sockaddr_in6 *>(host_info_ptr->ai_addr)->sin6_addr,
              sizeof(address.sin6_addr));
  lwip_freeaddrinfo(host_info_ptr);

  return this->connect(reinterpret_cast<const struct sockaddr &>(address),
                       sizeof(address), timeoutMs);
}

std::int32_t AppTcpSocket::connect(const struct sockaddr &address,
                                   const std::uint32_t addressLength,
                                   const std::uint32_t timeoutMs) noexcept
{
  static_cast<void>(this->close());

  if (addressLength == 0U) {
    return -1;
  }

  std::int32_t domain = AF_UNSPEC;
  if (address.sa_family == AF_INET) {
    domain = AF_INET;
  }
  else if (address.sa_family == AF_INET6) {
    domain = AF_INET6;
  }
  else {
    return -1;
  }

  this->socketFd = lwip_socket(domain, SOCK_STREAM, IPPROTO_TCP);
  if (this->socketFd < 0) {
    return -1;
  }

  if (this->configureTimeouts(timeoutMs) != 0) {
    static_cast<void>(this->close());
    return -1;
  }

  if (lwip_connect(this->socketFd, &address, addressLength) != 0) {
    static_cast<void>(this->close());
    return -1;
  }

  return 0;
}

std::int32_t AppTcpSocket::send(const std::uint8_t *data,
                                const std::int32_t dataLength,
                                const std::int32_t flags) noexcept
{
  if ((this->socketFd < 0) || (data == nullptr) || (dataLength < 0)) {
    return -1;
  }

  return lwip_send(this->socketFd, data, dataLength, flags);
}

std::int32_t AppTcpSocket::receive(std::uint8_t *buffer,
                                   const std::int32_t bufferLength,
                                   const std::int32_t flags) noexcept
{
  if ((this->socketFd < 0) || (buffer == nullptr) || (bufferLength < 0)) {
    return -1;
  }

  return lwip_recv(this->socketFd, buffer, bufferLength, flags);
}

std::int32_t AppTcpSocket::shutDown(const std::int32_t mode) noexcept
{
  if (this->socketFd < 0) {
    return -1;
  }

  return lwip_shutdown(this->socketFd, mode);
}

std::int32_t AppTcpSocket::close(void) noexcept
{
  if (this->socketFd < 0) {
    return 0;
  }

  const std::int32_t status = lwip_close(this->socketFd);
  this->socketFd = -1;
  return status;
}

std::int32_t AppTcpSocket::getFd(void) const noexcept
{
  return this->socketFd;
}
