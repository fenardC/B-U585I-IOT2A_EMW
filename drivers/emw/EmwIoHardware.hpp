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

#if defined(COMPILATION_WITH_SPI)
#include "EmwIoSpi.hpp"
#endif /* COMPILATION_WITH_SPI */
#if defined(COMPILATION_WITH_UART)
#include "EmwIoUart.hpp"
#endif /* COMPILATION_WITH_UART */
#include <cstdint>

class EmwIoHardware final {
  private:
    EmwIoHardware(void) noexcept {}

#if defined(COMPILATION_WITH_SPI)
  public:
    static std::int32_t Initialize(EmwIoSpi::Stm32Hw_s &configuration) noexcept;
#endif /* COMPILATION_WITH_SPI */
#if defined(COMPILATION_WITH_UART)
  public:
    static std::int32_t Initialize(EmwIoUart::Stm32Hw_s &configuration) noexcept;
#endif /* COMPILATION_WITH_UART */
};
