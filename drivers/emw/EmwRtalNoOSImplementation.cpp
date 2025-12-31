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
#include <cstring>
#include <cstdlib>

#define IMPLEMENT_MUTEX_AS_SEMAPHORE

#if !defined(EMW_RTAL_DEBUG_LOG)
#define EMW_RTAL_DEBUG_LOG(...)
#endif /* EMW_RTAL_DEBUG_LOG */

#define IS_IRQ_MODE() (__get_IPSR() != 0U)
#define IS_IRQ() IS_IRQ_MODE()

void EmwRtalInterface::AssertAlways(const bool condition) noexcept
{
  if (!condition) {
    while (true) {}
  }
}

void EmwRtalInterface::Lock(void) noexcept
{
}

void EmwRtalInterface::UnLock(void) noexcept
{
}

EmwRtalInterface::Status EmwRtalInterface::CreateSemaphore(EmwRtalInterface::Semaphore_t &semaphore,
    const char *const semaphoreNamePtr, const std::uint32_t maxCount,
    const std::uint32_t initialCount) noexcept
{
  static_cast<void>(maxCount);

  semaphore.count = initialCount;
  semaphore.waiterRunner = nullptr;
  semaphore.waiterRunnerThis = nullptr;
  semaphore.waiterRunnerArgumentPtr = nullptr;
  semaphore.namePtr = (semaphoreNamePtr != nullptr) ? semaphoreNamePtr : "";
  EMW_RTAL_DEBUG_LOG("\n EmwRtalInterface::CreateSemaphore()< \"%s\"\n", semaphore.namePtr)
  return EmwRtalInterface::eOK;
}

EmwRtalInterface::Status EmwRtalInterface::TakeSemaphore(EmwRtalInterface::Semaphore_t &semaphore,
    const std::uint32_t timeoutInMs) noexcept
{
  EmwRtalInterface::Status status;

  if (!IS_IRQ()) {
    const std::uint32_t start_ms = HAL_GetTick();

    status = EmwRtalInterface::eOK;
    EMW_RTAL_DEBUG_LOG("\n EmwRtalInterface::TakeSemaphore()> \"%s\"\n", semaphore.namePtr)

    while (semaphore.count < 1U) {
      const std::uint32_t elapsed_in_ms = HAL_GetTick() - start_ms;
      if (elapsed_in_ms > timeoutInMs) {
        status = EmwRtalInterface::eERROR;
        break;
      }
      if (semaphore.waiterRunner != nullptr) {
        EMW_RTAL_DEBUG_LOG("\n EmwRtalInterface::TakeSemaphore()(): RUNNING \"%s\"\n", semaphore.namePtr)

        (*semaphore.waiterRunner)(semaphore.waiterRunnerThis, semaphore.waiterRunnerArgumentPtr,
                                  timeoutInMs - elapsed_in_ms);
      }
    }
    if (status == EmwRtalInterface::eOK) {
      semaphore.count = semaphore.count - 1;
    }
  }
  else {
    status = EmwRtalInterface::eERROR;
  }
  __DMB();
  EMW_RTAL_DEBUG_LOG("\n EmwRtalInterface::TakeSemaphore()< \"%s\"\n", semaphore.namePtr)
  return status;
}

EmwRtalInterface::Status EmwRtalInterface::ReleaseSemaphore(EmwRtalInterface::Semaphore_t &semaphore) noexcept
{
#if defined(EMW_RTAL_DEBUG_LOG)
  if (!IS_IRQ()) {
    EMW_RTAL_DEBUG_LOG("\n EmwRtalInterface::ReleaseSemaphore()> \"%s\"\n", semaphore.namePtr)
  }
#endif /* EMW_RTAL_DEBUG_LOG */

  __DMB();
  semaphore.count = semaphore.count + 1;
  return EmwRtalInterface::eOK;
}

void EmwRtalInterface::DeleteSemaphore(EmwRtalInterface::Semaphore_t &semaphore) noexcept
{
  EMW_RTAL_DEBUG_LOG("\n EmwRtalInterface::DeleteSemaphore()> \"%s\"\n", semaphore.namePtr)

  __DMB();
  semaphore.count = 0U;
  semaphore.waiterRunner = nullptr;
  semaphore.waiterRunnerThis = nullptr;
  semaphore.waiterRunnerArgumentPtr = nullptr;
  semaphore.namePtr = nullptr;
}

EmwRtalInterface::Status EmwRtalInterface::AddSemaphoreHook(EmwRtalInterface::Semaphore_t &semaphore,
    const EmwRtalInterface::RunnerHook_t waiter, void *const THIS, const void *const argumentPtr) noexcept
{
  semaphore.waiterRunner = waiter;
  semaphore.waiterRunnerThis = THIS;
  semaphore.waiterRunnerArgumentPtr = argumentPtr;

  EMW_RTAL_DEBUG_LOG("\n EmwRtalInterface::AddSemaphoreHook()< \"%s\"\n", semaphore.namePtr)
  return EmwRtalInterface::eOK;
}

