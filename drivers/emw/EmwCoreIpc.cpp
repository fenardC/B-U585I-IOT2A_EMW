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
#include "EmwApiCore.hpp"
#include "EmwCoreIpc.hpp"
#include "EmwCoreHci.hpp"
#include "EmwNetworkStack.hpp"
#include "EmwRtalInterface.hpp"
#include "emw_conf.hpp"
#include <cinttypes>
#include <cstdint>
#include <cstring>

#if !defined(EMW_IPC_DEBUG)
#define DEBUG_IPC_LOG(...)
#endif /* EMW_IPC_DEBUG */

static constexpr std::uint32_t REQ_ID_RESET_VAL = UINT32_MAX;
static constexpr std::uint32_t PACKET_REQ_ID_OFFSET = 0U;
static constexpr std::uint32_t PACKET_REQ_ID_SIZE = 4U;
static constexpr std::uint32_t PACKET_API_ID_OFFSET = PACKET_REQ_ID_OFFSET + PACKET_REQ_ID_SIZE;
static constexpr std::uint32_t PACKET_API_ID_SIZE = 2U;
static constexpr std::uint32_t PACKET_PARAMS_OFFSET = PACKET_API_ID_OFFSET + PACKET_API_ID_SIZE;


EmwRtalInterface::Mutex_t IpcLock;
bool IsPowerSaveEnabled = false;

typedef struct {
  volatile /*_Atomic*/ std::uint32_t reqId;
  EmwRtalInterface::Semaphore_t sem;
  std::uint16_t *responseSizePtr;
  std::uint8_t *responsePtr;
} HciResponse_t;

HciResponse_t PendingRequest;

static inline std::uint16_t GetApiId(const std::uint8_t buffer[]);
static inline std::uint32_t GetNewReqId(void);
static inline std::uint32_t GetReqId(const std::uint8_t buffer[]);
static inline void SetApiId(std::uint8_t (&buffer)[], std::uint16_t apiId);
static inline void SetReqId(std::uint8_t buffer[], std::uint32_t reqId);
static inline std::uint8_t *SkipHeader(std::uint8_t buffer[]);


static inline std::uint16_t GetApiId(const std::uint8_t buffer[])
{
  const std::uint16_t api_id \
    = (static_cast<std::uint16_t>(buffer[PACKET_API_ID_OFFSET + 1U] << 8)) \
      | static_cast<std::uint16_t>(buffer[PACKET_API_ID_OFFSET]);
  return api_id;
}

static inline std::uint32_t GetNewReqId(void)
{
  static std::uint32_t req_id = UINT32_MAX - 2;

  req_id++;
  if (req_id == REQ_ID_RESET_VAL) {
    req_id++;
  }
  return req_id;
}

static inline std::uint32_t GetReqId(const std::uint8_t buffer[])
{
  const std::uint32_t req_id \
    = (static_cast<std::uint32_t>(buffer[PACKET_REQ_ID_OFFSET + 3U]) << 24U) \
      | (static_cast<std::uint32_t>(buffer[PACKET_REQ_ID_OFFSET + 2U]) << 16U) \
      | (static_cast<std::uint32_t>(buffer[PACKET_REQ_ID_OFFSET + 1U]) << 8U) \
      | static_cast<std::uint32_t>(buffer[PACKET_REQ_ID_OFFSET]);
  return req_id;
}

static void inline SetApiId(std::uint8_t (&buffer)[], std::uint16_t apiId)
{
  buffer[PACKET_API_ID_OFFSET] = static_cast<std::uint8_t>(apiId & 0x00FFU);
  buffer[PACKET_API_ID_OFFSET + 1U] = static_cast<std::uint8_t>((apiId & 0xFF00U) >> 8);
}

