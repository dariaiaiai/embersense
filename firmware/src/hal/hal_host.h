/*
 * Host-simulation HAL controls (test/sim only).
 *
 * Lets the host harness inject synthetic sensor readings and the millisecond
 * clock, and capture the bytes the firmware "transmits" over the LoRa UART so
 * the uplink frame can be decoded back.
 */
#ifndef EMBERSENSE_HAL_HOST_H
#define EMBERSENSE_HAL_HOST_H

#include <stddef.h>
#include <stdint.h>

#include "drivers/aqsensor.h"

/* Load the value the simulated I2C sensor will report on the next read. */
void hal_host_set_reading(const aq_reading_t *r);

/* Set the value returned by hal_millis(). */
void hal_host_set_millis(uint32_t ms);

/* Copy the most recently transmitted UART payload into out; returns length. */
size_t hal_host_last_uart(uint8_t *out, size_t max);

#endif /* EMBERSENSE_HAL_HOST_H */
