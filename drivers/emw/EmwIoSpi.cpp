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
#include "EmwIoSpi.hpp"
#include "EmwApiBase.hpp"
#include "EmwApiCore.hpp"
#include "EmwCoreHci.hpp"
#include "EmwIoHardware.hpp"
#include "EmwNetworkStack.hpp"
#include "EmwRtalInterface.hpp"
#include "emw_conf.hpp"
#include <cinttypes>
#include <cstdint>
#include <cstring>

#if !defined(EMW_IO_DEBUG)
#define DEBUG_IO_LOG(...)
#define DEBUG_IO_WARNING(...)
#else
#define DEBUG_DETAILS_IO_LOG
#endif /* EMW_IO_DEBUG */

static void FlowInterruptCallback(void) noexcept;
static void NotifyInterruptCallback(void) noexcept;
static void SpiTransferCallback(SPI_HandleTypeDef *spiPtr) noexcept;
static void SpiErrorCallback(SPI_HandleTypeDef *spiPtr) noexcept;
#if defined(EMW_WITH_RTOS)
static void IoThreadFunction(EmwRtalInterface::ThreadFunctionArgument_t argumentPtr) noexcept;
#endif /* EMW_WITH_RTOS */

static const std::uint8_t *TxDataAddress = nullptr;
static std::uint16_t TxDataLength = 0U;
static EmwRtalInterface::Semaphore_t FowRiseSem;
static EmwRtalInterface::Semaphore_t TransferDoneSem;
static EmwRtalInterface::Mutex_t TxLock;
static EmwRtalInterface::Semaphore_t TxRxSem;

#if defined(EMW_WITH_RTOS)
static EmwRtalInterface::Thread_t IoThread;
static volatile bool IoThreadQuitFlag;
#endif /* EMW_WITH_RTOS */

typedef __PACKED_STRUCT SpiHeader_s{
  constexpr SpiHeader_s(void) noexcept
    : type(0U), len(0U), lenx(0U), dummy{0U} {}
  constexpr explicit SpiHeader_s(std::uint8_t read_or_write, std::uint16_t length) noexcept
    : type(read_or_write), len(length), lenx(static_cast<std::uint16_t>(~length)), dummy{0U} {}

  std::uint8_t type;
  std::uint16_t len;
  std::uint16_t lenx;
  std::uint8_t dummy[3];
} SpiHeader_t;


EmwIoSpi::EmwIoSpi(void) noexcept
  : configuration()
{
  DEBUG_IO_LOG("\n EmwIoSpi::EmwIoSpi()<\n")
}

EmwIoSpi::~EmwIoSpi(void) noexcept
{
  DEBUG_IO_LOG("\n EmwIoSpi::~EmwIoSpi()<\n")
}

void EmwIoSpi::initializeImp(const EmwIoInterfaceTypes::InitializationMode mode) noexcept
{
  DEBUG_IO_LOG("\n [%6" PRIu32 "] EmwIoSpi::initializeImp()>\n", HAL_GetTick())

  if (mode == EmwIoInterfaceTypes::eRESET) {
    const std::int32_t status = EmwIoHardware::Initialize(this->configuration);

    EmwRtalInterface::AssertAlways(status == 0);
    this->setChipSelectHigh();
    this->resetHardware();
  }
  else {
    this->start();
  }
  DEBUG_IO_LOG("\n [%6" PRIu32 "] EmwIoSpi::initializeImp()<\n\n", HAL_GetTick())
}

void EmwIoSpi::pollDataImp(const std::uint32_t timeoutInMs) noexcept
{
#if defined(EMW_NO_RTOS)
  this->processPollingDataImp(timeoutInMs);
#else
  static_cast<void>(timeoutInMs);
#endif /* EMW_NO_RTOS */
}

