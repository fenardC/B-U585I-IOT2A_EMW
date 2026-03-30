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
#include "usart3.h"
#include "main.hpp"

void InitializeUSART3_Msp(void)
{
  GPIO_InitTypeDef configuration = {0};
  RCC_PeriphCLKInitTypeDef PeriphClkInit = {0};

  PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_USART3;
  PeriphClkInit.Usart3ClockSelection = RCC_USART3CLKSOURCE_PCLK1;

  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK) {
    ErrorHandler();
  }

  __HAL_RCC_USART3_CLK_ENABLE();
  __HAL_RCC_GPIOD_CLK_ENABLE();
  configuration.Pin = GPIO_PIN_8 | GPIO_PIN_9;
  configuration.Mode = GPIO_MODE_AF_PP;
  configuration.Pull = GPIO_NOPULL;
  configuration.Speed = GPIO_SPEED_FREQ_LOW;
  configuration.Alternate = GPIO_AF7_USART3;
  HAL_GPIO_Init(GPIOD, &configuration);
  /* Priority 1 is above FreeRTOS's syscall threshold of 2; the ISR uses no RTOS API. */
  HAL_NVIC_SetPriority(USART3_IRQn, 1U, 0U);
  HAL_NVIC_EnableIRQ(USART3_IRQn);
}

void DeInitializeUSART3_Msp(void)
{
  HAL_NVIC_DisableIRQ(USART3_IRQn);
  __HAL_RCC_USART3_CLK_DISABLE();
  HAL_GPIO_DeInit(GPIOD, GPIO_PIN_8 | GPIO_PIN_9);
}
