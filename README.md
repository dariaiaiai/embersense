# EmberSense — FreeRTOS air-quality sensor-node firmware with on-device DSP

[![CI](https://github.com/dariaiaiai/embersense/actions/workflows/ci.yml/badge.svg)](https://github.com/dariaiaiai/embersense/actions/workflows/ci.yml)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)
[![Lang](https://img.shields.io/badge/C-11-blue.svg)](CMakeLists.txt)
[![MCU](https://img.shields.io/badge/target-STM32%20Cortex--M4F-green.svg)](docs/hardware.md)

EmberSense is **bare-metal / FreeRTOS firmware** for an **environmental
air-quality sensor node**. It samples a PM2.5 / CO₂ / temperature / humidity
sensor over **I²C**, runs **on-device DSP** (a real FIR filter, an IIR/EMA
smoother and a radix-2 **FFT**), computes the **Air Quality Index**, and uplinks
CRC-protected telemetry over **LoRa**. It is **host-simulated** for tests and
**cross-compiled for ARM Cortex-M** in CI.

## Overview

EmberSense demonstrates **Computer / Embedded Engineering** (a FreeRTOS task
model, a register-level **HAL**, ring buffers and a microcontroller target that
**cross-compiles with `arm-none-eabi-gcc`**), **Electrical Engineering**
(digital signal processing — FIR/IIR/FFT — and an I²C sensor front-end),
**Environmental Engineering** (PM2.5 → AQI air-quality monitoring) and
**Systems & Technology Engineering** (an end-to-end sensor → DSP → telemetry
pipeline). The firmware is written against a hardware-abstraction layer so the
*same* application and DSP code runs on the MCU and on a laptop; CI builds and
tests the host target **and** cross-compiles the firmware for STM32.

## System Architecture

```mermaid
flowchart LR
    SENS[AQ sensor<br/>PM2.5/CO2/T/RH] -- I2C --> SAMP[sampling_task]
    SAMP -- queue --> DSP[dsp_task<br/>FIR+EMA+FFT+AQI]
    DSP -- queue --> TEL[telemetry_task]
    TEL -- frame+CRC --> LORA[LoRa UART]
```

Three FreeRTOS tasks communicate over queues; the DSP task windows the signal in
a lock-free ring buffer for spectral analysis. Full block diagram + RTOS task
table: [`docs/architecture.md`](docs/architecture.md); board/pin map:
[`docs/hardware.md`](docs/hardware.md).

## Firmware Architecture (Computer Engineering)

Real embedded structure, not a desktop program pretending to be firmware:

- **FreeRTOS task model** — `sampling_task`, `dsp_task`, `telemetry_task`
  ([`firmware/src/app/`](firmware/src/app)) with priorities, `vTaskDelayUntil`
  timing and inter-task **queues**.
- **HAL / driver layer** — `hal/hal.h` with a **register-level STM32**
  implementation ([`hal_stm32.c`](firmware/src/hal/hal_stm32.c): SysTick, GPIO,
  I²C, USART) and a host implementation; the I²C **air-quality sensor driver**
  is in [`drivers/aqsensor.c`](firmware/src/drivers/aqsensor.c).
- **Lock-free SPSC ring buffer** ([`util/ringbuf.h`](firmware/src/util/ringbuf.h))
  for the timer-driven sample stream.
- **Cross-compiles for ARM** — the whole firmware + FreeRTOS kernel + Cortex-M4F
  port builds with `arm-none-eabi-gcc` in CI (see [Cross-compile](#cross-compile-arm)).

## Digital Signal Processing (Electrical Engineering)

Actual DSP on the sensor signal, in [`firmware/src/dsp/`](firmware/src/dsp):

- **FIR filter** — direct-form convolution `y[n] = Σ h[k]·x[n-k]` with a
  circular delay line ([`fir.c`](firmware/src/dsp/fir.c)); impulse response
  verified against the tap set.
- **IIR / EMA** — a single-pole exponential moving average and an RBJ-cookbook
  biquad low-pass ([`iir.c`](firmware/src/dsp/iir.c)).
- **Radix-2 FFT** — in-place iterative Cooley–Tukey
  ([`fft.c`](firmware/src/dsp/fft.c)); a known tone lands in the expected bin and
  forward→inverse round-trips to the original signal.
- **I²C sensor front-end** with fixed-point register decoding.

## Environmental Monitoring

[`firmware/src/aqi.c`](firmware/src/aqi.c) implements the **US-EPA PM2.5 → AQI**
piecewise-linear breakpoint table (Good … Hazardous) and a CO₂ indoor-air
classification. This is the environmental core: the node turns raw particulate
mass concentration into the standard public air-quality index.

## Systems Integration

The end-to-end **sensor → DSP → AQI → telemetry** chain is a single shared
pipeline ([`pipeline.c`](firmware/src/pipeline.c)) feeding a framed, CRC-checked
LoRa uplink ([`comms/frame.c`](firmware/src/comms/frame.c)). The host simulation
drives the identical pipeline from `air_quality.csv`, proving the distributed
sensor **system** round-trips losslessly.

## Build & Test (host simulation)

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build -j
ctest --test-dir build --output-on-failure   # 7 Unity suites
./build/embersense_sim                        # ingest CSV through the pipeline
```

Unity suites cover the FIR impulse response, IIR smoothers, the FFT
(known-tone bin + inverse round-trip), the AQI breakpoints, the frame/CRC
round-trip and corruption detection, the ring buffer, and the full pipeline.

## Cross-compile (ARM)

```bash
sudo apt-get install -y gcc-arm-none-eabi      # or the Arm GNU toolchain
git submodule update --init --recursive        # FreeRTOS-Kernel
cmake -S . -B build-arm -DCMAKE_TOOLCHAIN_FILE=cmake/arm-none-eabi.cmake
cmake --build build-arm -j                     # -> libembersense_fw.a (Cortex-M4F)
```

The firmware (application + register-level HAL + **FreeRTOS kernel + Cortex-M4F
port**) cross-compiles to an `armv7e-m` static library. This compile-only job
runs in CI and is what makes the "real firmware" claim un-fakeable — no board or
flashing required.

## Results

`./build/embersense_sim` ingests 64 rows of synthetic environmental data and
runs the full pipeline:

```
seq   ts(ms)   pm25   co2   temp   rh   AQI  category
  0        0    2.2    686   22.1  52.7    9  Good
 ...
 11     1100   18.3    696   24.7  54.6   64  Moderate

FFT over 64 smoothed samples: dominant bin 3 = 0.469 Hz (period 21.3 samples)
Processed 64 rows, 0 CRC failures.
Pipeline OK: sampling -> I2C driver -> FIR/EMA DSP -> AQI -> frame/CRC -> decode.
```

The FIR+EMA smoother suppresses the fast pollution transient and the FFT
recovers the dominant slow cycle; every telemetry frame round-trips through the
CRC with zero failures.

| Build | Toolchain | Result |
|---|---|---|
| Host tests | gcc/clang + CMake | 7 Unity suites pass (`ctest`) |
| ARM firmware | `arm-none-eabi-gcc` | `libembersense_fw.a` (Cortex-M4F), compile-clean |

---

*Hardware-free by design: the application and DSP run host-side against synthetic
CSV data; the STM32 target is cross-compiled (compile-only) in CI. Real
deployment flashes the same firmware to an STM32F4 sensor node.*