static inline void SetReqId(std::uint8_t buffer[], std::uint32_t reqId)
{
  buffer[PACKET_REQ_ID_OFFSET] = static_cast<std::uint8_t>(reqId & 0x000000FFU);
  buffer[PACKET_REQ_ID_OFFSET + 1U] = static_cast<std::uint8_t>((reqId & 0x0000FF00U) >> 8);
  buffer[PACKET_REQ_ID_OFFSET + 2U] = static_cast<std::uint8_t>((reqId & 0x00FF0000U) >> 16);
  buffer[PACKET_REQ_ID_OFFSET + 3U] = static_cast<std::uint8_t>((reqId & 0xFF000000U) >> 24);
}

static inline std::uint8_t *SkipHeader(std::uint8_t buffer[])
{
  return &buffer[PACKET_PARAMS_OFFSET];
}


EmwCoreIpc::EmwCoreIpc() noexcept
  : isUsable(false)
{
  DEBUG_IPC_LOG("\n EmwCoreIpc::EmwCoreIpc()>\n")
  DEBUG_IPC_LOG("\n EmwCoreIpc::EmwCoreIpc()< %p\n\n", static_cast<const void*>(this))
}

EmwCoreIpc::~EmwCoreIpc(void) noexcept
{
  DEBUG_IPC_LOG("\n  EmwCoreIpc::~EmwCoreIpc(%p)>\n", static_cast<const void*>(this))
  DEBUG_IPC_LOG("\n  EmwCoreIpc::~EmwCoreIpc()<\n\n")
}

void EmwCoreIpc::construct(const EmwApiCore *corePtr) noexcept
{
#if !defined(EMW_WITH_NO_OS)
  static_cast<void>(corePtr);
#endif /* EMW_WITH_NO_OS */

  DEBUG_IPC_LOG("\n  EmwCoreIpc::construct()>\n")

  this->isUsable = true;
  PendingRequest.reqId = REQ_ID_RESET_VAL;
  IsPowerSaveEnabled = false;
  {
    static const char ipc_lock_name[] = {"EMW-IpcLock"};
    const EmwRtalInterface::Status os_status = EmwRtalInterface::CreateMutex(IpcLock, ipc_lock_name);
    EmwRtalInterface::AssertAlways(os_status == EmwRtalInterface::eOK);
  }
  {
    static const char response_sem_name[] = {"EMW-IpcResponseSem"};
    const EmwRtalInterface::Status os_status \
      = EmwRtalInterface::CreateSemaphore(PendingRequest.sem, response_sem_name, 1U, 0U);
    EmwRtalInterface::AssertAlways(os_status == EmwRtalInterface::eOK);
  }
#if defined(EMW_NO_RTOS)
  {
    const EmwRtalInterface::Status os_status \
      = EmwRtalInterface::AddSemaphoreHook(PendingRequest.sem, EmwCoreIpc::Poll, this, nullptr);
    EmwRtalInterface::AssertAlways(os_status == EmwRtalInterface::eOK);
  }
#endif /* EMW_NO_RTOS */
  EmwCoreHci::Initialize();
  DEBUG_IPC_LOG("  EmwCoreIpc::construct()<\n\n")
}

void EmwCoreIpc::destruct(void) noexcept
{
  DEBUG_IPC_LOG("  EmwCoreIpc::destruct()>\n")

  this->isUsable = false;
  {
    EmwRtalScopedLock lock(IpcLock);
    EmwRtalInterface::DeleteSemaphore(PendingRequest.sem);
  }
  EmwRtalInterface::DeleteMutex(IpcLock);
  EmwCoreHci::UnInitialize();

  DEBUG_IPC_LOG("  EmwCoreIpc::destruct()<\n")
}

