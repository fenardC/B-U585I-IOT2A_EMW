cmake_minimum_required(VERSION 3.28)

set(PROJECT_NAME emw_uart_freertos)

# Customize the toolchain
set(MCPU_FLAGS "-mcpu=cortex-m33 -mthumb")
set(VFP_FLAGS "-mfloat-abi=hard -mfpu=fpv5-sp-d16")
set(LD_FLAGS "-T${CMAKE_CURRENT_SOURCE_DIR}/STM32U585AIIXQ_FLASH.ld -Wl,-Map=${PROJECT_NAME}.map")
set(SPEC_FLAGS "--specs=nosys.specs") ## "--specs=nano_c_standard_cpp.specs"

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_EXTENSIONS OFF)
set(CMAKE_C_STANDARD_REQUIRED ON)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_TOOLCHAIN_FILE "${CMAKE_SOURCE_DIR}/../cmake_hardware_board/arm-gcc-cortex-toolchain.cmake")


project(${PROJECT_NAME} C CXX ASM)

add_definitions(-DCOMPILATION_WITH_EMW -DCOMPILATION_WITH_FREERTOS -DCOMPILATION_WITH_UART -DSTM32U585xx -DUSE_HAL_DRIVER -DSTM32_THREAD_SAFE_STRATEGY=4)
add_compile_options("-Wextra" "-pedantic" "-Wmissing-declarations" "-Wredundant-decls")

set(APPLICATION_CORE_INC_PATH "${CMAKE_SOURCE_DIR}/../B-U585I-IOT2A/inc")
set(APPLICATION_CORE_SRC_PATH "${CMAKE_SOURCE_DIR}/../B-U585I-IOT2A/src")
set(APPLICATION_EMW_INC_PATH "${CMAKE_SOURCE_DIR}/../applications/emw")
set(APPLICATION_EMW_SRC_PATH "${CMAKE_SOURCE_DIR}/../applications/emw")
set(DRIVER_CMSIS_INC_PATH "${CMAKE_SOURCE_DIR}/../drivers/cmsis/include")
set(DRIVER_CMSIS_DEVICE_STM32U5_INC_PATH "${CMAKE_SOURCE_DIR}/../drivers/cmsis/device/st/stm32u5xx/include")
set(DRIVER_EMW_INC_PATH "${CMAKE_SOURCE_DIR}/../drivers/emw")
set(DRIVER_EMW_SRC_PATH "${CMAKE_SOURCE_DIR}/../drivers/emw")
set(DRIVER_HAL_STM32U5_INC_PATH "${CMAKE_SOURCE_DIR}/../drivers/stm32u5xx_hal_driver/inc")
set(DRIVER_HAL_STM32U5_SRC_PATH "${CMAKE_SOURCE_DIR}/../drivers/stm32u5xx_hal_driver/src")
set(COMPILER_INC_PATH "${CMAKE_SOURCE_DIR}/../compiler")
set(COMPILER_SRC_PATH "${CMAKE_SOURCE_DIR}/../compiler")
set(FREERTOS_KERNEL_INC_PATH "${CMAKE_SOURCE_DIR}/../middlewares/freertos/source/include")
set(FREERTOS_KERNEL_SRC_PATH "${CMAKE_SOURCE_DIR}/../middlewares/freertos/source")
set(FREERTOS_KERNEL_PORT_INC_PATH "${CMAKE_SOURCE_DIR}/../middlewares/freertos/source/portable/GCC/ARM_CM33_NTZ/non_secure")
set(FREERTOS_KERNEL_PORT_SRC_PATH "${CMAKE_SOURCE_DIR}/../middlewares/freertos/source/portable/GCC/ARM_CM33_NTZ/non_secure")
set(FREERTOS_KERNEL_MEM_MAN_SRC_PATH "${CMAKE_SOURCE_DIR}/../middlewares/freertos/source/portable/MemMang/")

