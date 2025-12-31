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
#include "EmwCoreHci.hpp"
#include "EmwIoInterface.hpp"
#if defined(EMW_USE_SPI_DMA)
#include "EmwIoSpi.hpp"
#elif defined(EMW_USE_UART_SLIP)
#include "EmwIoUart.hpp"
#include "EmwSlip.hpp"
#endif /* EMW_USE_SPI_DMA) */
#include "emw_conf.hpp"
#include <cinttypes>
#include <cstddef>
#include <cstdint>
#include <memory>

#if !defined(EMW_HCI_DEBUG)
#define DEBUG_HCI_LOG(...)
#endif /* EMW_HCI_DEBUG */

void EmwCoreHci::Free(EmwNetworkStack::Buffer_t *const networkBufferPtr) noexcept
{
  if (networkBufferPtr != nullptr) {
    EmwNetworkStack::FreeBuffer(networkBufferPtr);
  }
}

void EmwCoreHci::Initialize(void) noexcept
{
  DEBUG_HCI_LOG("\n[%6" PRIu32 "] EmwCoreHci::Initialize()>\n", HAL_GetTick())

  EmwCoreHci::Io.initialize(EmwIoInterfaceTypes::eINITIALIZE);
  {
    static const char network_packet_fifo_name[] = {"EMW-HciNetworkPacketFifo"};
    const EmwRtalInterface::Status os_status =
      EmwRtalInterface::CreateMessageQueue(EmwCoreHci::NetworkPacketFifo,
                                           network_packet_fifo_name, EMW_HCI_MAX_RX_BUFFER_COUNT);
    EmwRtalInterface::AssertAlways(os_status == EmwRtalInterface::eOK);
  }
#if defined(EMW_NO_RTOS) && defined(EMW_USE_SPI_DMA)
  {
    /**
      * The PollData() will be called when the caller enters
      * the getMessageQueue() operation.
      * It performs polling as the dedicated thread can do when using a RTOS.
      */
    EmwRtalInterface::AddMessageQueueHook(EmwCoreHci::NetworkPacketFifo,
                                          EmwIoInterface<EmwIoSpi>::PollData, &EmwCoreHci::Io, nullptr);
  }
#endif /* EMW_NO_RTOS && EMW_USE_SPI_DMA */
#if defined(EMW_NO_RTOS) && defined(EMW_USE_UART_SLIP)
  {
    EmwRtalInterface::AddMessageQueueHook(EmwCoreHci::NetworkPacketFifo,
                                          EmwIoInterface<EmwIoUart>::PollData, &EmwCoreHci::Io, nullptr);
  }
#endif /* EMW_NO_RTOS && EMW_USE_UART_SLIP */
  DEBUG_HCI_LOG("\n[%6" PRIu32 "] EmwCoreHci::Initialize()<\n", HAL_GetTick())
}

void EmwCoreHci::Input(EmwNetworkStack::Buffer_t *const networkBufferPtr) noexcept
{
  if (networkBufferPtr != nullptr) {
    std::uint32_t buffer_payload_size;
    const std::uint8_t *const buffer_payload_ptr \
      = EmwNetworkStack::GetBufferPayload(networkBufferPtr, buffer_payload_size);

    DEBUG_HCI_LOG("\n EmwCoreHci::Input(): %" PRIu32 "\n", buffer_payload_size)

    if ((buffer_payload_ptr != nullptr) && (buffer_payload_size > 0U)) {
#if 0
      for (uint32_t i = 0; i < buffer_payload_size; i++) {
        DEBUG_HCI_LOG("%02" PRIx32 " ", static_cast<std::uint32_t>(*(buffer_payload_ptr + i)))
      }
#endif /* 0 */
      if (EmwRtalInterface::PutMessageQueue(EmwCoreHci::NetworkPacketFifo, networkBufferPtr,
                                            EMW_RTAL_TIMEOUT_FOREVER) != EmwRtalInterface::eOK) {
        DRIVER_ERROR_VERBOSE("HCI push input queue error!\n")
        EmwNetworkStack::FreeBuffer(networkBufferPtr);
      }
      else {
        DEBUG_HCI_LOG("\n EmwCoreHci::Input(): input length %" PRIu32 "\n", buffer_payload_size)
        EMW_STATS_INCREMENT(fifoIn)
      }
    }
  }
}