void EmwCoreIpc::Poll(void *THIS, const void *argumentPtr, std::uint32_t timeoutInMs) noexcept
{
  EmwNetworkStack::Buffer_t *const network_buffer_ptr = EmwCoreHci::Receive(timeoutInMs);
  const class EmwApiCore *core_ptr = static_cast<const class EmwApiCore *>(argumentPtr);

  static_cast<void>(THIS);

  if (network_buffer_ptr != nullptr) {
    const uint32_t length = EmwNetworkStack::GetBufferPayloadSize(network_buffer_ptr);
    DEBUG_IPC_LOG("EmwCoreIpc::Poll(): %p HCI received length %" PRIu32 "\n",
                  static_cast<const void *>(network_buffer_ptr), length)
    if (0U < length) {
      EmwCoreIpc::ProcessEvent(*core_ptr, network_buffer_ptr);
    }
    else {
      EmwNetworkStack::FreeBuffer(network_buffer_ptr);
    }
  }
}

EmwCoreIpc::Status EmwCoreIpc::Request(const EmwApiCore &core,
                                       std::uint8_t (&command)[], std::uint16_t commandSize,
                                       std::uint8_t (&response)[], std::uint16_t &responseSize,
                                       const std::uint32_t timeoutInMs) noexcept
{
  EmwCoreIpc::Status status = EmwCoreIpc::eERROR;

  DEBUG_IPC_LOG("  EmwCoreIpc::Request()> %" PRIu32 "\n", static_cast<std::uint32_t>(commandSize))

  if (this->isUsable) {
    const std::uint16_t api_id = GetApiId(command);
    const bool is_command_size_allowed \
      = ((api_id == EmwCoreIpc::eWIFI_EAP_SET_CERT_CMD) && (commandSize < 2500U)) \
        || (commandSize <= EmwNetworkStack::NETWORK_BUFFER_SIZE);

    EmwRtalScopedLock lock(IpcLock);

    if (is_command_size_allowed) {
      const std::uint32_t req_id = GetNewReqId();

      SetReqId(command, req_id);
      EmwRtalInterface::AssertAlways(REQ_ID_RESET_VAL == PendingRequest.reqId);
      PendingRequest.reqId = req_id;
      PendingRequest.responsePtr = response;
      PendingRequest.responseSizePtr = &responseSize;

      if (IsPowerSaveEnabled) {
        static_cast<void>(EmwCoreHci::Send(reinterpret_cast<const std::uint8_t *>("dummy"), 5U));
        EmwRtalInterface::Delay(10U);
      }
      DEBUG_IPC_LOG("  EmwCoreIpc::Request(): req_id: 0x%08" PRIx32 ", api_id: 0x%08" PRIx32 "\n",
                    req_id, static_cast<std::uint32_t>(api_id))

      {
        const std::int32_t hci_status = EmwCoreHci::Send(command, commandSize);
        if (hci_status != 0) {
          DRIVER_ERROR_VERBOSE("IPC failed to send command to HCI\n")
        }
        EmwRtalInterface::AssertAlways(hci_status == 0);
      }
      if (EmwRtalInterface::TakeSemaphore(PendingRequest.sem, timeoutInMs) != EmwRtalInterface::eOK) {
        DEBUG_IPC_LOG("  EmwCoreIpc::Request(): Error: command 0x%04" PRIx32 " timeout(%" PRIu32 " ms)" \
                      " waiting answer %" PRIu32 "\n",
                      static_cast<std::uint32_t>(api_id), timeoutInMs, PendingRequest.reqId)

        DRIVER_ERROR_VERBOSE("IPC Error with waiting answer\n")
        PendingRequest.reqId = REQ_ID_RESET_VAL;
        status = EmwCoreIpc::eERROR;
      }
      else {
        status = EmwCoreIpc::eSUCCESS;
      }
      DEBUG_IPC_LOG("  EmwCoreIpc::request(): req_id: 0x%08" PRIx32 " api_id: 0x%08" PRIx32 " "
                    "done (%" PRId32 ")\n",
                    req_id, static_cast<std::uint32_t>(api_id), static_cast<std::int32_t>(status))
    }
    if ((status == EmwCoreIpc::eSUCCESS) \
        && ((api_id == EmwCoreIpc::eWIFI_PS_ON_CMD) || (api_id == EmwCoreIpc::eWIFI_PS_OFF_CMD)) \
        && (responseSize >= sizeof(std::int32_t))) {
      std::int32_t response_status = -1;

      static_cast<void>(std::memcpy(&response_status, response, sizeof(response_status)));
      if (response_status == 0) {
        IsPowerSaveEnabled = (api_id == EmwCoreIpc::eWIFI_PS_ON_CMD);
      }
    }
  }
  DEBUG_IPC_LOG("  EmwCoreIpc::Request()<\n\n")
  return status;
}