add_executable(${PROJECT_NAME}
  ${APPLICATION_CORE_SRC_PATH}/app_freertos.c
  ${APPLICATION_CORE_SRC_PATH}/Console.cpp
  ${APPLICATION_CORE_SRC_PATH}/dcache.c
  ${APPLICATION_CORE_SRC_PATH}/gpdma.c
  ${APPLICATION_CORE_SRC_PATH}/gpio.c
  ${APPLICATION_CORE_SRC_PATH}/icache.c
  ${APPLICATION_CORE_SRC_PATH}/main.cpp
  ${APPLICATION_CORE_SRC_PATH}/rng.c
  ${APPLICATION_CORE_SRC_PATH}/spi.c
  ${APPLICATION_CORE_SRC_PATH}/startup_stm32u585aiixq.s
  ${APPLICATION_CORE_SRC_PATH}/stm32u5xx_hal_msp.c
  ${APPLICATION_CORE_SRC_PATH}/stm32u5xx_hal_timebase_tim.c
  ${APPLICATION_CORE_SRC_PATH}/stm32u5xx_it.c
  ${APPLICATION_CORE_SRC_PATH}/system_stm32u5xx.c
  ${APPLICATION_CORE_SRC_PATH}/tim.c
  ${APPLICATION_CORE_SRC_PATH}/usart1.c
  ${APPLICATION_CORE_SRC_PATH}/usart1_msp.c
  ${APPLICATION_CORE_SRC_PATH}/usart3.c
  ${APPLICATION_CORE_SRC_PATH}/usart3_msp.c
  ${APPLICATION_CORE_SRC_PATH}/wifi_emw.cpp
  ${APPLICATION_EMW_SRC_PATH}/AppConsoleDownload.cpp
  ${APPLICATION_EMW_SRC_PATH}/AppConsoleEcho.cpp
  ${APPLICATION_EMW_SRC_PATH}/AppTcpSocket.cpp
  ${APPLICATION_EMW_SRC_PATH}/AppConsolePing.cpp
  ${APPLICATION_EMW_SRC_PATH}/AppConsoleScan.cpp
  ${APPLICATION_EMW_SRC_PATH}/AppConsoleStats.cpp
  ${APPLICATION_EMW_SRC_PATH}/AppConsoleTls.cpp
  ${APPLICATION_EMW_SRC_PATH}/AppWiFiEmw.cpp
  ${DRIVER_EMW_SRC_PATH}/EmwAddress.cpp
  ${DRIVER_EMW_SRC_PATH}/EmwApiCore.cpp
  ${DRIVER_EMW_SRC_PATH}/EmwApiEmw.cpp
  ${DRIVER_EMW_SRC_PATH}/EmwCoreHci.cpp
  ${DRIVER_EMW_SRC_PATH}/EmwCoreIpc.cpp
  ${DRIVER_EMW_SRC_PATH}/EmwIoSpiHardware.cpp
  ${DRIVER_EMW_SRC_PATH}/EmwIoSpi.cpp
  ${DRIVER_EMW_SRC_PATH}/EmwIoUartHardware.cpp
  ${DRIVER_EMW_SRC_PATH}/EmwIoUart.cpp
  ${DRIVER_EMW_SRC_PATH}/EmwSlip.cpp
  ${DRIVER_EMW_SRC_PATH}/EmwNetworkEmwImplementation.cpp
  ${DRIVER_EMW_SRC_PATH}/EmwRtalFreeRTOSImplementation.cpp
  ${DRIVER_HAL_STM32U5_SRC_PATH}/stm32u5xx_hal.c
  ${DRIVER_HAL_STM32U5_SRC_PATH}/stm32u5xx_hal_cortex.c
  ${DRIVER_HAL_STM32U5_SRC_PATH}/stm32u5xx_hal_dcache.c
  ${DRIVER_HAL_STM32U5_SRC_PATH}/stm32u5xx_hal_dma.c
  ${DRIVER_HAL_STM32U5_SRC_PATH}/stm32u5xx_hal_dma_ex.c
  ${DRIVER_HAL_STM32U5_SRC_PATH}/stm32u5xx_hal_exti.c
  ${DRIVER_HAL_STM32U5_SRC_PATH}/stm32u5xx_hal_flash.c
  ${DRIVER_HAL_STM32U5_SRC_PATH}/stm32u5xx_hal_flash_ex.c
  ${DRIVER_HAL_STM32U5_SRC_PATH}/stm32u5xx_hal_gpio.c
  ${DRIVER_HAL_STM32U5_SRC_PATH}/stm32u5xx_hal_icache.c
  ${DRIVER_HAL_STM32U5_SRC_PATH}/stm32u5xx_hal_pwr.c
  ${DRIVER_HAL_STM32U5_SRC_PATH}/stm32u5xx_hal_pwr_ex.c
  ${DRIVER_HAL_STM32U5_SRC_PATH}/stm32u5xx_hal_rcc.c
  ${DRIVER_HAL_STM32U5_SRC_PATH}/stm32u5xx_hal_rcc_ex.c
  ${DRIVER_HAL_STM32U5_SRC_PATH}/stm32u5xx_hal_rng.c
  ${DRIVER_HAL_STM32U5_SRC_PATH}/stm32u5xx_hal_rng_ex.c
  ${DRIVER_HAL_STM32U5_SRC_PATH}/stm32u5xx_hal_spi.c
  ${DRIVER_HAL_STM32U5_SRC_PATH}/stm32u5xx_hal_spi_ex.c
  ${DRIVER_HAL_STM32U5_SRC_PATH}/stm32u5xx_hal_tim.c
  ${DRIVER_HAL_STM32U5_SRC_PATH}/stm32u5xx_hal_tim_ex.c
  ${DRIVER_HAL_STM32U5_SRC_PATH}/stm32u5xx_hal_uart.c
  ${DRIVER_HAL_STM32U5_SRC_PATH}/stm32u5xx_hal_uart_ex.c
  ${COMPILER_SRC_PATH}/newlib_lock_glue.c
  ${COMPILER_SRC_PATH}/stdin_uart.c
  ${COMPILER_SRC_PATH}/stdout_uart.c
  ${COMPILER_SRC_PATH}/syscalls.c
  ${COMPILER_SRC_PATH}/sysmem.c
  ${FREERTOS_KERNEL_SRC_PATH}/croutine.c
  ${FREERTOS_KERNEL_SRC_PATH}/event_groups.c
  ${FREERTOS_KERNEL_SRC_PATH}/list.c
  ${FREERTOS_KERNEL_SRC_PATH}/queue.c
  ${FREERTOS_KERNEL_SRC_PATH}/stream_buffer.c
  ${FREERTOS_KERNEL_SRC_PATH}/tasks.c
  ${FREERTOS_KERNEL_SRC_PATH}/timers.c
  ${FREERTOS_KERNEL_PORT_SRC_PATH}/port.c
  ${FREERTOS_KERNEL_PORT_SRC_PATH}/portasm.c
  ${FREERTOS_KERNEL_MEM_MAN_SRC_PATH}/heap_4.c
)

