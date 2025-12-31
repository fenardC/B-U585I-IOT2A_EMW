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
#include "EmwAddress.hpp"
#include <cstddef>
#include <cstdlib>
#include <limits>

static bool IsDigit(const std::uint8_t byte);
static bool IsHexaDigit(const std::uint8_t byte);
static bool IsLower(const std::uint8_t byte);
static bool IsSpace(const std::uint8_t byte);
static char ToDecimalChar(const std::uint8_t halfByte);
static bool ParseIpv4DottedQuad(const char *const addressStringPtr, std::uint32_t &address) noexcept;


int32_t EmwAddress::AsciiToNetwork(const char *addressStringPtr, EmwAddress::IpAddr_t &address) noexcept
{
  if (addressStringPtr == nullptr) {
    return 0;
  }

  std::uint32_t val = 0U;
  std::uint32_t base;
  const char *char_ptr = addressStringPtr;
  std::uint8_t byte_in_string;
  std::uint32_t parts[4] = {0U, 0U, 0U, 0U};
  const std::uint32_t *const parts_end_ptr = &parts[3];
  std::uint32_t *parts_ptr = parts;
  std::int32_t status = 1;
  bool done = false;

  byte_in_string = static_cast<std::uint8_t>(*char_ptr);
  for (;;) {
    /**
      * Collect number up to ``.''.
      * Values are specified as for C:
      * 0x=hex, 0=octal, 1-9=decimal.
      */
    if (done) {
      break;
    }
    if (!IsDigit(byte_in_string)) {
      status = 0;
      done = true;
    }
    else {
      val = 0U;
      base = 10U;
      if (byte_in_string == '0') {
        ++char_ptr;
        byte_in_string = static_cast<std::uint8_t>(*char_ptr);
        if ((byte_in_string == 'x') || (byte_in_string == 'X')) {
          base = 16U;
          ++char_ptr;
          byte_in_string = static_cast<std::uint8_t>(*char_ptr);
        }
        else {
          base = 8U;
        }
      }
      if ((base == 16U) && !IsHexaDigit(byte_in_string)) {
        status = 0;
        done = true;
      }
      for (;;) {
        if (done) {
          break;
        }
        if (IsDigit(byte_in_string)) {
          const std::uint32_t digit = byte_in_string - '0';
          if ((digit >= base) || (val > ((std::numeric_limits<std::uint32_t>::max() - digit) / base))) {
            status = 0;
            done = true;
            break;
          }
          val = (val * base) + digit;
          ++char_ptr;
          byte_in_string = static_cast<std::uint8_t>(*char_ptr);
        }
        else if ((base == 16U) && IsHexaDigit(byte_in_string)) {
          const std::uint32_t digit = byte_in_string + 10U - ((IsLower(byte_in_string)) ? 'a' : 'A');
          if (val > ((std::numeric_limits<std::uint32_t>::max() - digit) / 16U)) {
            status = 0;
            done = true;
            break;
          }
          val = (val * 16U) + digit;
          ++char_ptr;
          byte_in_string = static_cast<std::uint8_t>(*char_ptr);
        }
        else {
          break;
        }
      }
      if (byte_in_string == '.') {
        /**
          * Internet format:
          *  a.b.c.d
          *  a.b.c   (with c treated as 16 bits)
          *  a.b (with b treated as 24 bits)
          */
        if ((val > 0xffU) || (parts_ptr >= parts_end_ptr)) {
          status = 0;
          done = true;
        }
        else {
          *parts_ptr = val;
          parts_ptr++;
          ++char_ptr;
          byte_in_string = static_cast<std::uint8_t>(*char_ptr);
        }
      }
      else {
        done = true;
      }
    }
  }
  while ((byte_in_string != '\0') && IsSpace(byte_in_string)) {
    ++char_ptr;
    byte_in_string = static_cast<std::uint8_t>(*char_ptr);
  }
  if ((byte_in_string != '\0') || (status == 0)) {
    status = 0;
  }
  else {
    switch (static_cast<ptrdiff_t>(parts_ptr - parts) + 1) {
      case 0: {
          status = 0; /* initial non digit */
          break;
        }
      case 1: { /* a -- 32 bits */
          break;
        }
      case 2: { /* a.b -- 8.24 bits */
          if (val > 0xffffffUL) {
            status = 0;
          }
          val |= parts[0] << 24;
          break;
        }
      case 3: { /* a.b.c -- 8.8.16 bits */
          if (val > 0xffffU) {
            status = 0;
            break;
          }
          val |= (parts[0] << 24) | (parts[1] << 16);
          break;
        }
      case 4: { /* a.b.c.d -- 8.8.8.8 bits */
          if (val > 0xffU) {
            status = 0;
            break;
          }
          val |= (parts[0] << 24) | (parts[1] << 16) | (parts[2] << 8);
          break;
        }
      default: {
          status = 0;
          break;
        }
    }
  }
  if (status == 1) {
    address.addr = EmwAddress::HostToNetworkLong(val);
  }
  return status;
}