void EmwIoSpi::processPollingDataImp(const std::uint32_t timeoutInMs) noexcept
{
  static EmwNetworkStack::Buffer_t *network_buffer_ptr = nullptr;
  bool first_miss = true;

  DEBUG_IO_LOG("\n EmwIoSpi::processPollingDataImp()\n");

  this->setChipSelectHigh();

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
        DEBUG_IO_WARNING(" Running out of buffer for SPI RX\n")
      }
    }
  }

  if (EmwRtalInterface::TakeSemaphore(TxRxSem, timeoutInMs) == EmwRtalInterface::eOK) {
    bool is_continue = true;

    EmwRtalScopedLock lock(TxLock);

#if defined(EMW_WITH_RTOS)
    if (IoThreadQuitFlag) {
      is_continue = false;
    }
#endif /* EMW_WITH_RTOS */

    DEBUG_IO_LOG("\n EmwIoSpi::processPollingDataImp(): %p\n",
                 static_cast<const void *>(TxDataAddress))

    if (is_continue && (TxDataAddress == nullptr)) {
      if (!this->isNotifyHigh()) {
        is_continue = false;
      }
    }
    if (is_continue) {
      this->setChipSelectLow();
      if (this->waitFlowHigh() != 0) {
        DRIVER_ERROR_VERBOSE(" Wait FLOW timeout 0\n")
      }
      else {
        std::uint16_t rx_length = 0U;

        if (this->exchangeHeaders(TxDataLength, rx_length) == 0) {
          uint32_t buffer_payload_size;
          std::uint8_t *const buffer_payload_ptr = EmwNetworkStack::GetBufferPayload(network_buffer_ptr,
            buffer_payload_size);

          if (rx_length > buffer_payload_size) {
            DEBUG_IO_LOG(" EmwIoSpi::processPollingDataImp(): length: %" PRIu32 "-%" PRIu32 "\n",
                         static_cast<std::uint32_t>(rx_length),
                         static_cast<std::uint32_t>(TxDataLength))
            DRIVER_ERROR_VERBOSE(" SPI length invalid\n")
          }
          else {
            const std::uint16_t data_length = (TxDataLength > rx_length) ? TxDataLength : rx_length;
            std::uint8_t *const rx_data_ptr = (rx_length > 0U) ? buffer_payload_ptr : nullptr;
            if (this->waitFlowHigh() != 0) {
              DRIVER_ERROR_VERBOSE(" Wait FLOW timeout 1\n")
            }
            else {
              HAL_StatusTypeDef ret;

              if (TxDataAddress != nullptr) {
                if (rx_data_ptr != nullptr) {
                  ret = this->transmitReceive(TxDataAddress, rx_data_ptr, data_length);
                }
                else {
                  ret = this->transmit(TxDataAddress, data_length);
                }
                TxDataAddress = nullptr;
                TxDataLength = 0U;
              }
              else {
                ret = this->receive(rx_data_ptr, data_length);
              }
              if (ret != HAL_OK) {
                DRIVER_ERROR_VERBOSE(" SPI Transmit / Receive data timeout\n")
              }
              else {
                DEBUG_IO_LOG(" EmwIoSpi::processPollingDataImp(): slave header length: %" PRIu32 "\n",
                             static_cast<std::uint32_t>(rx_length))

                if (rx_length > 0U) {
                  EmwNetworkStack::SetBufferPayloadSize(network_buffer_ptr, rx_length);
                  EmwCoreHci::Input(network_buffer_ptr);
                  network_buffer_ptr = nullptr;
                }
              }
            }
          }
        }
      }
      DEBUG_IO_LOG("\n EmwIoSpi::processPollingDataImp()<\n")
    }
    this->setChipSelectHigh();
  }
#if defined(EMW_WITH_RTOS)
  if (IoThreadQuitFlag && (network_buffer_ptr != nullptr)) {
    EmwNetworkStack::FreeBuffer(network_buffer_ptr);
    network_buffer_ptr = nullptr;
  }
#endif /* EMW_WITH_RTOS */
}

std::uint16_t EmwIoSpi::sendImp(const std::uint8_t *dataPtr, std::uint16_t dataLength) noexcept
{
  std::uint16_t sent;

  DEBUG_IO_LOG("\n EmwIoSpi::sendImp()> %" PRIu32 "\n\n", static_cast<std::uint32_t>(dataLength))

  if (dataLength > EmwIoSpi::SPI_MAX_BYTE_COUNT) {
    DEBUG_IO_LOG(" length=%" PRIu32 "\n", static_cast<std::uint32_t>(dataLength))
    DRIVER_ERROR_VERBOSE(" Warning, SPI size overflow!\n")
    sent = 0U;
  }
  else {
    EmwRtalScopedLock lock(TxLock);

    TxDataAddress = dataPtr;
    TxDataLength = dataLength;
    if (EmwRtalInterface::ReleaseSemaphore(TxRxSem) != EmwRtalInterface::eOK) {
      DRIVER_ERROR_VERBOSE(" Warning, SPI semaphore has been already notified\n")
    }
    sent = dataLength;
  }
  DEBUG_IO_LOG("\n EmwIoSpi::sendImp()< %" PRIu32 "\n\n", static_cast<std::uint32_t>(sent))
  return sent;
}

