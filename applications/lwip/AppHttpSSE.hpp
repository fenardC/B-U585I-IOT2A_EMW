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

#include <cstddef>
#include <cstdint>

class AppHttpSSE final {
  public:
    explicit AppHttpSSE(const struct netif &netif): lwipNetif(netif) {}
  public:
    ~AppHttpSSE() {}
  public:
    template <std::size_t N>
    static int32_t EncodeHttpEvent(char (&outBuffer)[N],
                                   const char *eventNamePtr, const char *messagePtr) noexcept;
  public:
    void initializeServer(std::uint32_t ipAddressIn, std::uint16_t port) noexcept;

  private:
    class Client final {
      public:
        enum ClientStatus {
          eSTATUS_UNKNOWN = 0,
          eSTATUS_NEW = 1,
          eSTATUS_COMM = 2,
          eSTATUS_COMM_STREAM = 3,
          eSTATUS_END = 4
        };
      public:
        explicit Client(std::int32_t connectedSocket)
          : sock(connectedSocket), info{0}, err(0), status(AppHttpSSE::Client::eSTATUS_NEW), message(0) {}
      public:
        ~Client(void) {}
      public:
        std::int32_t sock;
      public:
        char info[32 + 1];
      public:
        void close(void) noexcept;
      public:
        Client::ClientStatus getStatus(void) noexcept;
      public:
        void infos() const noexcept;
      public:
        void sendError404Html(void) noexcept;
      public:
        std::int32_t sendEvent(const char *eventNamePtr, const char *const bufferStringPtr) noexcept;
      public:
        void sendEventStream(void) noexcept;
      public:
        void sendIndexHtml(void) noexcept;
      public:
        void sendMemoryIconPng(void) noexcept;
      public:
        void sendThreadsIconPng(void) noexcept;
      public:
        void sendWiFiIconPng(void) noexcept;
      public:
        void setInfo(std::uint32_t address, std::uint16_t port) noexcept;

      private:
        std::int32_t send(const char * const bufferPtr, std::size_t bufferSize) noexcept;
      private:
        char err;
      private:
        volatile Client::ClientStatus status;
      private:
        std::int32_t message;
    };

  private:
    static void DoAcceptService(void *argPtr) noexcept;
  private:
    void doListenService(void) noexcept;
  private:
    static void DoListenService(void *THIS) noexcept
    {
      (reinterpret_cast<AppHttpSSE *>(THIS))->doListenService();
    }
  private:
    template <std::size_t N>
    static void ListRemainingFreeHeap(char (&bufferString)[N]) noexcept;
  private:
    template <std::size_t N>
    static void ListTasks(char (&bufferString)[N]) noexcept;

  private:
    const struct netif &lwipNetif;
  private:
    static std::uint32_t ServerIpAddrIn;
  private:
    static std::uint16_t ServerPort;
  private:
    static constexpr std::uint32_t MAX_NUM_OF_CLIENTS = 5U;
  private:
    static constexpr std::uint32_t WEBSERVER_CHILD_TASK_PRIORITY = 16U;
  private:
    static constexpr std::uint32_t WEBSERVER_CHILD_TASK_STACK_SIZE = 1500U;
  private:
    static constexpr std::uint32_t WEBSERVER_LISTEN_BACKLOG = 25U;
  private:
    static constexpr std::uint32_t WEBSERVER_TASK_PRIORITY = 16U;
  private:
    static constexpr std::uint32_t WEBSERVER_TASK_STACK_SIZE = 576U;
};
