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
#include "AppLwipServices.hpp"
#include "lwip/sockets.h"
#include "lwip/ip_addr.h"
#include "lwip/netdb.h"
#include <cstdio>

int32_t AppLwipService::GetHostByName(struct sockaddr *sockAddressPtr, const char *nameStringPtr)
{
  int32_t status = -1;

  if (sockAddressPtr->sa_family == AF_INET6) {
    if (sizeof(struct sockaddr_storage) <= sockAddressPtr->sa_len) {
      struct addrinfo *hostinfo_ptr = nullptr;
      const struct addrinfo hints = {AI_PASSIVE, AF_INET6, SOCK_DGRAM, 0, 0, NULL, NULL, NULL};

      if (lwip_getaddrinfo(nameStringPtr, NULL, &hints, &hostinfo_ptr) == 0) {
        if (hostinfo_ptr->ai_family == AF_INET6) {
          struct sockaddr_in6 *const sock_addr_in6_ptr =
              reinterpret_cast<struct sockaddr_in6 *>(sockAddressPtr);

          memcpy(&sock_addr_in6_ptr->sin6_addr,
                 &(reinterpret_cast<struct sockaddr_in6 *>(hostinfo_ptr->ai_addr))->sin6_addr,
                 sizeof(sock_addr_in6_ptr->sin6_addr));
          status = 0;
        }
        lwip_freeaddrinfo(hostinfo_ptr);
      }
    }
  }
  else {
    if (sizeof(struct sockaddr_in) <= sockAddressPtr->sa_len) {
      struct addrinfo *hostinfo_ptr = nullptr;
      const struct addrinfo hints = {AI_PASSIVE, AF_INET, SOCK_DGRAM, 0, 0, NULL, NULL, NULL};

      if (lwip_getaddrinfo(nameStringPtr, NULL, &hints, &hostinfo_ptr) == 0) {
        if (hostinfo_ptr->ai_family == AF_INET) {
          const uint8_t length = sockAddressPtr->sa_len;
          struct sockaddr_in *const sock_addr_in_ptr = reinterpret_cast<struct sockaddr_in *>(sockAddressPtr);

          sock_addr_in_ptr->sin_len = length;
          sock_addr_in_ptr->sin_family = AF_INET;
          memcpy(&sock_addr_in_ptr->sin_addr,
                 &(reinterpret_cast<struct sockaddr_in *>(hostinfo_ptr->ai_addr))->sin_addr,
                 sizeof(sock_addr_in_ptr->sin_addr));
          status = 0;
        }
        lwip_freeaddrinfo(hostinfo_ptr);
      }
    }
  }
  return status;
}