int8_t EmwIoSpi::unInitializeImp(void) noexcept
{
  this->stop();
  static_cast<void>(HAL_SPI_UnRegisterCallback(this->configuration.hSpiPtr, HAL_SPI_RX_COMPLETE_CB_ID));
  static_cast<void>(HAL_SPI_UnRegisterCallback(this->configuration.hSpiPtr, HAL_SPI_TX_COMPLETE_CB_ID));
  static_cast<void>(HAL_SPI_UnRegisterCallback(this->configuration.hSpiPtr, HAL_SPI_TX_RX_COMPLETE_CB_ID));
  static_cast<void>(HAL_SPI_UnRegisterCallback(this->configuration.hSpiPtr, HAL_SPI_ERROR_CB_ID));
  return 0;
}


static void SpiTransferCallback(SPI_HandleTypeDef *spiPtr) noexcept
{
  static_cast<void>(spiPtr);
  static_cast<void>(EmwRtalInterface::ReleaseSemaphore(TransferDoneSem));
}

static void SpiErrorCallback(SPI_HandleTypeDef *spiPtr) noexcept
{
  static_cast<void>(spiPtr);
  EmwRtalInterface::AssertAlways(false);
}

static void FlowInterruptCallback(void) noexcept
{
  static_cast<void>(EmwRtalInterface::ReleaseSemaphore(FowRiseSem));
}

static void NotifyInterruptCallback(void) noexcept
{
  static_cast<void>(EmwRtalInterface::ReleaseSemaphore(TxRxSem));
}

std::int8_t EmwIoSpi::waitFlowHigh(void) noexcept
{
  std::int8_t status = 0;

  if (EmwRtalInterface::TakeSemaphore(FowRiseSem, TIMEOUT_HARDWARE_EMW_MS) != EmwRtalInterface::eOK) {
    status = -1;
  }
  if (this->isFlowLow()) {
    DRIVER_ERROR_VERBOSE(" FLOW is low\n")
    status = -1;
  }
  DEBUG_IO_LOG("\n EmwIoSpi::waitFlowHigh()< %" PRIi32 "\n\n", static_cast<std::int32_t>(status))
  return status;
}

HAL_StatusTypeDef EmwIoSpi::receive(std::uint8_t *const rxDataPtr, const std::uint16_t rxDataLength) noexcept
{
  HAL_StatusTypeDef status;

  DEBUG_IO_LOG("\n EmwIoSpi::receive()> %" PRIu32 "\n", static_cast<std::uint32_t>(rxDataLength))

  status = HAL_SPI_Receive_DMA(this->configuration.hSpiPtr, rxDataPtr, rxDataLength);
  if (status == HAL_OK) {
    if (EmwRtalInterface::TakeSemaphore(TransferDoneSem, EmwIoSpi::TIMEOUT_HARDWARE_EMW_MS)
        != EmwRtalInterface::eOK) {
      static_cast<void>(HAL_SPI_Abort(this->configuration.hSpiPtr));
      status = HAL_TIMEOUT;
    }
  }

#if defined(DEBUG_DETAILS_IO_LOG)
  if (status == HAL_OK) {
    for (std::uint32_t i = 0U; i < rxDataLength; i++) {
      DEBUG_IO_LOG("%02" PRIx32 " ", static_cast<std::uint32_t>(*(rxDataPtr + i)))
    }
  }
#endif /* DEBUG_DETAILS_IO_LOG */
  DEBUG_IO_LOG("\n EmwIoSpi::receive()< %" PRIi32 "\n\n", static_cast<std::int32_t>(status))
  return status;
}

