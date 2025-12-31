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
#include "EmwRtalInterface.hpp"
#include "emw_conf.hpp"

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */
#include "cmsis_compiler.h"
#ifdef __cplusplus
}
#endif /* __cplusplus */

#include "FreeRTOS.h"
#include "queue.h"
#include "task.h"
#include "semphr.h"

#if !defined(EMW_RTAL_DEBUG_LOG)
#define EMW_RTAL_DEBUG_LOG(...)
#endif /* EMW_RTAL_DEBUG_LOG */

static constexpr BaseType_t FALSE = 0; /* pdFALSE */
static constexpr BaseType_t PASS = 1; /* pdPASS */
static constexpr BaseType_t TRUE = 1; /* pdTRUE */
static constexpr TickType_t GIVE_BLOCK_TIME = 0U; /* semGIVE_BLOCK_TIME */
static constexpr std::uint8_t QUEUE_TYPE_BASE = 0U; /* queueQUEUE_TYPE_BASE */
static constexpr std::uint8_t QUEUE_TYPE_RECURSIVE_MUTEX = 4U; /* queueQUEUE_TYPE_RECURSIVE_MUTEX */
static constexpr BaseType_t SEND_TO_BACK = 0; /* queueSEND_TO_BACK */

static inline std::uint32_t MilliSecondsToTicks(const std::uint32_t timeoutInMs);

static inline uint32_t MilliSecondsToTicks(const std::uint32_t timeoutInMs)
{
  std::uint64_t ticks = 0U;

  if (1000 == configTICK_RATE_HZ) {
    return timeoutInMs;
  }

  if (timeoutInMs == EMW_RTAL_TIMEOUT_FOREVER) {
    ticks = 0xFFFFFFFFU;
  }
  if (timeoutInMs != 0U) {
    const std::uint64_t tick_freq = configTICK_RATE_HZ;
    ticks = (static_cast<std::uint64_t>(timeoutInMs) * tick_freq) / 1000;
    if (ticks == 0U) {
      ticks = 1U;
    }
    if (ticks >= UINT32_MAX) {
      ticks = UINT32_MAX - 1U;
    }
  }
  return static_cast<uint32_t>(ticks);
}

void EmwRtalInterface::AssertAlways(const bool condition) noexcept
{
  if (!condition) {
    while (true) {}
  }
}

void EmwRtalInterface::Lock(void) noexcept
{
  vTaskSuspendAll();
}

void EmwRtalInterface::UnLock(void) noexcept
{
  static_cast<void>(xTaskResumeAll());
}

EmwRtalInterface::Status EmwRtalInterface::CreateSemaphore(EmwRtalInterface::Semaphore_t &semaphore,
    const char *const semaphoreNamePtr, const std::uint32_t maxCount,
    const std::uint32_t initialCount) noexcept
{
  EmwRtalInterface::Status status = EmwRtalInterface::eERROR;

  EMW_RTAL_DEBUG_LOG("\n EmwRtalInterface::CreateSemaphore()> \"%s\"\n",
                     (semaphoreNamePtr != nullptr) ? semaphoreNamePtr : "")

#if defined(configSUPPORT_DYNAMIC_ALLOCATION) && (configSUPPORT_DYNAMIC_ALLOCATION == 1)
  const QueueHandle_t queue = xQueueCreateCountingSemaphore(maxCount, initialCount);

  if (queue != nullptr) {
    semaphore = queue;
    vQueueAddToRegistry(queue, (semaphoreNamePtr != nullptr) ? semaphoreNamePtr : "");
    status = EmwRtalInterface::eOK;
  }
#endif /* configSUPPORT_DYNAMIC_ALLOCATION */
  return status;
}

EmwRtalInterface::Status EmwRtalInterface::TakeSemaphore(EmwRtalInterface::Semaphore_t &semaphore,
    const std::uint32_t timeoutInMs) noexcept
{
  EmwRtalInterface::Status status;

  if (xQueueSemaphoreTake(semaphore, MilliSecondsToTicks(timeoutInMs)) == PASS) {
    status = EmwRtalInterface::eOK;
  }
  else {
    status = EmwRtalInterface::eERROR;
  }
  return status;
}

EmwRtalInterface::Status EmwRtalInterface::ReleaseSemaphore(EmwRtalInterface::Semaphore_t &semaphore) noexcept
{
  EmwRtalInterface::Status status = EmwRtalInterface::eERROR;

  EMW_RTAL_DEBUG_LOG("\n EmwRtalInterface::ReleaseSemaphore()> \"%s\"\n", pcQueueGetName(semaphore))

  if (xPortIsInsideInterrupt() == TRUE) {
    BaseType_t yield = FALSE;

    if (xQueueGiveFromISR(semaphore, &yield) == PASS) {
      if (yield == TRUE) {
        taskYIELD();
      }
      status = EmwRtalInterface::eOK;
    }
  }
  else {
    if (xQueueGenericSend(semaphore, nullptr, GIVE_BLOCK_TIME, SEND_TO_BACK) == PASS) {
      status = EmwRtalInterface::eOK;
    }
  }
  return status;
}