void EmwCoreIpc::ResetIo(void) noexcept
{
  DEBUG_IPC_LOG("\n[%6" PRIu32 "] EmwCoreIpc::ResetIo()>\n", HAL_GetTick())

  if (!this->isUsable) {
    EmwCoreHci::ResetIo();
  }

  DEBUG_IPC_LOG("\n[%6" PRIu32 "] EmwCoreIpc::ResetIo()<\n", HAL_GetTick())
}

EmwCoreIpc::Status EmwCoreIpc::testEcho(const EmwApiCore &core,
                                        std::uint8_t (&dataIn)[], std::uint16_t dataInLength,
                                        std::uint8_t (&dataOut)[], std::uint16_t &dataOutLength) noexcept
{
  EmwCoreIpc::Status status;

  if ((dataInLength >= EmwCoreIpc::PACKET_MIN_SIZE) \
      && ((dataInLength - EmwCoreIpc::HEADER_SIZE) <= EmwNetworkStack::NETWORK_IPC_PAYLOAD_SIZE)) {
    SetApiId(dataIn, EmwCoreIpc::eSYS_ECHO_CMD);

    if (EmwCoreIpc::Request(core, dataIn, dataInLength, dataOut, dataOutLength,
                            5000U) != EmwCoreIpc::eSUCCESS) {
      dataOutLength = 0U;
      status = EmwCoreIpc::eERROR;
    }
    else {
      dataOutLength += EmwCoreIpc::HEADER_SIZE;
      status = EmwCoreIpc::eSUCCESS;
    }
  }
  else {
    status = EmwCoreIpc::eERROR;
  }
  return status;
}

