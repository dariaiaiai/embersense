/*
 * Telemetry frame encode/decode -- Systems Integration / telemetry.
 *
 * Compact binary frame for the LoRa uplink: a sync header, a fixed-layout
 * sensor payload and a CRC-16/CCITT trailer. The same frame is produced
 * on-device by the telemetry task and decoded by the host simulation, proving
 * the end-to-end sensor -> DSP -> AQI -> radio pipeline round-trips losslessly.
 */
#ifndef EMBERSENSE_COMMS_FRAME_H
#define EMBERSENSE_COMMS_FRAME_H

#include <stddef.h>
#include <stdint.h>

#define FRAME_SYNC 0x7Eu
#define FRAME_VERSION 0x01u
#define FRAME_SIZE 20u  /* total bytes incl. header + CRC */

typedef struct {
    uint8_t node_id;
    uint8_t seq;
    uint32_t timestamp;
    float pm25;      /* ug/m^3   */
    float co2;       /* ppm      */
    float temp_c;    /* degC     */
    float humidity;  /* %RH      */
    uint16_t aqi;    /* computed AQI */
} telemetry_t;

/* CRC-16/CCITT-FALSE (poly 0x1021, init 0xFFFF). */
uint16_t crc16_ccitt(const uint8_t *data, size_t len);

/* Encode a telemetry record into out (>= FRAME_SIZE). Returns bytes written. */
size_t frame_encode(const telemetry_t *t, uint8_t *out, size_t out_len);

/* Decode/validate a frame into t. Returns 0 on success, negative on error. */
int frame_decode(const uint8_t *buf, size_t len, telemetry_t *t);

#endif /* EMBERSENSE_COMMS_FRAME_H */