target_include_directories(${PROJECT_NAME}
  PUBLIC
  ${APPLICATION_CORE_INC_PATH}
  ${APPLICATION_EMW_INC_PATH}
  ${DRIVER_CMSIS_INC_PATH}
  ${DRIVER_CMSIS_DEVICE_STM32U5_INC_PATH}
  ${DRIVER_EMW_INC_PATH}
  ${DRIVER_HAL_STM32U5_INC_PATH}
  ${COMPILER_INC_PATH}
  ${FREERTOS_KERNEL_INC_PATH}
  ${FREERTOS_KERNEL_PORT_INC_PATH}
)

set(CMAKE_BUILD_TYPE "Release" CACHE STRING "" FORCE)

set_target_properties(${PROJECT_NAME} PROPERTIES SUFFIX .elf)

add_custom_command(TARGET ${PROJECT_NAME}
  POST_BUILD
  COMMAND ${CMAKE_SIZE_UTIL} --format=berkeley $<TARGET_FILE:${PROJECT_NAME}>
)

add_custom_command(TARGET ${PROJECT_NAME}
  POST_BUILD
  COMMAND ${CMAKE_OBJDUMP} -h -S $<TARGET_FILE:${PROJECT_NAME}> > ${PROJECT_NAME}.list
)

add_custom_command(TARGET ${PROJECT_NAME}
  POST_BUILD
  COMMAND ${CMAKE_OBJCOPY} -O binary $<TARGET_FILE:${PROJECT_NAME}> ${PROJECT_NAME}.bin
)