void EmwRtalInterface::DeleteSemaphore(EmwRtalInterface::Semaphore_t &semaphore) noexcept
{
  EMW_RTAL_DEBUG_LOG("\n EmwRtalInterface::DeleteSemaphore()> \"%s\"\n", pcQueueGetName(semaphore))

  vQueueUnregisterQueue(semaphore);
  vQueueDelete(semaphore);
}

EmwRtalInterface::Status EmwRtalInterface::CreateMutex(EmwRtalInterface::Mutex_t &mutex,
    const char *const mutexNamePtr) noexcept
{
  EmwRtalInterface::Status status = EmwRtalInterface::eERROR;

  EMW_RTAL_DEBUG_LOG("\n EmwRtalInterface::CreateMutex()> \"%s\"\n",
                     (mutexNamePtr != nullptr) ? mutexNamePtr : "")

#if defined(configSUPPORT_DYNAMIC_ALLOCATION) && (configSUPPORT_DYNAMIC_ALLOCATION == 1)
  {
    const QueueHandle_t queue = xQueueCreateMutex(QUEUE_TYPE_RECURSIVE_MUTEX);

    if (queue != nullptr) {
      mutex = queue;
      vQueueAddToRegistry(queue, (mutexNamePtr != nullptr) ? mutexNamePtr : "");
      status = EmwRtalInterface::eOK;
    }
  }
#endif /* configSUPPORT_DYNAMIC_ALLOCATION */
  return status;
}

EmwRtalInterface::Status EmwRtalInterface::TakeMutex(EmwRtalInterface::Mutex_t &mutex,
    const std::uint32_t timeoutInMs) noexcept
{
  EmwRtalInterface::Status status;

  if (xQueueTakeMutexRecursive(mutex, MilliSecondsToTicks(timeoutInMs)) == PASS) {
    status = EmwRtalInterface::eOK;
  }
  else {
    status = EmwRtalInterface::eERROR;
  }
  return status;
}

EmwRtalInterface::Status EmwRtalInterface::ReleaseMutex(EmwRtalInterface::Mutex_t &mutex) noexcept
{
  EmwRtalInterface::Status status;

  if (xQueueGiveMutexRecursive(mutex) == PASS) {
    status = EmwRtalInterface::eOK;
  }
  else {
    status = EmwRtalInterface::eERROR;
  }
  return status;
}

void EmwRtalInterface::DeleteMutex(EmwRtalInterface::Mutex_t &mutex) noexcept
{
  EMW_RTAL_DEBUG_LOG("\n EmwRtalInterface::DeleteMutex()> \"%s\"\n", pcQueueGetName(mutex))

  vQueueUnregisterQueue(mutex);
  vQueueDelete(mutex);
}

EmwRtalInterface::Status EmwRtalInterface::CreateMessageQueue(EmwRtalInterface::Queue_t &queue,
    const char *const queueNamePtr,
    const std::uint32_t messageCount) noexcept
{
  EmwRtalInterface::Status status = EmwRtalInterface::eERROR;

  EMW_RTAL_DEBUG_LOG("\n EmwRtalInterface::CreateMessageQueue()> \"%s\"\n",
                     (queueNamePtr != nullptr) ? queueNamePtr : "")

#if defined(configSUPPORT_DYNAMIC_ALLOCATION) && (configSUPPORT_DYNAMIC_ALLOCATION == 1)
  const QueueHandle_t the_queue = xQueueGenericCreate(messageCount, sizeof(void *), QUEUE_TYPE_BASE);

  if (the_queue != nullptr) {
    vQueueAddToRegistry(the_queue, (queueNamePtr != nullptr) ? queueNamePtr : "");
    queue = the_queue;
    EMW_RTAL_DEBUG_LOG("\n EmwRtalInterface::CreateMessageQueue(): \"%s\" queue %p\n",
                       pcQueueGetName(the_queue), static_cast<void *>(the_queue))
    status = EmwRtalInterface::eOK;
  }
#endif /* configSUPPORT_DYNAMIC_ALLOCATION */
  return status;
}