HAL_StatusTypeDef EmwIoSpi::transmit(const std::uint8_t *const txDataPtr,
                                     const std::uint16_t dataLength) noexcept
{
  HAL_StatusTypeDef status;

  DEBUG_IO_LOG("\n EmwIoSpi::transmit()> %" PRIu32 "\n", static_cast<std::uint32_t>(dataLength))

#if defined(DEBUG_DETAILS_IO_LOG)
  for (std::uint16_t i = 0U; i < dataLength; i++) {
    DEBUG_IO_LOG("%02" PRIx32 " ", static_cast<std::uint32_t>(*(txDataPtr + i)))
  }
#endif /* DEBUG_DETAILS_IO_LOG */

  status = HAL_SPI_Transmit_DMA(this->configuration.hSpiPtr, txDataPtr, dataLength);
  if (status == HAL_OK
      && EmwRtalInterface::TakeSemaphore(TransferDoneSem, EmwIoSpi::TIMEOUT_HARDWARE_EMW_MS)
      != EmwRtalInterface::eOK) {
    static_cast<void>(HAL_SPI_Abort(this->configuration.hSpiPtr));
    status = HAL_TIMEOUT;
  }
  DEBUG_IO_LOG("\n EmwIoSpi::transmit()<%" PRIi32 "\n\n", static_cast<std::int32_t>(status))
  return status;
}

HAL_StatusTypeDef EmwIoSpi::transmitReceive(const std::uint8_t *const txDataPtr,
    std::uint8_t *const rxDataPtr,
    const std::uint16_t dataLength) noexcept
{
  HAL_StatusTypeDef status;

  DEBUG_IO_LOG("\n EmwIoSpi::transmitReceive()> %" PRIu32 "\n", static_cast<std::uint32_t>(dataLength))

#if defined(DEBUG_DETAILS_IO_LOG)
  for (std::uint16_t i = 0U; i < dataLength; i++) {
    DEBUG_IO_LOG("%02" PRIx32 " ", static_cast<std::uint32_t>(*(txDataPtr + i)))
  }
#endif /* DEBUG_DETAILS_IO_LOG */

  status = HAL_SPI_TransmitReceive_DMA(this->configuration.hSpiPtr, txDataPtr, rxDataPtr, dataLength);
  if (status == HAL_OK
      && EmwRtalInterface::TakeSemaphore(TransferDoneSem, EmwIoSpi::TIMEOUT_HARDWARE_EMW_MS)
      != EmwRtalInterface::eOK) {
    static_cast<void>(HAL_SPI_Abort(this->configuration.hSpiPtr));
    status = HAL_TIMEOUT;
  }
  DEBUG_IO_LOG("\n EmwIoSpi::transmitReceive()< %" PRIi32 "\n\n", static_cast<std::int32_t>(status))
  return status;
}

std::int32_t EmwIoSpi::exchangeHeaders(const std::uint16_t txLength, std::uint16_t &rxLength) noexcept
{
  std::int32_t status = -1;
  const std::uint8_t SPI_WRITE = 0x0AU;
  const std::uint8_t SPI_READ = 0x0BU;
  const SpiHeader_t spi_master_header(SPI_WRITE, txLength);
  SpiHeader_t spi_slave_header;

  DEBUG_IO_LOG("\n EmwIoSpi::exchangeHeaders()>\n")

  if (this->transmitReceive(reinterpret_cast<const std::uint8_t *>(&spi_master_header),
                            reinterpret_cast<std::uint8_t *>(&spi_slave_header),
                            sizeof(spi_master_header)) != HAL_OK) {
    DRIVER_ERROR_VERBOSE("Send SPI master header error\n")
  }
  else if (spi_slave_header.type != SPI_READ) {
    DEBUG_IO_LOG(" EmwIoSpi::exchangeHeaders(): type %02x\n", spi_slave_header.type)
    DRIVER_ERROR_VERBOSE(" Invalid SPI slave header type\n")
  }
  else if (static_cast<std::uint16_t>(spi_slave_header.len ^ spi_slave_header.lenx) != UINT16_MAX) {
    DEBUG_IO_LOG(" EmwIoSpi::exchangeHeaders(): length %04" PRIx32 "-%04" PRIx32 "\n",
                 static_cast<std::uint32_t>(spi_slave_header.len),
                 static_cast<std::uint32_t>(spi_slave_header.lenx))
    DRIVER_ERROR_VERBOSE("Invalid SPI slave length\n")
  }
  else if ((spi_master_header.len == 0U) && (spi_slave_header.len == 0U)) {
    DEBUG_IO_LOG(" EmwIoSpi::exchangeHeaders(): slave header length: %" PRIu32 "\n",
                 static_cast<std::uint32_t>(spi_slave_header.len))
  }
  else {
    rxLength = spi_slave_header.len;
    status = 0;
  }
  DEBUG_IO_LOG("\n EmwIoSpi::exchangeHeaders()<\n\n")
  return status;
}

