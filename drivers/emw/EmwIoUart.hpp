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

#include "EmwIoInterface.hpp"
#include "stm32u5xx_hal.h"
#include <cstdint>

class EmwIoUart final : public EmwIoInterface<EmwIoUart> {
  public:
    EmwIoUart(void) noexcept;
  public:
    ~EmwIoUart(void) noexcept override;
  public:
    void initializeImp(EmwIoInterfaceTypes::InitializationMode mode) noexcept;
  public:
    void pollDataImp(std::uint32_t timeoutInMs) noexcept;
  public:
    void processPollingDataImp(std::uint32_t timeoutInMs) noexcept;
  public:
    std::uint16_t sendImp(const std::uint8_t *dataPtr, std::uint16_t dataLength) noexcept;
  public:
    std::int8_t unInitializeImp(void) noexcept;

  public:
    struct Stm32Hw_s {
      UART_HandleTypeDef *hUartPtr {};
      GPIO_TypeDef *hResetPortPtr {};
      std::uint16_t resetPin {};
    };

  private:
    void resetHardware(void) const noexcept;
  private:
    void start(void) noexcept;
  private:
    void stop(void) noexcept;

  private:
    struct Stm32Hw_s configuration;
  private:
    static constexpr std::uint32_t UART_TRANSMIT_TIMEOUT_MS = 2000U;
};
