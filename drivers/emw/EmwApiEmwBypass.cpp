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
#include "EmwApiEmwBypass.hpp"
#include "EmwCoreIpc.hpp"
#include "emw_conf.hpp"
#include <cinttypes>

#if !defined(EMW_API_DEBUG)
#define DEBUG_API_LOG(...)
#endif /* EMW_API_DEBUG */

#define BYTES_REF_CAST(data) reinterpret_cast<std::uint8_t (&)[]>(*reinterpret_cast<std::uint8_t *>(data))

EmwApiEmwBypass::EmwApiEmwBypass(void) noexcept
  : EmwApiCore()
{
  DEBUG_API_LOG("\n EmwApiEmwBypass::EmwApiEmwBypass()>\n")
  DEBUG_API_LOG("\n EmwApiEmwBypass::EmwApiEmwBypass()< %p\n\n", static_cast<const void*>(this))
}

EmwApiEmwBypass::~EmwApiEmwBypass(void)
{
  DEBUG_API_LOG("\n EmwApiEmwBypass::~EmwApiEmwBypass()> %p\n", static_cast<const void*>(this))
  DEBUG_API_LOG("\n EmwApiEmwBypass::~EmwApiEmwBypass()<\n\n")
}

EmwApiBase::Status EmwApiEmwBypass::setByPass(const std::int32_t enable,
    const EmwApiBase::NetlinkInputCallback_t netlinkInputCallback) noexcept
{
  EmwApiBase::Status status = EmwApiBase::eEMW_STATUS_ERROR;
  EmwCoreIpc::IpcWiFiBypassSetParams_t command;
  EmwCoreIpc::SysCommonResponseParams_t response;
  std::uint16_t response_size = sizeof(response);

  DEBUG_API_LOG("\n EmwApiEmwBypass::setByPass()>\n")

  command.bypassSetParams.mode = enable;
  if ((netlinkInputCallback != nullptr) && (enable == 1)) {
    this->::EmwApiCore::callbacks.netlinkInputCallback = netlinkInputCallback;
  }
  else {
    this->::EmwApiCore::callbacks.netlinkInputCallback = nullptr;
  }
  if (this->::EmwCoreIpc::request(BYTES_REF_CAST(&command), sizeof(command),
                                  BYTES_REF_CAST(&response), response_size,
                                  EmwCoreIpc::EMW_CMD_TIMEOUT) == EmwCoreIpc::eSUCCESS) {
    if (response.status == 0) {
      status = EmwApiBase::eEMW_STATUS_OK;
    }
  }
  DEBUG_API_LOG("\n EmwApiEmwBypass::setByPass()< %" PRIi32 "\n\n", static_cast<std::int32_t>(status))

  return status;
}

EmwApiBase::Status EmwApiEmwBypass::output(std::uint8_t *const dataPtr, std::uint16_t dataLength,
    const std::uint32_t interface) noexcept
{
  EmwApiBase::Status status = EmwApiBase::eEMW_STATUS_ERROR;

  DEBUG_API_LOG("\n EmwApiEmwBypass::output()>\n");

  if ((dataPtr == nullptr) || (dataLength == 0) \
      || ((interface != EmwApiBase::eWIFI_INTERFACE_STATION_IDX) \
          && (interface != EmwApiBase::eWIFI_INTERFACE_SOFTAP_IDX))) {
    status = EmwApiBase::eEMW_STATUS_PARAM_ERROR;
  }
  else {
    std::uint16_t command_size = sizeof(EmwCoreIpc::IpcWiFiBypassOutParams_t) + dataLength;

    if (command_size > EmwNetworkStack::NETWORK_BUFFER_SIZE) {
      command_size = EmwNetworkStack::NETWORK_BUFFER_SIZE;
      dataLength = static_cast<std::uint16_t>(command_size -
                                              sizeof(EmwCoreIpc::IpcWiFiBypassOutParams_t));
    }
    {
      EmwCoreIpc::IpcWiFiBypassOutParams_t *command_ptr \
        = reinterpret_cast<EmwCoreIpc::IpcWiFiBypassOutParams_t *>(dataPtr -
          sizeof(EmwCoreIpc::IpcWiFiBypassOutParams_t));
      const EmwCoreIpc::CmdParams_s ipc_params(EmwCoreIpc::EmwCoreIpc::eWIFI_BYPASS_OUT_CMD);
      EmwCoreIpc::SysCommonResponseParams_t response;
      std::uint16_t response_size = sizeof(response);

      command_ptr->ipcParams = ipc_params;
      command_ptr->bypassOutParams.idx = interface;
      command_ptr->bypassOutParams.dataLength = dataLength;

      if (this->::EmwCoreIpc::request(BYTES_REF_CAST(command_ptr), command_size,
                                      BYTES_REF_CAST(&response), response_size,
                                      EmwCoreIpc::EMW_CMD_TIMEOUT) == EmwCoreIpc::eSUCCESS) {
        if (response.status == 0) {
          status = EmwApiBase::eEMW_STATUS_OK;
        }
      }
    }
  }
  DEBUG_API_LOG("\n EmwApiEmwBypass::output()< %" PRIi32 "\n\n", static_cast<std::int32_t>(status))

  return status;
}