std::int32_t EmwAddress::AsciiToNetwork(const char *addressStringPtr, EmwAddress::Ip6Addr_t &address) noexcept
{
  if ((addressStringPtr == nullptr) || (*addressStringPtr == '\0')) {
    return 0;
  }

  std::uint16_t blocks[8] = {};
  std::uint32_t block_count = 0U;
  std::int32_t compression_index = -1;
  bool has_colon = false;
  const char *cursor = addressStringPtr;

  if (*cursor == ':') {
    if (cursor[1] != ':') {
      return 0;
    }
    compression_index = 0;
    has_colon = true;
    cursor += 2;
  }

  while (*cursor != '\0') {
    if (block_count >= 8U) {
      return 0;
    }

    const char *const token_start = cursor;
    const char *token_end = cursor;
    while ((*token_end != '\0') && (*token_end != ':')) {
      if (*token_end == '.') {
        std::uint32_t ipv4_address;
        if (!has_colon || (block_count > 6U)
            || !ParseIpv4DottedQuad(token_start, ipv4_address)) {
          return 0;
        }
        blocks[block_count++] = static_cast<std::uint16_t>(ipv4_address >> 16);
        blocks[block_count++] = static_cast<std::uint16_t>(ipv4_address);
        cursor = token_end;
        while (*cursor != '\0') {
          if (*cursor == ':') {
            return 0;
          }
          ++cursor;
        }
        break;
      }
      ++token_end;
    }
    if (*cursor == '\0') {
      break;
    }
    if (*token_start == '\0') {
      return 0;
    }

    std::uint32_t block_value = 0U;
    std::uint32_t digit_count = 0U;
    while (cursor < token_end) {
      const std::uint8_t byte = static_cast<std::uint8_t>(*cursor);
      if (!IsHexaDigit(byte) || (digit_count >= 4U)) {
        return 0;
      }
      const std::uint32_t digit = IsDigit(byte) ? (byte - '0')
                                  : (10U + (IsLower(byte) ? byte - 'a' : byte - 'A'));
      block_value = (block_value << 4) | digit;
      ++digit_count;
      ++cursor;
    }
    if (digit_count == 0U) {
      return 0;
    }
    blocks[block_count++] = static_cast<std::uint16_t>(block_value);

    if (*cursor == ':') {
      has_colon = true;
      if (cursor[1] == ':') {
        if (compression_index >= 0) {
          return 0;
        }
        compression_index = static_cast<std::int32_t>(block_count);
        cursor += 2;
        if (*cursor == '\0') {
          break;
        }
      }
      else {
        ++cursor;
        if (*cursor == '\0') {
          return 0;
        }
      }
    }
    else if (*cursor != '\0') {
      return 0;
    }
  }

  if (compression_index >= 0) {
    if (block_count >= 8U) {
      return 0;
    }
    const std::uint32_t trailing_block_count = block_count - static_cast<std::uint32_t>(compression_index);
    for (std::uint32_t i = trailing_block_count; i > 0U; --i) {
      blocks[static_cast<std::uint32_t>(compression_index) + 8U - block_count + i - 1U]
        = blocks[static_cast<std::uint32_t>(compression_index) + i - 1U];
    }
    const std::uint32_t zero_count = 8U - block_count;
    for (std::uint32_t i = 0U; i < zero_count; ++i) {
      blocks[static_cast<std::uint32_t>(compression_index) + i] = 0U;
    }
    block_count = 8U;
  }
  if (block_count != 8U) {
    return 0;
  }

  for (std::uint32_t i = 0U; i < 4U; ++i) {
    address.addr[i] = EmwAddress::HostToNetworkLong(
                        (static_cast<std::uint32_t>(blocks[i * 2U]) << 16) | blocks[i * 2U + 1U]);
  }
  address.zone = 0U;
  return 1;
}

