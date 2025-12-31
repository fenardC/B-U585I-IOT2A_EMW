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
#include "EmwIoUart.hpp"
#include "EmwCoreHci.hpp"
#include "EmwIoHardware.hpp"
#include "EmwNetworkStack.hpp"
#include "EmwRtalInterface.hpp"
#include "EmwSlip.hpp"
#include "emw_conf.hpp"
#include <cinttypes>
#include <cstdint>
#include <cstring>

#if !defined(EMW_IO_DEBUG)
#define DEBUG_IO_LOG(...)
#define DEBUG_IO_WARNING(...)
#define DEBUG_PRINT(STRING, DATA, LENGTH)

#else
static void DebugPrint(const char *prefixStringPtr, const std::uint8_t *dataPtr,
                       const std::uint32_t dataLength)
{
  if (dataPtr != nullptr) {
    DEBUG_IO_LOG("%s[%" PRIu32 "]:\n", prefixStringPtr, dataLength)
    for (std::uint32_t i = 0U; i < dataLength; ++i) {
      DEBUG_IO_LOG(" %02x", dataPtr[i])
    }
    DEBUG_IO_LOG("\n")
  }
}
#define DEBUG_PRINT(STRING, DATA, LENGTH) DebugPrint((STRING), (DATA), (LENGTH));
#endif /* EMW_IO_DEBUG */

static constexpr std::uint8_t RX_BUFFER_COUNT = 8U;
static constexpr std::uint8_t RX_BUFFER_COUNT_MASK = RX_BUFFER_COUNT - 1U;
static constexpr std::uint16_t RX_BUFFER_SIZE = 128U;
static constexpr std::uint32_t UART_INTER_BYTE_TIMEOUT_MS = 50U;

struct RxBuffer_s {
  std::uint32_t writeIndex;
  std::uint32_t indexMax;
  volatile bool filled;
  std::uint8_t data[RX_BUFFER_SIZE];
};

static RxBuffer_s RxBuffers[RX_BUFFER_COUNT] {};

static bool IsRxWriteToReset = false;
static bool IsRxReadToReset = false;

static std::uint8_t RxByte;

#if defined(EMW_WITH_RTOS)
static EmwRtalInterface::Thread_t IoThread;
static volatile bool IoThreadQuitFlag;

static void IoThreadFunction(EmwRtalInterface::ThreadFunctionArgument_t argumentPtr) noexcept;
#endif /* EMW_WITH_RTOS */

static void IsrRxCallback(UART_HandleTypeDef *uartPtr) noexcept;
static void UartErrorCallback(UART_HandleTypeDef *uartPtr) noexcept;

static volatile std::uint32_t RxOverflowCount;



static void resetRxBuffers(void) noexcept
{
  for (RxBuffer_s &buffer : RxBuffers) {
    buffer.writeIndex = 0U;
    buffer.indexMax = RX_BUFFER_SIZE - 1;
    buffer.filled = false;
    memset(buffer.data, 0x00, RX_BUFFER_SIZE);
  }
  IsRxWriteToReset = true;
  IsRxReadToReset = true;
  RxOverflowCount = 0U;
}


EmwIoUart::EmwIoUart(void) noexcept
  : configuration()
{
  DEBUG_IO_LOG("\n EmwIoUart::EmwIoUart()<\n")
}

EmwIoUart::~EmwIoUart(void) noexcept
{
  this->stop();
  DEBUG_IO_LOG("\n EmwIoUart::~EmwIoUart()<\n")
}

void EmwIoUart::initializeImp(const EmwIoInterfaceTypes::InitializationMode mode) noexcept
{
  DEBUG_IO_LOG("\n [%6" PRIu32 "] EmwIoUart::initializeImp()>\n", HAL_GetTick())

  if (mode == EmwIoInterfaceTypes::eRESET) {
    const std::int32_t status = EmwIoHardware::Initialize(this->configuration);

    EmwRtalInterface::AssertAlways(status == 0);
    this->resetHardware();
  }
  else {
    this->start();
  }
  DEBUG_IO_LOG("\n [%6" PRIu32 "] EmwIoUart::initializeImp()<\n\n", HAL_GetTick())
}