void EmwCoreIpc::ProcessEvent(const EmwApiCore &core,
                              EmwNetworkStack::Buffer_t *networkBufferPtr) noexcept
{
  static const EventItem_t events_table[] = {
    {EmwCoreIpc::eSYS_REBOOT_EVENT, EmwCoreIpc::RebootEventCallback},
    {EmwCoreIpc::eSYS_FOTA_STATUS_EVENT, EmwCoreIpc::FotaStatusEventCallback},
    {EmwCoreIpc::eWIFI_STATUS_EVENT, EmwCoreIpc::WiFiStatusEventCallback}
#if defined(EMW_NETWORK_BYPASS_MODE)
    , {EmwCoreIpc::eWIFI_BYPASS_INPUT_EVENT, EmwCoreIpc::WiFiNetlinkInputCallback}
#endif /* EMW_NETWORK_BYPASS_MODE */
  };
  std::uint8_t *const buffer_payload_ptr = EmwNetworkStack::GetBufferPayload(networkBufferPtr);
  const std::uint32_t buffer_payload_size = EmwNetworkStack::GetBufferPayloadSize(networkBufferPtr);

  if (payload_size >= EmwCoreIpc::PACKET_MIN_SIZE) {
    const std::uint32_t req_id = GetReqId(buffer_payload_ptr);
    const std::uint16_t api_id = GetApiId(buffer_payload_ptr);

    DEBUG_IPC_LOG("EmwCoreIpc::ProcessEvent(): req_id: 0x%08" PRIx32 ", api_id: 0x%04" PRIx32 "\n",
                  req_id, static_cast<std::uint32_t>(api_id))

    if ((api_id & MIPC_API_EVENT_BASE) == 0U) {
      if (PendingRequest.reqId == req_id) {
        if ((PendingRequest.responseSizePtr != nullptr) \
        && (*PendingRequest.responseSizePtr > 0U) \
        && (PendingRequest.responsePtr != nullptr)) {
          const std::uint32_t response_buffer_size = *PendingRequest.responseSizePtr;
          const std::uint32_t buffer_size = buffer_payload_size - EmwCoreIpc::PACKET_MIN_SIZE;
          const std::uint32_t actual_size = (response_buffer_size < buffer_size) ? response_buffer_size : buffer_size;

      static_cast<void>(std::memcpy(PendingRequest.responsePtr,
                                    static_cast<void *>(SkipHeader(buffer_payload_ptr)), actual_size));
          *PendingRequest.responseSizePtr = static_cast<std::uint16_t>(actual_size);
        }
        PendingRequest.reqId = REQ_ID_RESET_VAL;
        {
          const EmwOsInterface::Status \
          os_status = EmwOsInterface::ReleaseSemaphore(PendingRequest.sem);

          if (os_status != EmwOsInterface::eOK) {
            DRIVER_ERROR_VERBOSE("IPC failed to signal command response\n")
          }
          EmwOsInterface::AssertAlways(os_status == EmwOsInterface::eOK);
        }
        EMW_STATS_INCREMENT(cmdGetAnswer)
      }
      else {
        DEBUG_IPC_LOG("EmwCoreIpc::ProcessEvent(): response req_id: 0x%08" PRIx32
                      " not match pending req_id: 0x%08" PRIx32 "!\n",
                      req_id, EmwCoreIpc::PendingRequest.reqId)
      }
      EmwCoreHci::Free(networkBufferPtr);
    }
    else {
      const std::uint32_t event_table_count = sizeof(events_table) / sizeof(events_table[0]);
      std::uint32_t i;
      for (i = 0U; i < event_table_count; i++) {
        if (static_cast<std::uint16_t>(events_table[i].eventId) == api_id) {
          const EventCallback_t callback = events_table[i].callback;
          if (nullptr != callback) {
            callback(core, networkBufferPtr);
            break;
          }
        }
      }
      if (i == event_table_count) {
        DEBUG_IPC_LOG(" EmwCoreIpc::ProcessEvent()  : Unknown event: 0x%04" PRIx32 "!\n", static_cast<std::uint32_t>(api_id))
        DRIVER_ERROR_VERBOSE("IPC with Unknown event!\n")
        EmwCoreHci::Free(networkBufferPtr);
      }
    }
  }
  else {
    DEBUG_IPC_LOG(" EmwCoreIpc::ProcessEvent()  : Unknown buffer content\n")
    EmwCoreHci::Free(networkBufferPtr);
  }
}

void EmwCoreIpc::RebootEventCallback(const EmwApiCore &core,
                                     EmwNetworkStack::Buffer_t *networkBufferPtr) noexcept
{
  static_cast<void>(core);
  EmwCoreHci::Free(networkBufferPtr);
  DEBUG_IPC_LOG("\n EmwCoreIpc::RebootEventCallback(): EVENT: reboot done.\n")
}

void EmwCoreIpc::FotaStatusEventCallback(const EmwApiCore &core,
    EmwNetworkStack::Buffer_t *networkBufferPtr) noexcept
{
  std::uint8_t *const buffer_payload_ptr = EmwNetworkStack::GetBufferPayload(networkBufferPtr);

  const EmwApiBase::FotaStatus status \
    = *(reinterpret_cast<EmwApiBase::FotaStatus *>(SkipHeader(buffer_payload_ptr)));

  DEBUG_IPC_LOG("\n EmwCoreIpc::FotaStatusEventCallback(): EVENT: FOTA status: %02x\n", status)

  EmwCoreHci::Free(networkBufferPtr);
  {
    EmwApiBase::FotaStatusCallback_t const status_callback_function = core.callbacks.fotaStatusCallback;
    const std::uint32_t callback_arg = core.callbacks.fotaStatusCallbackArg;

    if (status_callback_function != nullptr) {
      status_callback_function(status, callback_arg);
    }
  }
}

