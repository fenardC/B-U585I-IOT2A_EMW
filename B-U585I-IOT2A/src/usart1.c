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
#include "usart1.h"
#include "main.hpp"

UART_HandleTypeDef hUart1;

void InitializeUSART1(void)
{
  hUart1.Instance = USART1;
  hUart1.Init.BaudRate = 115200U;
  hUart1.Init.WordLength = UART_WORDLENGTH_8B;
  hUart1.Init.StopBits = UART_STOPBITS_1;
  hUart1.Init.Parity = UART_PARITY_NONE;
  hUart1.Init.Mode = UART_MODE_TX_RX;
  hUart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  hUart1.Init.OverSampling = UART_OVERSAMPLING_16;
  hUart1.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
  hUart1.Init.ClockPrescaler = UART_PRESCALER_DIV1;
  hUart1.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;

  if (HAL_UART_Init(&hUart1) != HAL_OK) {
    ErrorHandler();
  }

  if (HAL_UARTEx_SetTxFifoThreshold(&hUart1, UART_TXFIFO_THRESHOLD_1_8) != HAL_OK) {
    ErrorHandler();
  }

  if (HAL_UARTEx_SetRxFifoThreshold(&hUart1, UART_RXFIFO_THRESHOLD_1_8) != HAL_OK) {
    ErrorHandler();
  }

  if (HAL_UARTEx_DisableFifoMode(&hUart1) != HAL_OK) {
    ErrorHandler();
  }
}