char *EmwAddress::NetworkToAscii(const EmwAddress::IpAddr_t &address, char (&addressString)[16]) noexcept
{
  const std::size_t address_string_size = 16;
  const std::uint8_t ip_addr_bytes[4] = {
    static_cast<std::uint8_t>(address.addr & 0x000000FFU),
    static_cast<std::uint8_t>((address.addr & 0x0000FF00U) >> 8),
    static_cast<std::uint8_t>((address.addr & 0x00FF0000U) >> 16),
    static_cast<std::uint8_t>((address.addr & 0xFF000000U) >> 24)
  };
  std::size_t pos = 0U;

  for (std::uint8_t i = 0U; i < 4U; ++i) {
    const std::uint8_t working_byte = ip_addr_bytes[i];
    const std::uint8_t hundreds = working_byte / 100U;
    const std::uint8_t tens = (working_byte / 10U) % 10U;
    const std::uint8_t ones = working_byte % 10U;
    const std::uint8_t mask2 = (hundreds != 0U);
    const std::uint8_t mask1 = mask2 | (tens != 0U);

    if ((mask2 != 0U) && (pos < (address_string_size - 1U))) {
      addressString[pos] = static_cast<char>('0' + hundreds);
      pos++;
    }
    if ((mask1 != 0U) && (pos < (address_string_size - 1U))) {
      addressString[pos] = static_cast<char>('0' + tens);
      pos++;
    }
    if (pos < (address_string_size - 1U)) {
      addressString[pos] = static_cast<char>('0' + ones);
      pos++;
    }
    if ((i < 3U) && (pos < (address_string_size - 1U))) {
      addressString[pos] = '.';
      pos++;
    }
  }

  addressString[(pos < address_string_size) ? pos : (address_string_size - 1U)] = '\0';
  return addressString;
}

