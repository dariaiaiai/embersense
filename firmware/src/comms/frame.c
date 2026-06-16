#include "comms/frame.h"

uint16_t crc16_ccitt(const uint8_t *data, size_t len)
{
    uint16_t crc = 0xFFFFu;
    for (size_t i = 0; i < len; ++i) {
        crc ^= (uint16_t)data[i] << 8;
        for (int b = 0; b < 8; ++b) {
            if (crc & 0x8000u) {
                crc = (uint16_t)((crc << 1) ^ 0x1021u);
            } else {
                crc = (uint16_t)(crc << 1);
            }
        }
    }
    return crc;
}

static void put_u16(uint8_t *p, uint16_t v)
{
    p[0] = (uint8_t)(v & 0xFFu);
    p[1] = (uint8_t)((v >> 8) & 0xFFu);
}

static void put_u32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)(v & 0xFFu);
    p[1] = (uint8_t)((v >> 8) & 0xFFu);
    p[2] = (uint8_t)((v >> 16) & 0xFFu);
    p[3] = (uint8_t)((v >> 24) & 0xFFu);
}

static uint16_t get_u16(const uint8_t *p)
{
    return (uint16_t)(p[0] | ((uint16_t)p[1] << 8));
}

static uint32_t get_u32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static int16_t clamp_i16(float v)
{
    if (v > 32767.0f) return 32767;
    if (v < -32768.0f) return -32768;
    return (int16_t)v;
}

static uint16_t clamp_u16(float v)
{
    if (v > 65535.0f) return 65535u;
    if (v < 0.0f) return 0u;
    return (uint16_t)v;
}

size_t frame_encode(const telemetry_t *t, uint8_t *out, size_t out_len)
{
    if (out_len < FRAME_SIZE) {
        return 0;
    }
    out[0] = FRAME_SYNC;
    out[1] = FRAME_VERSION;
    out[2] = t->node_id;
    out[3] = t->seq;
    put_u32(&out[4], t->timestamp);
    put_u16(&out[8], clamp_u16(t->pm25 * 10.0f + 0.5f));
    put_u16(&out[10], clamp_u16(t->co2 + 0.5f));
    put_u16(&out[12], (uint16_t)clamp_i16(t->temp_c * 100.0f));
    put_u16(&out[14], clamp_u16(t->humidity * 100.0f + 0.5f));
    put_u16(&out[16], t->aqi);
    uint16_t crc = crc16_ccitt(out, 18);
    put_u16(&out[18], crc);
    return FRAME_SIZE;
}

int frame_decode(const uint8_t *buf, size_t len, telemetry_t *t)
{
    if (len < FRAME_SIZE) {
        return -1;
    }
    if (buf[0] != FRAME_SYNC || buf[1] != FRAME_VERSION) {
        return -2;
    }
    uint16_t crc = crc16_ccitt(buf, 18);
    if (crc != get_u16(&buf[18])) {
        return -3;
    }
    t->node_id = buf[2];
    t->seq = buf[3];
    t->timestamp = get_u32(&buf[4]);
    t->pm25 = (float)get_u16(&buf[8]) / 10.0f;
    t->co2 = (float)get_u16(&buf[10]);
    t->temp_c = (float)(int16_t)get_u16(&buf[12]) / 100.0f;
    t->humidity = (float)get_u16(&buf[14]) / 100.0f;
    t->aqi = get_u16(&buf[16]);
    return 0;
}
