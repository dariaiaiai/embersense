/*
 * Hardware Abstraction Layer (HAL) -- Computer / Embedded Engineering.
 *
 * The firmware is written entirely against this interface: I2C, UART, GPIO and
 * a millisecond timer. Two implementations satisfy it --
 *   - hal_stm32.c : register-level STM32 Cortex-M4 driver (cross-compiled)
 *   - hal_host.c  : host simulation that feeds synthetic CSV sensor data
 * so the identical application/driver code runs on the MCU and on a laptop.
 */
#ifndef EMBERSENSE_HAL_H
#define EMBERSENSE_HAL_H

#include <stddef.h>
#include <stdint.h>

/* Bring up clocks/peripherals (no-op on host). */
void hal_init(void);

/* Free-running millisecond counter (SysTick on MCU, wall clock on host). */
uint32_t hal_millis(void);

/* Blocking register read: read `len` bytes starting at `reg` from I2C `addr`.
 * Returns 0 on success, negative on bus error. */
int hal_i2c_read(uint8_t addr, uint8_t reg, uint8_t *buf, size_t len);

/* Blocking register write. Returns 0 on success, negative on bus error. */
int hal_i2c_write(uint8_t addr, uint8_t reg, const uint8_t *buf, size_t len);

/* Transmit raw bytes on the telemetry UART (LoRa modem). */
void hal_uart_write(const uint8_t *buf, size_t len);

/* GPIO helpers (status LED, modem reset, ...). */
void hal_gpio_set(uint8_t pin, int value);
int hal_gpio_get(uint8_t pin);

#endif /* EMBERSENSE_HAL_H */