static void IsrRxCallback(UART_HandleTypeDef *uartPtr) noexcept
{
  static std::uint32_t rx_buffers_current_write = 0U;
  const std::uint8_t rx_byte = RxByte;

  /* In case of hot restart of this IO. */
  if (IsRxWriteToReset) {
    rx_buffers_current_write = 0U;
    IsRxWriteToReset = false;
  }
  {
    RxBuffer_s &slot = RxBuffers[rx_buffers_current_write];
    const std::uint32_t write_index = slot.writeIndex;

    slot.data[write_index] = rx_byte;
    {
      const HAL_StatusTypeDef status = HAL_UART_Receive_IT(uartPtr, &RxByte, 1U);
      EmwRtalInterface::AssertAlways(status == HAL_OK);
    }

    if ((write_index == slot.indexMax) || (rx_byte == EmwSlip::END)) {
      rx_buffers_current_write = (rx_buffers_current_write + 1U) & RX_BUFFER_COUNT_MASK;
      RxBuffers[rx_buffers_current_write].writeIndex = 0U;
      EmwRtalInterface::AssertAlways(!RxBuffers[rx_buffers_current_write].filled);
      slot.filled = true;
    }
    else {
      slot.writeIndex = write_index + 1U;
    }
  }
}

static void UartErrorCallback(UART_HandleTypeDef *uartPtr) noexcept
{
  RxOverflowCount += 1;
  if ((uartPtr->RxState == HAL_UART_STATE_READY)
      && (HAL_UART_Receive_IT(uartPtr, &RxByte, 1U) != HAL_OK)) {
    RxOverflowCount += 1;
  }
}

void EmwIoUart::pollDataImp(const std::uint32_t timeoutInMs) noexcept
{
#if defined(EMW_NO_RTOS)
  this->processPollingDataImp(timeoutInMs);
#else
  static_cast<void>(timeoutInMs);
#endif /* EMW_NO_RTOS */
}

void EmwIoUart::processPollingDataImp(const std::uint32_t timeoutInMs) noexcept
{
  static std::uint32_t rx_buffers_current_read = 0U;
  static EmwNetworkStack::Buffer_t *network_buffer_ptr = nullptr;
  bool first_miss = true;

  static_cast<void>(timeoutInMs);

  if (IsRxReadToReset) {
    rx_buffers_current_read = 0U;
    IsRxReadToReset = false;
  }

  while (network_buffer_ptr == nullptr) {
#if defined(EMW_WITH_RTOS)
    if (IoThreadQuitFlag) {
      return;
    }
#endif /* EMW_WITH_RTOS */
    network_buffer_ptr = EmwNetworkStack::AllocBuffer();
    if (network_buffer_ptr == nullptr) {
#if defined(EMW_WITH_RTOS)
      /* Be cooperative. */
      EmwRtalInterface::DelayTicks(1U);
#endif /* EMW_WITH_RTOS */
      if (first_miss) {
        first_miss = false;
        DEBUG_IO_WARNING(" Running out of buffer for UART RX\n")
      }
    }
  }

  {
    RxBuffer_s &slot = RxBuffers[rx_buffers_current_read];

    if (slot.filled) {
      const std::uint32_t write_index = slot.writeIndex;
      std::uint32_t read_index = 0U;

      while (read_index <= write_index) {
        EmwNetworkStack::Buffer_t *const network_buffer_ready_ptr \
          = EmwSlip::InputByte(network_buffer_ptr, slot.data[read_index]);

        if (network_buffer_ready_ptr != nullptr) {
          DEBUG_PRINT("\n\nURX",
                      EmwNetworkStack::GetBufferPayload(network_buffer_ready_ptr),
                      EmwNetworkStack::GetBufferPayloadSize(network_buffer_ready_ptr))

          EmwCoreHci::Input(network_buffer_ready_ptr);
          network_buffer_ptr = nullptr;
        }
        read_index++;
      }
      slot.writeIndex = 0U;
      slot.filled = false;
      rx_buffers_current_read = (rx_buffers_current_read + 1U) & RX_BUFFER_COUNT_MASK;
    }
#if defined(EMW_WITH_RTOS)
    if (!IoThreadQuitFlag && !RxBuffers[rx_buffers_current_read].filled) {
      EmwRtalInterface::DelayTicks(1U);
    }
    if (IoThreadQuitFlag && (network_buffer_ptr != nullptr)) {
      EmwNetworkStack::FreeBuffer(network_buffer_ptr);
      network_buffer_ptr = nullptr;
    }
#endif /* EMW_WITH_RTOS */
  }
}

std::uint16_t EmwIoUart::sendImp(const std::uint8_t *const dataPtr,
                                 const std::uint16_t dataLength) noexcept
{
  uint16_t sent;

  DEBUG_IO_LOG("\n EmwIoUart::sendImp()> %" PRIu32 "\n\n", static_cast<std::uint32_t>(dataLength))

  if ((dataPtr == nullptr) || (dataLength == 0U)) {
    return 0U;
  }
  DEBUG_PRINT("UTX", dataPtr, static_cast<std::uint32_t>(dataLength));

  {
    const HAL_StatusTypeDef status = HAL_UART_Transmit(this->configuration.hUartPtr,
                                     const_cast<std::uint8_t *>(dataPtr), dataLength,
                                     EmwIoUart::UART_TRANSMIT_TIMEOUT_MS);
    if (status != HAL_OK) {
      DRIVER_ERROR_VERBOSE(" UART transmit failed\n")
      return 0U;
    }
    sent = dataLength;
  }
  DEBUG_IO_LOG("\n EmwIoUart::sendImp()< %" PRIu32 "\n\n", static_cast<std::uint32_t>(sent))
  return sent;
}