void EmwCoreIpc::WiFiStatusEventCallback(const EmwApiCore &core,
    EmwNetworkStack::Buffer_t *networkBufferPtr) noexcept
{
  EmwApiBase::EmwInterface wifi_interface;
  EmwApiBase::WiFiStatusCallback_t status_callback_function = nullptr;
  void *callback_arg = nullptr;
  std::uint8_t (&buffer_payload)[] \
    = reinterpret_cast<std::uint8_t (&)[]>(* EmwNetworkStack::GetBufferPayload(networkBufferPtr));
  const EmwApiBase::WiFiStatus_t status \
    = *(static_cast<EmwApiBase::WiFiStatus_t *>(SkipHeader(buffer_payload)));
  const enum EmwApiBase::WiFiEvent event = static_cast<enum EmwApiBase::WiFiEvent>(status);

  DEBUG_IPC_LOG("\n EmwCoreIpc::WiFiStatusEventCallback(): EVENT: Wi-Fi status: %02x\n", status)

  EmwCoreHci::Free(networkBufferPtr);
  switch (event) {
    case EmwApiBase::eWIFI_EVENT_STA_UP:
    case EmwApiBase::eWIFI_EVENT_STA_DOWN:
    case EmwApiBase::eWIFI_EVENT_STA_GOT_IP: {
        wifi_interface = EmwApiBase::eSTATION;
        status_callback_function = core.callbacks.wiFiStatusCallbacks[EmwApiBase::eWIFI_INTERFACE_STATION_IDX];
        callback_arg = core.callbacks.wiFiStatusCallbackArgPtrs[EmwApiBase::eWIFI_INTERFACE_STATION_IDX];
        break;
      }
    case EmwApiBase::eWIFI_EVENT_AP_UP:
    case EmwApiBase::eWIFI_EVENT_AP_DOWN: {
        wifi_interface = EmwApiBase::eSOFTAP;
        status_callback_function = core.callbacks.wiFiStatusCallbacks[EmwApiBase::eWIFI_INTERFACE_SOFTAP_IDX];
        callback_arg = core.callbacks.wiFiStatusCallbackArgPtrs[EmwApiBase::eWIFI_INTERFACE_SOFTAP_IDX];
        break;
      }
    case EmwApiBase::eWIFI_EVENT_NONE:
    default: {
        wifi_interface = EmwApiBase::eSOFTAP;
        EmwOsInterface::AssertAlways(false);
        break;
      }
  }
  if (status_callback_function != nullptr) {
    EMW_STATS_INCREMENT(callback)
    status_callback_function(wifi_interface, event, callback_arg);
  }
}

#if defined(EMW_NETWORK_BYPASS_MODE)
void EmwCoreIpc::WiFiNetlinkInputCallback(const EmwApiCore &core,
    EmwNetworkStack::Buffer_t *networkBufferPtr) noexcept
{
  std::uint8_t (&payload)[] \
    = reinterpret_cast<std::uint8_t (&)[]>(* EmwNetworkStack::GetBufferPayload(networkBufferPtr));
  const WiFiBypassInParams_t *const parameters_ptr \
    = reinterpret_cast<const WiFiBypassInParams_t *>(SkipHeader(payload));

  EMW_STATS_INCREMENT(callback)
  DEBUG_IPC_LOG("\n EmwCoreIpc::WiFiNetlinkInputCallback() %p>\n", static_cast<const void *>(networkBufferPtr));

  if ((core.callbacks.netlinkInputCallback != nullptr) && (parameters_ptr->totalLength > 0U)) {
    std::uint32_t low_level_netif_idx = static_cast<std::uint32_t>(parameters_ptr->idx);
    EmwNetworkStack::HideBufferHeader(networkBufferPtr);
    core.callbacks.netlinkInputCallback(networkBufferPtr, low_level_netif_idx);
  }
  else {
    EmwNetworkStack::FreeBuffer(networkBufferPtr);
  }
}
#endif /* EMW_NETWORK_BYPASS_MODE */
