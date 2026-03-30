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

#include "EmwAddress.hpp"

#include <cstdint>

class AppTcpSocket final {
  public:
    AppTcpSocket(void) noexcept;
  public:
    ~AppTcpSocket(void) noexcept;
  public:
    AppTcpSocket(const AppTcpSocket &) = delete;
  public:
    AppTcpSocket &operator=(const AppTcpSocket &) = delete;
  public:
    std::int32_t close(void) noexcept;
  public:
    std::int32_t connect(const EmwAddress::SockAddr_t &address,
                         std::int32_t addressLength,
                         std::uint32_t timeoutMs = 10000U) noexcept;
  public:
    std::int32_t connect4(const char *hostName, std::uint16_t port,
                          std::uint32_t timeoutMs = 10000U) noexcept;
  public:
    std::int32_t connect6(const char *hostName, std::uint16_t port,
                          std::uint32_t timeoutMs = 10000U) noexcept;
  public:
    std::int32_t getFd(void) const noexcept;
  public:
    std::int32_t receive(std::uint8_t *buffer, std::int32_t bufferLength,
                         std::int32_t flags = 0) const noexcept;
  public:
    std::int32_t send(const std::uint8_t *data, std::int32_t dataLength,
                      std::int32_t flags = 0) const noexcept;
  public:
    std::int32_t shutDown(std::int32_t mode) const noexcept;
  private:
    std::int32_t configureTimeouts(std::uint32_t timeoutMs) const noexcept;
  private:
    std::int32_t socketFd;
};
