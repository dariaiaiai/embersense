cmake_minimum_required(VERSION 3.16)
project(embersense C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

set(FW_SRC ${CMAKE_CURRENT_SOURCE_DIR}/firmware/src)

# Portable signal-processing / domain sources shared by the host build and the
# MCU firmware (DSP, AQI, framing, sensor driver, pipeline).
set(PORTABLE_SOURCES
    ${FW_SRC}/dsp/fir.c
    ${FW_SRC}/dsp/iir.c
    ${FW_SRC}/dsp/fft.c
    ${FW_SRC}/aqi.c
    ${FW_SRC}/comms/frame.c
    ${FW_SRC}/drivers/aqsensor.c
    ${FW_SRC}/pipeline.c
)

if(CMAKE_CROSSCOMPILING)
    # ---- MCU firmware: cross-compiled FreeRTOS image (compile-only) --------
    add_subdirectory(firmware)
else()
    # ---- Host build: simulation + unit tests ------------------------------
    add_library(embersense_core STATIC ${PORTABLE_SOURCES} ${FW_SRC}/hal/hal_host.c)
    target_include_directories(embersense_core PUBLIC ${FW_SRC})
    target_compile_options(embersense_core PRIVATE -Wall -Wextra)
    find_library(LIBM m)
    if(LIBM)
        target_link_libraries(embersense_core PUBLIC ${LIBM})
    endif()

    add_executable(embersense_sim sim/sim_main.c)
    target_compile_options(embersense_sim PRIVATE -Wall -Wextra)
    target_link_libraries(embersense_sim PRIVATE embersense_core)

    enable_testing()
    add_subdirectory(test)
endif()
