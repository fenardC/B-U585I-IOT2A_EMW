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
#pragma once

#include <cstddef>
#include <cstdint>

#if defined(COMPILATION_WITH_FREERTOS)
#define EMW_WITH_RTOS
#if !defined(tskKERNEL_VERSION_NUMBER)
#define tskKERNEL_VERSION_NUMBER "V11.2.0"
#endif /* tskKERNEL_VERSION_NUMBER */
#if !defined(PORTMACROCOMMON_H)
typedef unsigned long UBaseType_t;
#endif /* PORTMACROCOMMON_H */
#if !defined(QUEUE_H)
struct QueueDefinition;
typedef struct QueueDefinition *QueueHandle_t;
#endif /* QUEUE_H */
#if !defined(INC_TASK_H)
/* The old naming convention prevents breaking kernel-aware debuggers. */
struct tskTaskControlBlock;
typedef struct tskTaskControlBlock *TaskHandle_t;
#endif /* INC_TASK_H */

#define RTAL_NAME_STRING "FreeRTOS" "(" tskKERNEL_VERSION_NUMBER  ")"
#define EMW_RTAL_TIMEOUT_FOREVER UINT32_MAX
#define EMW_RTAL_MINIMAL_THREAD_STACK_SIZE (360U + 128U) /**< BUFSIZE + 128 x 32-bit words at least. */

#elif defined(COMPILATION_WITH_NO_OS)
#define EMW_NO_RTOS
#define RTAL_NAME_STRING "NoOS"
#define EMW_RTAL_TIMEOUT_FOREVER UINT32_MAX
#endif /* COMPILATION_WITH_FREERTOS */


class EmwRtalInterface final {
  public:
    enum /*class*/ Status {
      eOK = 0x00U,
      eERROR = 0x01U
    };

#if defined(COMPILATION_WITH_FREERTOS)
  public:
    typedef UBaseType_t ThreadPriority_t;
  public:
    typedef QueueHandle_t Semaphore_t;
  public:
    typedef QueueHandle_t Mutex_t;
  public:
    typedef TaskHandle_t Thread_t;
  public:
    typedef const void *ThreadFunctionArgument_t;
  public:
    typedef QueueHandle_t Queue_t;
#elif defined(COMPILATION_WITH_NO_OS)
  public:
    typedef void (*RunnerHook_t)(void *THIS, const void *argumentPtr, std::uint32_t timeoutInMs);

  public:
    typedef std::uint32_t ThreadPriority_t;
  public:
    typedef struct {
      volatile /*_Atomic*/ std::uint32_t count;
      EmwRtalInterface::RunnerHook_t waiterRunner;
      void *waiterRunnerThis;
      const void *waiterRunnerArgumentPtr;
      const char *namePtr;
    } Semaphore_t;

  public:
    typedef struct {
      volatile /*_Atomic*/ std::uint32_t count;
      EmwRtalInterface::RunnerHook_t reserved;
      void *reservedThis;
      const void *reservedArgumentPtr;
      const char *namePtr;
    } Mutex_t;

  public:
    typedef void *Thread_t;
  public:
    typedef const void *ThreadFunctionArgument_t;
  public:
    typedef struct {
      std::uint32_t elementCountMax;
      std::uint32_t elementCountIn;
      void const * *fifoPtr;
      std::uint32_t readIndex;
      std::uint32_t writeIndex;
      const char *namePtr;
      EmwRtalInterface::RunnerHook_t waiterRunner;
      void *waiterRunnerThis;
      const void *waiterRunnerArgumentPtr;
    } Queue_t;
#endif /* COMPILATION_WITH_FREERTOS */

  public:
    typedef void (*ThreadFunction_t)(EmwRtalInterface::ThreadFunctionArgument_t argument);

#if defined(EMW_NO_RTOS)
  public:
    static Status AddMessageQueueHook(EmwRtalInterface::Queue_t &queue, EmwRtalInterface::RunnerHook_t waiter,
                                      void *THIS, const void *argumentPtr) noexcept;
  public:
    static Status AddSemaphoreHook(EmwRtalInterface::Semaphore_t &semaphore,
                                   EmwRtalInterface::RunnerHook_t waiter, void *THIS, const void *argumentPtr) noexcept;
#endif /* EMW_NO_RTOS */
  public:
    static void AssertAlways(bool condition) noexcept;
  public:
    static Status CreateMessageQueue(EmwRtalInterface::Queue_t &queue, const char *queueNamePtr,
                                     std::uint32_t messageCount) noexcept;
  public:
    static Status CreateMutex(EmwRtalInterface::Mutex_t &mutex, const char *mutexNamePtr) noexcept;
  public:
    static Status CreateSemaphore(EmwRtalInterface::Semaphore_t &semaphore, const char *semaphoreNamePtr,
                                  std::uint32_t max_count, std::uint32_t initial_count) noexcept;
  public:
    static Status CreateThread(EmwRtalInterface::Thread_t &thread, const char *threadNamePtr,
                               EmwRtalInterface::ThreadFunction_t function,
                               EmwRtalInterface::ThreadFunctionArgument_t argument, std::uint32_t stackSize,
                               EmwRtalInterface::ThreadPriority_t priority) noexcept;
  public:
    static void DeleteMessageQueue(EmwRtalInterface::Queue_t &queue) noexcept;
  public:
    static void DeleteMutex(EmwRtalInterface::Mutex_t &mutex) noexcept;
  public:
    static void DeleteSemaphore(EmwRtalInterface::Semaphore_t &semaphore) noexcept;
  public:
    static void Delay(std::uint32_t timeoutInMs) noexcept;
  public:
    static void DelayTicks(std::uint32_t count) noexcept;
  public:
    static /*__NO_RETURN*/ /*status_t*/ void ExitThread(void) noexcept;
  public:
    static void Free(void *memoryPtr) noexcept;
  public:
    static Status GetMessageQueue(EmwRtalInterface::Queue_t &queue, std::uint32_t timeoutInMs,
                                  const void * &messagePtr) noexcept;
  public:
    static void Lock(void) noexcept;
  public:
    static void *Malloc(std::size_t size) noexcept;
  public:
    static Status PutMessageQueue(EmwRtalInterface::Queue_t &queue, const void *messagePtr,
                                  std::uint32_t timeoutInMs) noexcept;
  public:
    static Status ReleaseMutex(EmwRtalInterface::Mutex_t &mutex) noexcept;
  public:
    static Status ReleaseSemaphore(EmwRtalInterface::Semaphore_t &semaphore) noexcept;
  public:
    static Status TakeMutex(EmwRtalInterface::Mutex_t &mutex, std::uint32_t timeoutInMs) noexcept;
  public:
    static Status TakeSemaphore(EmwRtalInterface::Semaphore_t &semaphore, std::uint32_t timeoutInMs) noexcept;
  public:
    static void TerminateThread(EmwRtalInterface::Thread_t &thread) noexcept;
  public:
    static void UnLock(void) noexcept;

  private:
    EmwRtalInterface(void) {};
};

class EmwRtalScopedLock final {
  public:
    inline explicit EmwRtalScopedLock(EmwRtalInterface::Mutex_t &mutex)
      : scopedMutexPtr(&mutex)
    {
      EmwRtalInterface::TakeMutex(*this->scopedMutexPtr, EMW_RTAL_TIMEOUT_FOREVER);
    }

  public:
    inline ~EmwRtalScopedLock(void)
    {
      EmwRtalInterface::ReleaseMutex(*this->scopedMutexPtr);
    }

  private:
    EmwRtalInterface::Mutex_t *scopedMutexPtr;
};