std::int8_t EmwIoUart::unInitializeImp(void) noexcept
{
  this->stop();
  return 0;
}

void EmwIoUart::resetHardware(void) const noexcept
{
  DEBUG_IO_LOG("\n [%6" PRIu32 "] EmwIoUart::resetHardware()>\n", HAL_GetTick())

  HAL_GPIO_WritePin(this->configuration.hResetPortPtr, this->configuration.resetPin,
                    GPIO_PIN_RESET);
  HAL_Delay(100U);
  HAL_GPIO_WritePin(this->configuration.hResetPortPtr, this->configuration.resetPin, GPIO_PIN_SET);
  HAL_Delay(1200U);
  DEBUG_IO_LOG("\n [%6" PRIu32 "] EmwIoUart::resetHardware()<\n\n", HAL_GetTick())
}

void EmwIoUart::start(void) noexcept
{
  resetRxBuffers();
  EmwSlip::Reset();

#if defined(EMW_WITH_RTOS)
  {
    static const char io_thread_name[] = {"EMW-UART_SLIP_Thread"};
    IoThreadQuitFlag = false;
    const EmwRtalInterface::Status thread_status \
      = EmwRtalInterface::CreateThread(IoThread, io_thread_name, IoThreadFunction, this,
                                       EMW_IO_UART_THREAD_STACK_SIZE, EMW_IO_UART_THREAD_PRIORITY);
    EmwRtalInterface::AssertAlways(thread_status == EmwRtalInterface::eOK);
    /* Be cooperative. */
    EmwRtalInterface::DelayTicks(1U);
  }
#endif /* EMW_WITH_RTOS */
  {
    const HAL_StatusTypeDef status = HAL_UART_RegisterCallback(this->configuration.hUartPtr,
                                     HAL_UART_ERROR_CB_ID, UartErrorCallback);
    EmwRtalInterface::AssertAlways(status == HAL_OK);
  }
  {
    const HAL_StatusTypeDef status = HAL_UART_RegisterCallback(this->configuration.hUartPtr,
                                     HAL_UART_RX_COMPLETE_CB_ID, IsrRxCallback);
    EmwRtalInterface::AssertAlways(status == HAL_OK);
  }
  {
    const HAL_StatusTypeDef status = HAL_UART_Receive_IT(this->configuration.hUartPtr, &RxByte, 1U);
    EmwRtalInterface::AssertAlways(status == HAL_OK);
  }

  DEBUG_IO_LOG("\n [%6" PRIu32 "] EmwIoUart::start()<\n\n", HAL_GetTick())
}

void EmwIoUart::stop(void) noexcept
{
  DEBUG_IO_LOG("\n EmwIoUart::stop()>\n")

  static_cast<void>(HAL_UART_Abort_IT(this->configuration.hUartPtr));

#if defined(EMW_WITH_RTOS)
  if (IoThread != nullptr) {
    IoThreadQuitFlag = true;
    while (IoThreadQuitFlag) {
      EmwRtalInterface::DelayTicks(50U);
    }

    EmwRtalInterface::TerminateThread(IoThread);
    EmwRtalInterface::DelayTicks(1U);
  }
#endif /* EMW_WITH_RTOS */

  DEBUG_IO_LOG("\n EmwIoUart::stop()<\n\n")
}


#if defined(EMW_WITH_RTOS)
static void IoThreadFunction(const EmwRtalInterface::ThreadFunctionArgument_t argumentPtr) noexcept
{
#if defined(EMW_IO_DEBUG)
  std::setbuf(stdout, nullptr);
  DEBUG_IO_LOG("\n [%6" PRIu32 "] IoThreadFunction()>\n", HAL_GetTick())
#endif /* EMW_IO_DEBUG */
  {
    EmwIoUart *const THIS = static_cast<EmwIoUart *>(const_cast<void *>(argumentPtr));

    while (!IoThreadQuitFlag) {
      THIS->processPollingData(UART_INTER_BYTE_TIMEOUT_MS);
    }
    EmwSlip::Reset();
    IoThreadQuitFlag = false;
    EmwRtalInterface::ExitThread();
  }
}
#endif /* EMW_WITH_RTOS */

#endif /* EMW_USE_UART_SLIP */
