#include "drivers/aqsensor.h"

#include "hal/hal.h"

static uint16_t be_u16(const uint8_t *p)
{
    return (uint16_t)(((uint16_t)p[0] << 8) | p[1]);
}

static void put_be_u16(uint8_t *p, uint16_t v)
{
    p[0] = (uint8_t)((v >> 8) & 0xFFu);
    p[1] = (uint8_t)(v & 0xFFu);
}

int aqsensor_init(void)
{
    uint8_t id = 0;
    int rc = hal_i2c_read(AQSENSOR_I2C_ADDR, AQSENSOR_REG_WHOAMI, &id, 1);
    if (rc != 0) {
        return rc;
    }
    return (id == AQSENSOR_WHOAMI) ? 0 : -1;
}

int aqsensor_read(aq_reading_t *out)
{
    uint8_t raw[AQSENSOR_DATA_LEN];
    int rc = hal_i2c_read(AQSENSOR_I2C_ADDR, AQSENSOR_REG_DATA, raw, AQSENSOR_DATA_LEN);
    if (rc != 0) {
        return rc;
    }
    out->pm25 = (float)be_u16(&raw[0]) / 10.0f;
    out->co2 = (float)be_u16(&raw[2]);
    out->temp_c = (float)(int16_t)be_u16(&raw[4]) / 100.0f;
    out->humidity = (float)be_u16(&raw[6]) / 100.0f;
    return 0;
}

void aqsensor_encode(const aq_reading_t *r, uint8_t buf[AQSENSOR_DATA_LEN])
{
    float pm = r->pm25 * 10.0f + 0.5f;
    float rh = r->humidity * 100.0f + 0.5f;
    put_be_u16(&buf[0], (uint16_t)(pm < 0.0f ? 0.0f : pm));
    put_be_u16(&buf[2], (uint16_t)(r->co2 < 0.0f ? 0.0f : r->co2 + 0.5f));
    put_be_u16(&buf[4], (uint16_t)(int16_t)(r->temp_c * 100.0f));
    put_be_u16(&buf[6], (uint16_t)(rh < 0.0f ? 0.0f : rh));
}
