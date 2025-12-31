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
#if defined(EMW_USE_SPI_DMA)
#include "EmwIoHardware.hpp"
#include "emw_conf.hpp"


static EXTI_HandleTypeDef *getExtiFlow(void) noexcept;
static EXTI_HandleTypeDef *getExtiNotify(void) noexcept;


static EXTI_HandleTypeDef *getExtiFlow(void) noexcept
{
  static EXTI_HandleTypeDef external_interrupt =
  {EMW_FLOW_EXTI_IRQn, nullptr, nullptr};
  return &external_interrupt;
}

static EXTI_HandleTypeDef *getExtiNotify(void) noexcept
{
  static EXTI_HandleTypeDef external_interrupt =
  {EMW_NOTIFY_EXTI_IRQn, nullptr, nullptr};
  return &external_interrupt;
}

std::int32_t EmwIoHardware::Initialize(EmwIoSpi::Stm32Hw_s &configuration) noexcept
{
  configuration.hSpiPtr = &hSpi2;
  configuration.hNssPortPtr = EMW_NSS_GPIO_Port;
  configuration.nssPin = EMW_NSS_Pin;
  configuration.hExtiFlowPtr = getExtiFlow();
  configuration.hFlowPortPtr = EMW_FLOW_GPIO_Port;
  configuration.flowPin = EMW_FLOW_Pin;
  configuration.flowIrq = EXTI15_IRQn;
  configuration.hExtiNotifyPtr = getExtiNotify();
  configuration.hNotifyPortPtr = EMW_NOTIFY_GPIO_Port;
  configuration.notifyPin = EMW_NOTIFY_Pin;
  configuration.notifyIrq = EXTI14_IRQn;
  configuration.hResetPortPtr = EMW_RESET_GPIO_Port;
  configuration.resetPin = EMW_RESET_Pin;
  return 0;
}

void HAL_GPIO_EXTI_Rising_Callback(const uint16_t pin)
{
  switch (pin) {
    case (EMW_FLOW_Pin): {
        EXTI_HandleTypeDef *const p = getExtiFlow();
        if (p->RisingCallback != nullptr) {
          p->RisingCallback();
        }
        break;
      }
    case (EMW_NOTIFY_Pin): {
        EXTI_HandleTypeDef *const p = getExtiNotify();
        if (p->RisingCallback != nullptr) {
          p->RisingCallback();
        }
        break;
      }
    default: {
        break;
      }
  }
}

#endif /* EMW_USE_SPI_DMA */
