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

#include "EmwNetworkStack.hpp"
#include <cstdint>
#include <memory>

class EmwSlip final {

  private:
    enum class State : std::uint8_t {
      IDLE,
      CONTINUE,
      GOT_ESCAPE,
      END
    };

  public:
    EmwSlip(void) noexcept;
  public:
    static EmwNetworkStack::Buffer_t *InputByte(EmwNetworkStack::Buffer_t * const networkBufferPtr,
        const std::uint8_t data) noexcept;

  public:
    static void Reset(void) noexcept;

  public:
    static std::shared_ptr<std::uint8_t[]> Transfer(const std::uint8_t * const inputPtr,
        const std::uint16_t inputLength,
        std::uint16_t &outputLength) noexcept;
  public:
    static constexpr std::uint8_t START = 0xC0U;
  public:
    static constexpr std::uint8_t END = 0xD0U;
  public:
    static constexpr std::uint8_t ESCAPE = 0xDBU;
  public:
    static constexpr std::uint8_t ESCAPE_START = 0xDCU;
  public:
    static constexpr std::uint8_t ESCAPE_ES = 0xDDU;
  public:
    static constexpr std::uint8_t ESCAPE_END = 0xDEU;

  private:
    static std::uint32_t SlipIndex;
  private:
    static std::uint8_t *SlipBufferPtr;
  private:
    static EmwSlip::State StateValue;
};