bool EmwIoSpi::isNotifyHigh(void) noexcept
{
  return HAL_GPIO_ReadPin(configuration.hNotifyPortPtr, configuration.notifyPin) == GPIO_PIN_SET;
}

bool EmwIoSpi::isFlowLow(void) noexcept
{
  return HAL_GPIO_ReadPin(configuration.hFlowPortPtr, configuration.flowPin) == GPIO_PIN_RESET;
}

void EmwIoSpi::resetHardware(void) const noexcept
{
  DEBUG_IO_LOG("\n [%6" PRIu32 "] EmwIoSpi::resetHardware()>\n", HAL_GetTick())

  HAL_GPIO_WritePin(this->configuration.hResetPortPtr, this->configuration.resetPin, GPIO_PIN_RESET);
  HAL_Delay(100U);
  HAL_GPIO_WritePin(this->configuration.hResetPortPtr, this->configuration.resetPin, GPIO_PIN_SET);
  HAL_Delay(1200U);
  DEBUG_IO_LOG("\n [%6" PRIu32 "] EmwIoSpi::resetHardware()<\n\n", HAL_GetTick())
}

void EmwIoSpi::setChipSelectHigh(void) const noexcept
{
  HAL_GPIO_WritePin(this->configuration.hNssPortPtr, this->configuration.nssPin, GPIO_PIN_SET);
}

void EmwIoSpi::setChipSelectLow(void) const noexcept
{
  HAL_GPIO_WritePin(this->configuration.hNssPortPtr, this->configuration.nssPin, GPIO_PIN_RESET);
}

void EmwIoSpi::start(void) noexcept
{
  DEBUG_IO_LOG("\n [%6" PRIu32 "] EmwIoSpi::start()>\n", HAL_GetTick())

  {
    static const char tx_lock_name[] = {"EMW-SpiTxLock"};
    const EmwRtalInterface::Status os_status = EmwRtalInterface::CreateMutex(TxLock, tx_lock_name);
    EmwRtalInterface::AssertAlways(os_status == EmwRtalInterface::eOK);
  }
  {
    static const char txrx_sem_name[] = {"EMW-SpiTxRxSem"};
    const EmwRtalInterface::Status os_status = EmwRtalInterface::CreateSemaphore(TxRxSem, txrx_sem_name, 2U,
      0U);
    EmwRtalInterface::AssertAlways(os_status == EmwRtalInterface::eOK);
  }
  {
    static const char flow_rise_sem_name[] = {"EMW-SpiFlowRiseSem"};
    const EmwRtalInterface::Status os_status = EmwRtalInterface::CreateSemaphore(FowRiseSem,
      flow_rise_sem_name, 1U, 0U);
    EmwRtalInterface::AssertAlways(os_status == EmwRtalInterface::eOK);
  }
  {
    static const char transfer_done_sem_name[] = {"EMW-SpiTransferDoneSem"};
    const EmwRtalInterface::Status \
    os_status = EmwRtalInterface::CreateSemaphore(TransferDoneSem, transfer_done_sem_name, 1U, 0U);
    EmwRtalInterface::AssertAlways(os_status == EmwRtalInterface::eOK);
  }
#if defined(EMW_WITH_RTOS)
  {
    static const char io_thread_name[] = {"EMW-SPI_DMA_Thread"};
    IoThreadQuitFlag = false;
    const EmwRtalInterface::Status thread_status \
      = EmwRtalInterface::CreateThread(IoThread, io_thread_name, IoThreadFunction, this,
                                       EMW_IO_SPI_THREAD_STACK_SIZE, EMW_IO_SPI_THREAD_PRIORITY);
    EmwRtalInterface::AssertAlways(thread_status == EmwRtalInterface::eOK);
    /* Be cooperative. */
    EmwRtalInterface::DelayTicks(1U);
  }
#endif /* EMW_WITH_RTOS */
  {
    const HAL_StatusTypeDef status = HAL_SPI_RegisterCallback(this->configuration.hSpiPtr,
                                     HAL_SPI_ERROR_CB_ID,
                                     SpiErrorCallback);
    EmwRtalInterface::AssertAlways(status == HAL_OK);
  }
  {
    const HAL_StatusTypeDef status = HAL_SPI_RegisterCallback(this->configuration.hSpiPtr,
                                     HAL_SPI_RX_COMPLETE_CB_ID,
                                     SpiTransferCallback);
    EmwRtalInterface::AssertAlways(status == HAL_OK);
  }
  {
    const HAL_StatusTypeDef status = HAL_SPI_RegisterCallback(this->configuration.hSpiPtr,
                                     HAL_SPI_TX_COMPLETE_CB_ID,
                                     SpiTransferCallback);
    EmwRtalInterface::AssertAlways(status == HAL_OK);
  }

  {
    const HAL_StatusTypeDef status = HAL_SPI_RegisterCallback(this->configuration.hSpiPtr,
                                     HAL_SPI_TX_RX_COMPLETE_CB_ID,
                                     SpiTransferCallback);
    EmwRtalInterface::AssertAlways(status == HAL_OK);
  }
  {
    const HAL_StatusTypeDef status = HAL_EXTI_RegisterCallback(this->configuration.hExtiFlowPtr,
                                     HAL_EXTI_RISING_CB_ID,
                                     FlowInterruptCallback);
    EmwRtalInterface::AssertAlways(status == HAL_OK);
  }
  {
    const HAL_StatusTypeDef status = HAL_EXTI_RegisterCallback(this->configuration.hExtiNotifyPtr,
                                     HAL_EXTI_RISING_CB_ID,
                                     NotifyInterruptCallback);
    EmwRtalInterface::AssertAlways(status == HAL_OK);
  }
  this->setChipSelectHigh();

  DEBUG_IO_LOG("\n [%6" PRIu32 "] EmwIoSpi::start()<\n\n", HAL_GetTick())
}