EmwRtalInterface::Status EmwRtalInterface::CreateMutex(EmwRtalInterface::Mutex_t &mutex,
    const char *const mutexNamePtr) noexcept
{
  EmwRtalInterface::Status status;

#if defined(IMPLEMENT_MUTEX_AS_SEMAPHORE)
  status = EmwRtalInterface::CreateSemaphore(reinterpret_cast<EmwRtalInterface::Semaphore_t &>(mutex),
           mutexNamePtr, 1,
           1);
#else
  mutex.namePtr = (mutexNamePtr != nullptr) ? mutexNamePtr : "";
  status = EmwRtalInterface::eOK;
#endif /* IMPLEMENT_MUTEX_AS_SEMAPHORE */
  return status;
}

EmwRtalInterface::Status EmwRtalInterface::TakeMutex(EmwRtalInterface::Mutex_t &mutex,
    const std::uint32_t timeoutInMs) noexcept
{
  EmwRtalInterface::Status status;

#if defined(IMPLEMENT_MUTEX_AS_SEMAPHORE)
  status = EmwRtalInterface::TakeSemaphore(reinterpret_cast<EmwRtalInterface::Semaphore_t &>(mutex),
           timeoutInMs);
#else
  static_cast<void>(timeoutInMs);
  status = EmwRtalInterface::eOK;
#endif /* IMPLEMENT_MUTEX_AS_SEMAPHORE */
  return status;
}

EmwRtalInterface::Status EmwRtalInterface::ReleaseMutex(EmwRtalInterface::Mutex_t &mutex) noexcept
{
  EmwRtalInterface::Status status;

#if defined(IMPLEMENT_MUTEX_AS_SEMAPHORE)
  status = EmwRtalInterface::ReleaseSemaphore(reinterpret_cast<EmwRtalInterface::Semaphore_t &>(mutex));
#else
  status = EmwRtalInterface::eOK;
#endif /* IMPLEMENT_MUTEX_AS_SEMAPHORE */
  return status;
}

void EmwRtalInterface::DeleteMutex(EmwRtalInterface::Mutex_t &mutex) noexcept
{
#if defined(IMPLEMENT_MUTEX_AS_SEMAPHORE)
  EmwRtalInterface::DeleteSemaphore(reinterpret_cast<EmwRtalInterface::Semaphore_t &>(mutex));
#else
  mutex->namePtr = nullptr;
#endif /* IMPLEMENT_MUTEX_AS_SEMAPHORE */
}

EmwRtalInterface::Status EmwRtalInterface::CreateMessageQueue(EmwRtalInterface::Queue_t &queue,
    const char *const queueNamePtr, const std::uint32_t messageCount) noexcept
{
  EmwRtalInterface::Status status = EmwRtalInterface::eERROR;

  /* Arbitrary set to 16 in this implementation. */
  if ((messageCount > 0U) && (messageCount < 16U)) {
    queue.elementCountMax = 0U;
    queue.elementCountIn = 0U;
    queue.fifoPtr = nullptr;
    queue.readIndex = 0U;
    queue.writeIndex = 0U;
    queue.waiterRunner = nullptr;
    queue.waiterRunnerThis = nullptr;
    queue.waiterRunnerArgumentPtr = nullptr;
    queue.namePtr = (queueNamePtr != nullptr) ? queueNamePtr : "";
    {
      void const **const fifo_ptr = new void const*[messageCount];

      if (fifo_ptr != nullptr) {
        queue.elementCountMax = messageCount;
        queue.fifoPtr = fifo_ptr;

        for (std::uint32_t i = 0U; i < messageCount; i++) {
          EMW_RTAL_DEBUG_LOG("\n EmwRtalInterface::CreateMessageQueue(): FIFO[%" PRIu32 "]: %p -> %p\n",
                             static_cast<std::uint32_t>(i),
                             static_cast<const void *>(&queue.fifoPtr[i]),
                             static_cast<const void *>(&queue.fifoPtr[i]))
        }
        status = EmwRtalInterface::eOK;
      }
    }
  }
  return status;
}

EmwRtalInterface::Status EmwRtalInterface::AddMessageQueueHook(EmwRtalInterface::Queue_t &queue,
    const EmwRtalInterface::RunnerHook_t waiter, void *const THIS, const void *const argumentPtr) noexcept
{
  queue.waiterRunner = waiter;
  queue.waiterRunnerThis = THIS;
  queue.waiterRunnerArgumentPtr = argumentPtr;
  return EmwRtalInterface::eOK;
}

