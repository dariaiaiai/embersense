# MCU firmware target (STM32 Cortex-M4F). Built as a static library so it
# cross-compiles every translation unit -- application, register-level HAL and
# the full FreeRTOS kernel -- without requiring a linker script or flashing.

set(FW_SRC ${CMAKE_CURRENT_SOURCE_DIR}/src)
set(FREERTOS ${CMAKE_SOURCE_DIR}/third_party/FreeRTOS-Kernel)
set(FREERTOS_PORT ${FREERTOS}/portable/GCC/ARM_CM4F)

if(NOT EXISTS ${FREERTOS}/tasks.c)
    message(FATAL_ERROR
        "FreeRTOS-Kernel submodule missing. Run: git submodule update --init --recursive")
endif()

add_library(embersense_fw STATIC
    # portable application / DSP
    ${FW_SRC}/dsp/fir.c
    ${FW_SRC}/dsp/iir.c
    ${FW_SRC}/dsp/fft.c
    ${FW_SRC}/aqi.c
    ${FW_SRC}/comms/frame.c
    ${FW_SRC}/drivers/aqsensor.c
    ${FW_SRC}/pipeline.c
    # MCU-specific
    ${FW_SRC}/hal/hal_stm32.c
    ${FW_SRC}/main.c
    ${FW_SRC}/app/sampling_task.c
    ${FW_SRC}/app/dsp_task.c
    ${FW_SRC}/app/telemetry_task.c
    # FreeRTOS kernel + Cortex-M4F port + heap
    ${FREERTOS}/tasks.c
    ${FREERTOS}/queue.c
    ${FREERTOS}/list.c
    ${FREERTOS}/timers.c
    ${FREERTOS}/event_groups.c
    ${FREERTOS_PORT}/port.c
    ${FREERTOS}/portable/MemMang/heap_4.c
)

target_include_directories(embersense_fw PUBLIC
    ${FW_SRC}
    ${CMAKE_CURRENT_SOURCE_DIR}/config
    ${FREERTOS}/include
    ${FREERTOS_PORT}
)

# Strict warnings on our own code; the freestanding flag suits bare metal.
target_compile_options(embersense_fw PRIVATE -Wall -Wextra -ffreestanding)
