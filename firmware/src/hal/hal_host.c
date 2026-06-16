/*
 * Host-simulation HAL implementation.
 *
 * Emulates the I2C air-quality sensor (backed by an in-memory register image),
 * a millisecond clock and the LoRa UART (captured for inspection). Selected by
 * the CMake `host` build; never cross-compiled for the MCU.
 */
#include "hal/hal_host.h"

#include <string.h>

#include "drivers/aqsensor.h"
#include "hal/hal.h"

static uint8_t s_sensor_regs[AQSENSOR_DATA_LEN];
static uint32_t s_millis;
static uint8_t s_uart_buf[256];
static size_t s_uart_len;

void hal_init(void)
{
    memset(s_sensor_regs, 0, sizeof(s_sensor_regs));
    s_millis = 0;
    s_uart_len = 0;
}

uint32_t hal_millis(void)
{
    return s_millis;
}

int hal_i2c_read(uint8_t addr, uint8_t reg, uint8_t *buf, size_t len)
{
    if (addr != AQSENSOR_I2C_ADDR) {
        return -1;
    }
    if (reg == AQSENSOR_REG_WHOAMI && len >= 1) {
        buf[0] = AQSENSOR_WHOAMI;
        return 0;
    }
    if (reg == AQSENSOR_REG_DATA && len <= AQSENSOR_DATA_LEN) {
        memcpy(buf, s_sensor_regs, len);
        return 0;
    }
    return -2;
}

int hal_i2c_write(uint8_t addr, uint8_t reg, const uint8_t *buf, size_t len)
{
    (void)addr;
    (void)reg;
    (void)buf;
    (void)len;
    return 0;  /* configuration writes are accepted and ignored in simulation */
}

void hal_uart_write(const uint8_t *buf, size_t len)
{
    if (len > sizeof(s_uart_buf)) {
        len = sizeof(s_uart_buf);
    }
    memcpy(s_uart_buf, buf, len);
    s_uart_len = len;
}

void hal_gpio_set(uint8_t pin, int value)
{
    (void)pin;
    (void)value;
}

int hal_gpio_get(uint8_t pin)
{
    (void)pin;
    return 0;
}

/* --- host-only controls ------------------------------------------------- */
void hal_host_set_reading(const aq_reading_t *r)
{
    aqsensor_encode(r, s_sensor_regs);
}

void hal_host_set_millis(uint32_t ms)
{
    s_millis = ms;
}

size_t hal_host_last_uart(uint8_t *out, size_t max)
{
    size_t n = s_uart_len < max ? s_uart_len : max;
    memcpy(out, s_uart_buf, n);
    return n;
}
