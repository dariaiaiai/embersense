/*
 * Air-quality sensor driver (I2C) -- Computer / Electrical Engineering.
 *
 * Models a combined particulate + gas sensor ("AQS-1000") on the I2C bus. The
 * driver speaks only through the HAL, so the same code reads a real device on
 * the MCU and a synthetic CSV-backed device on the host.
 *
 * Register map (big-endian), 8 data bytes at AQSENSOR_REG_DATA:
 *   [0..1] PM2.5  (u16, x10  ug/m^3)
 *   [2..3] CO2    (u16, ppm)
 *   [4..5] Temp   (i16, x100 degC)
 *   [6..7] RH     (u16, x100 %)
 */
#ifndef EMBERSENSE_DRIVERS_AQSENSOR_H
#define EMBERSENSE_DRIVERS_AQSENSOR_H

#include <stdint.h>

#define AQSENSOR_I2C_ADDR 0x5Au
#define AQSENSOR_REG_WHOAMI 0x0Fu
#define AQSENSOR_REG_DATA 0x00u
#define AQSENSOR_DATA_LEN 8u
#define AQSENSOR_WHOAMI 0xA1u

typedef struct {
    float pm25;      /* ug/m^3 */
    float co2;       /* ppm    */
    float temp_c;    /* degC   */
    float humidity;  /* %RH    */
} aq_reading_t;

/* Probe the WHOAMI register. Returns 0 if the expected device id is found. */
int aqsensor_init(void);

/* Read and decode one measurement frame. Returns 0 on success. */
int aqsensor_read(aq_reading_t *out);

/* Encode a reading into the 8-byte register image (shared with the host HAL). */
void aqsensor_encode(const aq_reading_t *r, uint8_t buf[AQSENSOR_DATA_LEN]);

#endif /* EMBERSENSE_DRIVERS_AQSENSOR_H */