EmwRtalInterface::Status EmwRtalInterface::PutMessageQueue(EmwRtalInterface::Queue_t &queue,
    const void *const messagePtr,
    const std::uint32_t timeoutInMs) noexcept
{
  EmwRtalInterface::Status status = EmwRtalInterface::eERROR;

  if (messagePtr != nullptr) {
    const void *const item = messagePtr;

    EMW_RTAL_DEBUG_LOG("\n EmwRtalInterface::PutMessageQueue(): pushing %p\n", messagePtr)

    if (xQueueGenericSend(queue, &item, MilliSecondsToTicks(timeoutInMs), SEND_TO_BACK) == PASS) {
      status = EmwRtalInterface::eOK;
    }
  }
  return status;
}

EmwRtalInterface::Status EmwRtalInterface::GetMessageQueue(EmwRtalInterface::Queue_t &queue,
    const std::uint32_t timeoutInMs,
    const void *&messagePtr) noexcept
{
  EmwRtalInterface::Status status = EmwRtalInterface::eERROR;
  void *message_ptr = nullptr;

  messagePtr = nullptr;
  if (xQueueReceive(queue, &message_ptr, MilliSecondsToTicks(timeoutInMs)) == PASS) {
    messagePtr = message_ptr;
    status = EmwRtalInterface::eOK;
    EMW_RTAL_DEBUG_LOG("\n EmwRtalInterface::GetMessageQueue(): popped  %p\n", messagePtr)
  }
  return status;
}

void EmwRtalInterface::DeleteMessageQueue(EmwRtalInterface::Queue_t &queue) noexcept
{
  EMW_RTAL_DEBUG_LOG("\n EmwRtalInterface::DeleteMessageQueue()> \"%s\"\n", pcQueueGetName(queue))

  vQueueUnregisterQueue(queue);
  vQueueDelete(queue);
  EMW_RTAL_DEBUG_LOG("\n EmwRtalInterface::DeleteMessageQueue(): queue %p\n",
                     static_cast<const void *>(queue))
}

EmwRtalInterface::Status EmwRtalInterface::CreateThread(EmwRtalInterface::Thread_t &thread,
    const char *const threadNamePtr,
    const EmwRtalInterface::ThreadFunction_t function,
    const EmwRtalInterface::ThreadFunctionArgument_t argument,
    const std::uint32_t stackSize, const EmwRtalInterface::ThreadPriority_t priority) noexcept
{
  EmwRtalInterface::Status status = EmwRtalInterface::eERROR;

  EMW_RTAL_DEBUG_LOG("\n EmwRtalInterface::CreateThread()> \"%s\"\n",
                     (threadNamePtr != nullptr) ? threadNamePtr : "")

  if ((stackSize >= EMW_RTAL_MINIMAL_THREAD_STACK_SIZE)) {
    const configSTACK_DEPTH_TYPE stack = static_cast<std::uint16_t>(stackSize); /* In number of 32-bits
      words. */
    TaskHandle_t the_thread = nullptr;

    if (xTaskCreate(reinterpret_cast<TaskFunction_t>(function),
                    (threadNamePtr != nullptr) ? threadNamePtr : "",
                    stack, const_cast<void *>(argument), static_cast<UBaseType_t>(priority),
                    &the_thread) == PASS) {
      if (the_thread != nullptr) {
        thread = the_thread;
        status = EmwRtalInterface::eOK;
      }
    }
    else {
      EmwRtalInterface::AssertAlways(false);
    }
  }
  return status;
}

__NO_RETURN void EmwRtalInterface::ExitThread(void) noexcept
{
  vTaskDelete(nullptr);
  for (;;) {;}
}

void EmwRtalInterface::TerminateThread(EmwRtalInterface::Thread_t &thread) noexcept
{
  /* Don't call vTaskDelete() */
  thread = nullptr;
}

void EmwRtalInterface::Delay(const std::uint32_t timeoutInMs) noexcept
{
  vTaskDelay(MilliSecondsToTicks(timeoutInMs));
}

void EmwRtalInterface::DelayTicks(const std::uint32_t count) noexcept
{
  vTaskDelay(count);
}

void *EmwRtalInterface::Malloc(const std::size_t size) noexcept
{
  void *const memory_ptr = pvPortMalloc(size);
  EmwRtalInterface::AssertAlways(memory_ptr != nullptr);
  EMW_RTAL_DEBUG_LOG(" EmwRtalInterface::Malloc(): %p (%" PRIu32 ")\n", memory_ptr,
                     static_cast<std::uint32_t>(size))
  return memory_ptr;
}

void EmwRtalInterface::Free(void *const memoryPtr) noexcept
{
  EMW_RTAL_DEBUG_LOG(" EmwRtalInterface::Free()  : %p\n", memoryPtr)

  vPortFree(memoryPtr);
}
