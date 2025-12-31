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
#include "EmwSlip.hpp"
#include "EmwRtalInterface.hpp"
#include "emw_conf.hpp"
#include <cstddef>
#include <memory>

#if !defined(EMW_IO_DEBUG)
#define DEBUG_IO_LOG(...)
#define DEBUG_IO_WARNING(...)
#endif /* EMW_IO_DEBUG */

EmwSlip::EmwSlip(void) noexcept
{
  DEBUG_IO_LOG("\n EmwSlip::EmwSlip()<\n")
}

EmwNetworkStack::Buffer_t *EmwSlip::InputByte(EmwNetworkStack::Buffer_t * const networkBufferPtr,
    const std::uint8_t data) noexcept
{

  EmwNetworkStack::Buffer_t *outgoing_network_buffer_ptr = nullptr;
  bool do_reset = false;

  //DEBUG_IO_LOG("\n [%6" PRIu32 "] EmwSlip::InputByte()> %" PRIx32 "\n",
  //             HAL_GetTick(), static_cast<std::uint32_t>(data))

  if (EmwSlip::SlipBufferPtr == nullptr) {
    EmwSlip::SlipBufferPtr = EmwNetworkStack::GetBufferPayload(networkBufferPtr);
  }

  if (EmwNetworkStack::GetBufferPayloadSize(networkBufferPtr) <= EmwSlip::SlipIndex) {
    EmwSlip::SlipIndex = 0U;
    EmwSlip::StateValue = EmwSlip::State::IDLE;
  }

  switch (EmwSlip::StateValue) {
    case EmwSlip::State::GOT_ESCAPE: {
        if (data == EmwSlip::START) {
          EmwSlip::SlipIndex = 0U;
        }
        else if (data == EmwSlip::ESCAPE_START) {
          *(EmwSlip::SlipBufferPtr + EmwSlip::SlipIndex) = EmwSlip::START;
          EmwSlip::SlipIndex++;
        }
        else if (data == EmwSlip::ESCAPE_ES) {
          *(EmwSlip::SlipBufferPtr + EmwSlip::SlipIndex) = EmwSlip::ESCAPE;
          EmwSlip::SlipIndex++;
        }
        else if (data == EmwSlip::ESCAPE_END) {
          *(EmwSlip::SlipBufferPtr + EmwSlip::SlipIndex) = EmwSlip::END;
          EmwSlip::SlipIndex++;
        }
        else {
          do_reset = true;
        }

        if (!do_reset) {
          EmwSlip::StateValue = EmwSlip::State::CONTINUE;
        }
        break;
      }

    case EmwSlip::State::IDLE: {
        if (data == EmwSlip::START) {
          EmwSlip::SlipIndex = 0U;
          EmwSlip::StateValue = EmwSlip::State::CONTINUE;
        }
        break;
      }

    case EmwSlip::State::CONTINUE: {
        if (data == EmwSlip::START) {
          EmwSlip::SlipIndex = 0U;
          EmwSlip::StateValue = EmwSlip::State::CONTINUE;
        }
        else if (data == EmwSlip::END) {
          outgoing_network_buffer_ptr = networkBufferPtr;
          EmwSlip::SlipBufferPtr = nullptr;
          EmwNetworkStack::SetBufferPayloadSize(networkBufferPtr, EmwSlip::SlipIndex);
          do_reset = true;
        }
        else if (data == EmwSlip::ESCAPE) {
          EmwSlip::StateValue = EmwSlip::State::GOT_ESCAPE;
        }
        else {
          *(EmwSlip::SlipBufferPtr + EmwSlip::SlipIndex) = data;
          EmwSlip::SlipIndex++;
        }
        break;
      }

    case EmwSlip::State::END:
    default:
      break;
  }
  if (do_reset) {
    EmwSlip::SlipIndex = 0U;
    EmwSlip::StateValue = EmwSlip::State::IDLE;
  }
  return outgoing_network_buffer_ptr;
}


