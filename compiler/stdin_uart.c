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
#include "stdio_uart.h"
#include <stdint.h>
#include <string.h>
#include "usart1.h"
/* #include "stm32u5xx_hal_uart.h" */

static char UartBuffer[0x40];
static volatile uint32_t UartBufferReadIdx = 0;
static volatile uint32_t UartBufferWriteIdx = 0;

static inline char CharFromUartBuffer(void);
static void StdinUartRxComplete(UART_HandleTypeDef *uartPtr);
static void UartErrorCallback(UART_HandleTypeDef *uartPtr);

int InitializeStdinWithUart(void)
{
  memset(UartBuffer, 0, sizeof(UartBuffer));
  UartBufferWriteIdx = 0;
  UartBufferReadIdx = 0;

  (void) HAL_UART_RegisterCallback(&hUart1,
                                   HAL_UART_ERROR_CB_ID,
                                   UartErrorCallback);
  (void) HAL_UART_RegisterCallback(&hUart1,
                                   HAL_UART_RX_COMPLETE_CB_ID,
                                   StdinUartRxComplete);
  (void) HAL_UART_Receive_IT(&hUart1, (uint8_t *)&UartBuffer[0], 1U);
  return 0;
}

int ReinitializeStdinWithUart(void)
{
  memset(UartBuffer, 0, sizeof(UartBuffer));
  UartBufferWriteIdx = 0;
  UartBufferReadIdx = 0;

  (void) HAL_UART_Receive_IT(&hUart1, (uint8_t *)&UartBuffer[0], 1U);
  return 0;
}

char io_getchar(void)
{
  const char ch = CharFromUartBuffer();
  return ch;
}

static inline char CharFromUartBuffer(void)
{
  char ch = 0;

  if (UartBufferWriteIdx != UartBufferReadIdx) {
    ch = UartBuffer[UartBufferReadIdx];
    UartBufferReadIdx++;
    UartBufferReadIdx &= 0x0000003F;
  }
  return ch;
}

static void StdinUartRxComplete(UART_HandleTypeDef *uartPtr)
{
  UartBufferWriteIdx++;
  UartBufferWriteIdx &= 0x0000003F;
  (void) HAL_UART_Receive_IT(uartPtr, (uint8_t *)&UartBuffer[UartBufferWriteIdx], 1U);
}

static void UartErrorCallback(UART_HandleTypeDef *uartPtr)
{
  if ((uartPtr->RxState == HAL_UART_STATE_READY)
      && (HAL_UART_Receive_IT(uartPtr, (uint8_t *)&UartBuffer[UartBufferWriteIdx], 1U) != HAL_OK)) {
  }
}