EmwNetworkStack::Buffer_t *EmwCoreHci::Receive(const std::uint32_t timeoutInMs) noexcept
{
  EmwNetworkStack::Buffer_t *network_buffer_ptr = nullptr;
  const void *message_ptr = nullptr;
  const EmwRtalInterface::Status os_status \
    = EmwRtalInterface::GetMessageQueue(EmwCoreHci::NetworkPacketFifo, timeoutInMs, message_ptr);

  if ((os_status == EmwRtalInterface::eOK) && (message_ptr != nullptr)) {
    network_buffer_ptr = reinterpret_cast<EmwNetworkStack::Buffer_t *>(const_cast<void*>(message_ptr));
    EMW_STATS_INCREMENT(fifoOut)
#if 0
    {
      const std::uint32_t length = EmwNetworkStack::GetBufferPayloadSize(network_buffer_ptr);
      DEBUG_HCI_LOG("\n EmwCoreHci::Receive(): %p %" PRIu32 "\n",
                    static_cast<const void *>(network_buffer_ptr), length)
    }
#endif /* 0 */
  }
  return network_buffer_ptr;
}

void EmwCoreHci::ResetIo(void) noexcept
{
  DEBUG_HCI_LOG("\n[%6" PRIu32 "] EmwCoreHci::ResetIo()>\n", HAL_GetTick())

  EmwCoreHci::Io.initialize(EmwIoInterfaceTypes::eRESET);
  DEBUG_HCI_LOG("\n[%6" PRIu32 "] EmwCoreHci::ResetIo()<\n", HAL_GetTick())
}

std::int32_t EmwCoreHci::Send(const std::uint8_t *const payloadPtr,
                              const std::uint16_t payloadLength) noexcept
{
  std::int32_t status = 0;

#if defined(EMW_USE_SPI_DMA)
  {
    const std::uint16_t sent = EmwCoreHci::Io.send(payloadPtr, payloadLength);

    if (payloadLength != sent) {
      DEBUG_HCI_LOG(" EmwCoreHci::Send(): ERROR sent= %" PRIu32 "!\n", static_cast<std::uint32_t>(sent))
      DRIVER_ERROR_VERBOSE("HCI output (SPI DMA) error!\n")
      status = -1;
    }
  }
#elif defined(EMW_USE_UART_SLIP)
  {
    std::uint16_t slip_length = 0U;
    const std::shared_ptr<std::uint8_t[]> slip_frame_buffer
      = EmwSlip::Transfer(payloadPtr, payloadLength, slip_length);

    if ((slip_frame_buffer != nullptr) && (slip_length > 0U)) {
      const std::uint16_t sent = EmwCoreHci::Io.send(slip_frame_buffer.get(), slip_length);

      if (slip_length != sent) {
        DEBUG_HCI_LOG(" EmwCoreHci::Send(): ERROR sent= %" PRIu32 " !\n",
                      static_cast<std::uint32_t>(sent))
        DRIVER_ERROR_VERBOSE("HCI output (UART) error!\n")
        status = -1;
      }
    }
    else {
      DRIVER_ERROR_VERBOSE("HCI create SLIP frame error!\n")
      status = -2;
      DEBUG_HCI_LOG("EmwCoreHci::Send(): ERROR ret= %" PRIi32 " !\n", status)
    }
  }
#endif /* EMW_USE_SPI_DMA */
  return status;
}

void EmwCoreHci::UnInitialize(void) noexcept
{
  DEBUG_HCI_LOG("\n EmwCoreHci::UnInitialize()>\n")

  EmwRtalInterface::DeleteMessageQueue(EmwCoreHci::NetworkPacketFifo);
  EmwCoreHci::Io.unInitialize();

  DEBUG_HCI_LOG("\n EmwCoreHci::UnInitialize()<\n")
}

#if defined(EMW_USE_SPI_DMA)
class EmwIoSpi EmwCoreHci::IoSpi;
class EmwIoInterface<EmwIoSpi> &EmwCoreHci::Io = EmwCoreHci::IoSpi;
#elif defined(EMW_USE_UART_SLIP)
class EmwIoUart EmwCoreHci::IoUart;
class EmwIoInterface<EmwIoUart> &EmwCoreHci::Io = EmwCoreHci::IoUart;
#endif /* EMW_USE_SPI_DMA) */

EmwRtalInterface::Queue_t EmwCoreHci::NetworkPacketFifo;