EmwRtalInterface::Status EmwRtalInterface::PutMessageQueue(EmwRtalInterface::Queue_t &queue,
    const void *const messagePtr,
    const std::uint32_t timeoutInMs) noexcept
{
  EmwRtalInterface::Status status = EmwRtalInterface::eERROR;

  if (messagePtr != nullptr) {
    const std::uint32_t start_in_ms = HAL_GetTick();

    status = EmwRtalInterface::eOK;
    while (queue.elementCountIn == queue.elementCountMax) {
      const std::uint32_t elapsed_in_ms = HAL_GetTick() - start_in_ms;
      if (elapsed_in_ms > timeoutInMs) {
        status = EmwRtalInterface::eERROR;
        break;
      }
    }
    if (status == EmwRtalInterface::eOK) {
      EMW_RTAL_DEBUG_LOG("\n EmwRtalInterface::PutMessageQueue(): pushing %p @ %p\n",
                         messagePtr, static_cast<const void *>(&queue.fifoPtr[queue.writeIndex]))
      queue.fifoPtr[queue.writeIndex] = messagePtr;
      queue.elementCountIn++;
      queue.writeIndex = (queue.writeIndex + 1U) % queue.elementCountMax;
    }
  }
  return status;
}

EmwRtalInterface::Status EmwRtalInterface::GetMessageQueue(EmwRtalInterface::Queue_t &queue,
    const std::uint32_t timeoutInMs,
    const void *&messagePtr) noexcept
{
  EmwRtalInterface::Status status = EmwRtalInterface::eERROR;
  const std::uint32_t start_ms = HAL_GetTick();

  messagePtr = nullptr;
  status = EmwRtalInterface::eOK;

  while (queue.elementCountIn == 0U) {
    if ((HAL_GetTick() - start_ms) > timeoutInMs) {
      status = EmwRtalInterface::eERROR;
      break;
    }
    if (queue.waiterRunner != nullptr) {
      EMW_RTAL_DEBUG_LOG("\n EmwRtalInterface::GetMessageQueue(): RUNNING \"%s\"\n", queue.namePtr)
      (*queue.waiterRunner)(queue.waiterRunnerThis, queue.waiterRunnerArgumentPtr,
                            timeoutInMs - (HAL_GetTick() - start_ms));
    }
  }
  if (status == EmwRtalInterface::eOK) {
    messagePtr = queue.fifoPtr[queue.readIndex];
    EMW_RTAL_DEBUG_LOG("\n EmwRtalInterface::GetMessageQueue(): popped  %p @ %p\n",
                       static_cast<const void *>(messagePtr),
                       static_cast<void *>(&queue.fifoPtr[queue.readIndex]))
    queue.elementCountIn--;
    queue.readIndex = (queue.readIndex + 1U) % queue.elementCountMax;
  }
  return status;
}

void EmwRtalInterface::DeleteMessageQueue(EmwRtalInterface::Queue_t &queue) noexcept
{
  delete[](queue.fifoPtr);
  queue.elementCountMax = 0U;
  queue.elementCountIn = 0U;
  queue.fifoPtr = nullptr;
  queue.readIndex = 0U;
  queue.writeIndex = 0U;
  queue.waiterRunner = nullptr;
  queue.waiterRunnerThis = nullptr;
  queue.waiterRunnerArgumentPtr = nullptr;
  queue.namePtr = nullptr;
}

EmwRtalInterface::Status EmwRtalInterface::CreateThread(EmwRtalInterface::Thread_t &thread,
    const char *const threadNamePtr, const EmwRtalInterface::ThreadFunction_t function,
    const EmwRtalInterface::ThreadFunctionArgument_t argument, const std::uint32_t stackSize,
    const EmwRtalInterface::ThreadPriority_t priority) noexcept
{
  static_cast<void>(thread);
  static_cast<void>(threadNamePtr);
  static_cast<void>(function);
  static_cast<void>(argument);
  static_cast<void>(stackSize);
  static_cast<void>(priority);

  return EmwRtalInterface::eOK;
}

/*__NO_RETURN*/ void EmwRtalInterface::ExitThread(void) noexcept
{
  return;
}

void EmwRtalInterface::TerminateThread(EmwRtalInterface::Thread_t &thread) noexcept
{
  static_cast<void>(thread);
}

void EmwRtalInterface::Delay(const std::uint32_t timeoutInMs) noexcept
{
  HAL_Delay(timeoutInMs);
}

void EmwRtalInterface::DelayTicks(const std::uint32_t count) noexcept
{
  HAL_Delay(count);
}

void *EmwRtalInterface::Malloc(const std::size_t size) noexcept
{
  auto const memory_ptr = new (std::nothrow) std::uint8_t[size];
  EmwRtalInterface::AssertAlways(memory_ptr != nullptr);
  EMW_RTAL_DEBUG_LOG(" EmwRtalInterface::Malloc(): %p (%" PRIu32 ")\n", memory_ptr,
                     static_cast<std::uint32_t>(size))
  return static_cast<void *>(memory_ptr);
}

void EmwRtalInterface::Free(void *const memoryPtr) noexcept
{
  EMW_RTAL_DEBUG_LOG(" EmwRtalInterface::Free()  : %p\n", memoryPtr)

  delete[] static_cast<std::uint8_t *>(memoryPtr);
}