char *EmwAddress::NetworkToAscii(const EmwAddress::Ip6Addr_t &address, char (&addressString)[40]) noexcept
{
  const std::size_t address_string_size = 40;
  std::uint32_t current_block_index;
  std::uint32_t next_block_value;
  std::uint8_t zero_flag;
  std::uint8_t empty_block_flag = 0U;
  std::uint32_t length = 0U;

  for (current_block_index = 0U; current_block_index < 8U; current_block_index++) {
    std::uint32_t current_block_value = EmwAddress::HostToNetworkLong(address.addr[current_block_index >> 1]);
    if ((current_block_index & 0x1) == 0U) {
      current_block_value = current_block_value >> 16;
    }
    current_block_value &= 0x0000FFFF;
    if (current_block_value == 0U) {
      if ((current_block_index == 7U) && (empty_block_flag == 1U)) {
        addressString[length++] = ':';
        if (length >= address_string_size) {
          return nullptr;
        }
        break;
      }
      if ((empty_block_flag == 0U) && (current_block_index < 7U)) {
        next_block_value = EmwAddress::HostToNetworkLong(address.addr[(current_block_index + 1) >> 1]);
        if ((current_block_index & 0x1U) == 0x01U) {
          next_block_value = next_block_value >> 16;
        }
        next_block_value &= 0x0000FFFFU;
        if (next_block_value == 0U) {
          empty_block_flag = 1U;
          addressString[length++] = ':';
          if (length >= address_string_size) {
            return nullptr;
          }
          continue;
        }
      }
      else if (empty_block_flag == 1U) {
        continue;
      }
    }
    else if (empty_block_flag == 1U) {
      empty_block_flag = 2U;
    }
    if (current_block_index > 0U) {
      addressString[length++] = ':';
      if (length >= address_string_size) {
        return nullptr;
      }
    }
    if ((current_block_value & 0xF000U) == 0U) {
      zero_flag = 1;
    }
    else {
      addressString[length++] = ToDecimalChar(((current_block_value & 0xF000U) >> 12));
      zero_flag = 0U;
      if (length >= address_string_size) {
        return nullptr;
      }
    }
    if (((current_block_value & 0x0F00U) == 0U) && (zero_flag)) {
    }
    else {
      addressString[length++] = ToDecimalChar(((current_block_value & 0x0F00U) >> 8));
      zero_flag = 0U;
      if (length >= address_string_size) {
        return nullptr;
      }
    }
    if (((current_block_value & 0xF0U) == 0U) && (zero_flag)) {
    }
    else {
      addressString[length++] = ToDecimalChar(((current_block_value & 0x00F0U) >> 4));
      zero_flag = 0U;
      if (length >= address_string_size) {
        return nullptr;
      }
    }
    addressString[length++] = ToDecimalChar((current_block_value & 0x000FU));
    if (length >= address_string_size) {
      return nullptr;
    }
  }
  if (length < address_string_size) {
    addressString[length] = '\0';
  }
  else {
    addressString[address_string_size - 1U] = '\0';
  }
  return addressString;
}

uint32_t EmwAddress::HostToNetworkLong(const std::uint32_t hostLong)
{
  return (((static_cast<std::uint32_t>(hostLong) & 0xFF000000U) >> 24) | \
          ((static_cast<std::uint32_t>(hostLong) & 0x00FF0000U) >> 8) | \
          ((static_cast<std::uint32_t>(hostLong) & 0x0000FF00U) << 8) | \
          ((static_cast<std::uint32_t>(hostLong) & 0x000000FFU) << 24));
}

static bool IsDigit(const std::uint8_t byte)
{
  return (byte >= '0') && (byte <= '9');
}

static bool ParseIpv4DottedQuad(const char *const addressStringPtr, std::uint32_t &address) noexcept
{
  if (addressStringPtr == nullptr) {
    return false;
  }

  std::uint32_t parts[4] = {};
  const char *cursor = addressStringPtr;
  for (std::uint32_t i = 0U; i < 4U; ++i) {
    if (!IsDigit(static_cast<std::uint8_t>(*cursor))) {
      return false;
    }
    do {
      const std::uint32_t digit = static_cast<std::uint32_t>(*cursor - '0');
      if ((parts[i] > ((0xffU - digit) / 10U))) {
        return false;
      }
      parts[i] = (parts[i] * 10U) + digit;
      ++cursor;
    }
    while (IsDigit(static_cast<std::uint8_t>(*cursor)));

    if (i < 3U) {
      if (*cursor != '.') {
        return false;
      }
      ++cursor;
    }
  }
  if (*cursor != '\0') {
    return false;
  }

  address = (parts[0] << 24) | (parts[1] << 16) | (parts[2] << 8) | parts[3];
  return true;
}

static bool IsHexaDigit(const std::uint8_t byte)
{
  return ((byte >= '0') && (byte <= '9'))
         || ((byte >= 'a') && (byte <= 'f'))
         || ((byte >= 'A') && (byte <= 'F'));
}

static bool IsLower(const std::uint8_t byte)
{
  return (byte >= 'a') && (byte <= 'z');
}

static bool IsSpace(const std::uint8_t byte)
{
  return (byte == ' ') || (byte == '\f')
         || (byte == '\n') || (byte == '\r')
         || (byte == '\t') || (byte == '\v');
}

static char ToDecimalChar(const std::uint8_t halfByte)
{
  return (halfByte < 10) ? ('0' + halfByte) : ('A' + halfByte - 10);
}
