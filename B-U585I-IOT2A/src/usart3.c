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

UART_HandleTypeDef hUart3;

void InitializeUSART3(void)
{
  hUart3.Instance = USART3;
  hUart3.Init.BaudRate = 230400U;
  hUart3.Init.WordLength = UART_WORDLENGTH_8B;
  hUart3.Init.StopBits = UART_STOPBITS_1;
  hUart3.Init.Parity = UART_PARITY_NONE;
  hUart3.Init.Mode = UART_MODE_TX_RX;
  hUart3.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  hUart3.Init.OverSampling = UART_OVERSAMPLING_16;
  hUart3.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
  hUart3.Init.ClockPrescaler = UART_PRESCALER_DIV1;
  hUart3.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;

  if (HAL_UART_Init(&hUart3) != HAL_OK) {
    ErrorHandler();
  }

  if (HAL_UARTEx_SetTxFifoThreshold(&hUart3, UART_TXFIFO_THRESHOLD_1_8) != HAL_OK) {
    ErrorHandler();
  }

  if (HAL_UARTEx_SetRxFifoThreshold(&hUart3, UART_RXFIFO_THRESHOLD_1_8) != HAL_OK) {
    ErrorHandler();
  }

  if (HAL_UARTEx_DisableFifoMode(&hUart3) != HAL_OK) {
    ErrorHandler();
  }
}
