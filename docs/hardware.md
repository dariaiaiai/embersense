# EmberSense Hardware

The firmware targets a low-power **STM32F4 (Cortex-M4F)** sensor node. The HAL
abstracts the board, so the application is portable; this document records the
reference hardware and pin map the `hal_stm32.c` implementation assumes.

## Reference bill of materials

| Block | Part (reference) | Interface |
|---|---|---|
| MCU | STM32F411 (Cortex-M4F @ up to 100 MHz, FPU) | — |
| Particulate + gas sensor | "AQS-1000" PM2.5 / CO2 / T / RH combo (I2C) | I2C1 @ 100 kHz |
| Radio | LoRa modem (SX127x class) | USART2 @ 115200 |
| Status LED | on-board user LED | GPIOB |
| Power | Li-ion + solar harvester (field), USB (bench) | — |

## Pin map (reference)

| Signal | MCU pin | Peripheral | Notes |
|---|---|---|---|
| I2C1_SCL | PB6 | I2C1 | sensor clock |
| I2C1_SDA | PB7 | I2C1 | sensor data |
| USART2_TX | PA2 | USART2 | LoRa uplink |
| USART2_RX | PA3 | USART2 | LoRa downlink |
| STATUS_LED | PB0 | GPIO out | sampling heartbeat |
| MODEM_RST | PB1 | GPIO out | radio reset |

## Sensor register map (AQS-1000)

8 data bytes at register `0x00`, big-endian:

| Bytes | Field | Encoding |
|---|---|---|
| 0–1 | PM2.5 | u16, ×10 µg/m³ |
| 2–3 | CO₂ | u16, ppm |
| 4–5 | Temperature | i16, ×100 °C |
| 6–7 | Humidity | u16, ×100 %RH |

`WHOAMI` register `0x0F` returns `0xA1`.

## Timing

* SysTick configured for a 1 kHz tick (`configTICK_RATE_HZ = 1000`).
* Sampling cadence: 100 ms (10 Hz), set by `SAMPLING_PERIOD_MS`.
* FFT window: 64 samples (≈ 6.4 s) at the 10 Hz sample rate.

## Telemetry frame (LoRa uplink)

20-byte little-endian frame: `sync(0x7E)`, `version`, `node_id`, `seq`,
`timestamp(u32)`, `pm25(u16 ×10)`, `co2(u16)`, `temp(i16 ×100)`,
`humidity(u16 ×100)`, `aqi(u16)`, `CRC-16/CCITT(u16)`.

> Cross-compilation is **compile-only** in CI (no flashing): the firmware is
> built as a static library to prove it targets real Cortex-M hardware without
> requiring a board.