void EmwIoSpi::stop(void) noexcept
{
  DEBUG_IO_LOG("\n EmwIoSpi::stop()>\n")

#if defined(EMW_WITH_RTOS)
  if (IoThread != nullptr) {
    IoThreadQuitFlag = true;
    static_cast<void>(EmwRtalInterface::ReleaseSemaphore(TxRxSem));
    while (IoThreadQuitFlag) {
      EmwRtalInterface::DelayTicks(50U);
    }

    EmwRtalInterface::TerminateThread(IoThread);
    EmwRtalInterface::DelayTicks(1U);
  }
#else
  static_cast<void>(EmwRtalInterface::ReleaseSemaphore(TxRxSem));
#endif /* EMW_WITH_RTOS */

  static_cast<void>(EmwRtalInterface::DeleteSemaphore(TransferDoneSem));
  static_cast<void>(EmwRtalInterface::DeleteSemaphore(FowRiseSem));
  static_cast<void>(EmwRtalInterface::DeleteSemaphore(TxRxSem));
  static_cast<void>(EmwRtalInterface::DeleteMutex(TxLock));
  DEBUG_IO_LOG("\n EmwIoSpi::stop()<\n\n")
}

#if defined(EMW_WITH_RTOS)
static void IoThreadFunction(EmwRtalInterface::ThreadFunctionArgument_t argumentPtr) noexcept
{
#if defined(EMW_IO_DEBUG)
  std::setbuf(stdout, nullptr);
  DEBUG_IO_LOG("\n [%6" PRIu32 "] IoThreadFunction()>\n", HAL_GetTick())
#endif /* EMW_IO_DEBUG */
  {
    EmwIoSpi * const THIS = static_cast<EmwIoSpi *>(const_cast<void *>(argumentPtr));

    while (!IoThreadQuitFlag) {
      THIS->processPollingData(EMW_RTAL_TIMEOUT_FOREVER);
    }
    THIS->processPollingData(0U);
    IoThreadQuitFlag = false;
    EmwRtalInterface::ExitThread();
  }
}
#endif /* EMW_WITH_RTOS */

#endif /* EMW_USE_SPI_DMA */
