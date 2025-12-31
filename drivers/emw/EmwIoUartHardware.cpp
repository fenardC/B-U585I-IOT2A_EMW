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
#include "EmwIoInterface.hpp"
#if defined(EMW_USE_UART_SLIP)
#include "EmwIoHardware.hpp"
#include "emw_conf.hpp"

std::int32_t EmwIoHardware::Initialize(EmwIoUart::Stm32Hw_s &configuration) noexcept
{
  configuration.hUartPtr = &hUart3;
  configuration.hResetPortPtr = EMW_RESET_GPIO_Port;
  configuration.resetPin = EMW_RESET_Pin;
  return 0;
}
#endif /* EMW_USE_UART_SLIP */