void EmwSlip::Reset(void) noexcept
{
  EmwSlip::SlipIndex = 0U;
  EmwSlip::SlipBufferPtr = nullptr;
  EmwSlip::StateValue = EmwSlip::State::IDLE;
}


std::shared_ptr<std::uint8_t[]> EmwSlip::Transfer(const std::uint8_t * const inputPtr,
    const std::uint16_t inputLength,
    std::uint16_t &outputLength) noexcept
{
  uint16_t inc = 2U;
  std::shared_ptr<std::uint8_t []>outgoing_shared_buffer_ptr {};

  outputLength = 0U;

  for (uint16_t i = 0U; i < inputLength; i++) {
    if ((inputPtr[i] == EmwSlip::START) || (inputPtr[i] == EmwSlip::END) || (inputPtr[i] == EmwSlip::ESCAPE)) {
      inc++;
    }
  }
  {
    const size_t buffer_data_count = static_cast<size_t>(inputLength) + static_cast<size_t>(inc);
    std::shared_ptr<std::uint8_t []> \
    shared_buffer_ptr(static_cast<std::uint8_t *>(EmwRtalInterface::Malloc(buffer_data_count)), \
                      &EmwRtalInterface::Free);

    if (shared_buffer_ptr != nullptr) {
      const uint8_t *const buffer_end_ptr = shared_buffer_ptr.get() + buffer_data_count;
      const uint8_t *const buffer_end_minus_one_ptr = buffer_end_ptr - 1;
      const uint8_t *const buffer_end_minus_two_ptr = buffer_end_ptr - 2;
      uint8_t *buffer_writer_ptr = &shared_buffer_ptr[0];
      uint16_t count_done;

      *buffer_writer_ptr = EmwSlip::START;
      buffer_writer_ptr++;
      count_done = 1U;

      for (uint16_t i = 0U; i < inputLength; i++) {
        if (inputPtr[i] == EmwSlip::START) {
          if (buffer_writer_ptr <= buffer_end_minus_two_ptr) {
            *buffer_writer_ptr = EmwSlip::ESCAPE;
            buffer_writer_ptr++;
            *buffer_writer_ptr = EmwSlip::ESCAPE_START;
            buffer_writer_ptr++;
            count_done += 2U;
          }
        }
        else if (inputPtr[i] == EmwSlip::END) {
          if (buffer_writer_ptr <= buffer_end_minus_two_ptr) {
            *buffer_writer_ptr = EmwSlip::ESCAPE;
            buffer_writer_ptr++;
            *buffer_writer_ptr = EmwSlip::ESCAPE_END;
            buffer_writer_ptr++;
            count_done += 2U;
          }
        }
        else if (inputPtr[i] == EmwSlip::ESCAPE) {
          if (buffer_writer_ptr <= buffer_end_minus_two_ptr) {
            *buffer_writer_ptr = EmwSlip::ESCAPE;
            buffer_writer_ptr++;
            *buffer_writer_ptr = EmwSlip::ESCAPE_ES;
            buffer_writer_ptr++;
            count_done += 2U;
          }
        }
        else {
          if (buffer_writer_ptr <= buffer_end_minus_one_ptr) {
            *buffer_writer_ptr = inputPtr[i];
            buffer_writer_ptr++;
            count_done += 1U;
          }
        }
      }
      if (buffer_writer_ptr <= buffer_end_minus_one_ptr) {
        *buffer_writer_ptr = EmwSlip::END;
        count_done += 1U;
      }
      outputLength = count_done;
      outgoing_shared_buffer_ptr = shared_buffer_ptr;
    }
  }
  return outgoing_shared_buffer_ptr;
}

EmwSlip::State EmwSlip::StateValue = EmwSlip::State::IDLE;
std::uint32_t EmwSlip::SlipIndex = 0U;
std::uint8_t *EmwSlip::SlipBufferPtr = nullptr;
