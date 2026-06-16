# EmberSense Architecture

EmberSense is firmware for an **environmental air-quality sensor node**. It runs
a FreeRTOS task model on an STM32 Cortex-M4F, conditions the sensor signal with
on-device DSP, classifies it to an Air Quality Index, and uplinks framed
telemetry over LoRa. The same application/DSP code runs host-side against
synthetic data for test and CI.

## Data flow

```mermaid
flowchart LR
    SENS[AQ sensor<br/>PM2.5 / CO2 / T / RH] -- I2C --> DRV[aqsensor driver<br/>behind HAL]
    DRV --> SAMP[sampling_task<br/>timer-driven]
    SAMP -- reading queue --> DSP[dsp_task<br/>FIR + EMA + FFT]
    DSP --> AQI[AQI classify<br/>PM2.5 -> AQI]
    AQI -- telemetry queue --> TEL[telemetry_task]
    TEL --> FRAME[frame + CRC-16]
    FRAME -- UART --> LORA[LoRa modem]
    subgraph HAL["Hardware Abstraction Layer"]
        H1[hal_stm32.c<br/>register-level]
        H2[hal_host.c<br/>CSV simulation]
    end
    DRV -.-> HAL
```

## FreeRTOS task table

| Task | Priority | Period / trigger | Responsibility | Key modules |
|---|---|---|---|---|
| `sampling_task` | 3 (high) | every 100 ms (`vTaskDelayUntil`) | read the I2C sensor, enqueue a reading | `drivers/aqsensor`, `hal` |
| `dsp_task` | 2 | blocks on reading queue | FIR + EMA smoothing, PM2.5→AQI, FFT of the windowed signal | `dsp/fir`, `dsp/iir`, `dsp/fft`, `aqi`, `pipeline` |
| `telemetry_task` | 1 (low) | blocks on telemetry queue | frame + CRC, transmit over LoRa UART | `comms/frame`, `hal` |
| FreeRTOS idle/timer | 0 / 3 | kernel | idle, software timers | kernel |

Inter-task communication uses two FreeRTOS queues
(`reading_q`, `telemetry_q`); the DSP task additionally windows the smoothed
PM2.5 stream in a lock-free SPSC ring buffer (`util/ringbuf.h`) for spectral
analysis.

## Signal-processing pipeline

```
raw PM2.5 ──▶ FIR moving-average (8 taps) ──▶ EMA (alpha=0.3) ──▶ AQI breakpoints
                                              │
                                              └──▶ ring-buffer window ──▶ radix-2 FFT ──▶ dominant cycle
```

The FIR + EMA cascade is a low-pass smoother that removes sensor noise; the
radix-2 FFT extracts the dominant pollution cycle from the smoothed stream.

## Portability / HAL

All application, driver and DSP code is written against `hal/hal.h`
(I2C / UART / GPIO / millisecond timer). Two implementations satisfy it:

* `hal_stm32.c` — register-level STM32F4 driver (SysTick, GPIO, I2C, USART).
  Cross-compiled for `arm-none-eabi` in CI.
* `hal_host.c` — host simulation that serves an in-memory sensor register image
  fed from `air_quality.csv` and captures the LoRa UART bytes.

This is what lets the **identical** pipeline run on the MCU and in CI without
hardware.

## Build targets

| Target | Toolchain | Output | What it proves |
|---|---|---|---|
| host | system gcc/clang + CMake | `embersense_sim` + Unity tests | DSP/AQI/framing correctness |
| arm | `arm-none-eabi-gcc` + `cmake/arm-none-eabi.cmake` | `libembersense_fw.a` (Cortex-M4F) | real firmware cross-compiles |
