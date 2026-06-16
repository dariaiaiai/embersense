/*
 * Sensor signal-processing pipeline -- Systems Integration.
 *
 * The single code path shared by the on-device DSP task and the host
 * simulation: raw sensor reading -> FIR + EMA smoothing (DSP) -> AQI
 * (environmental) -> telemetry record ready for framing. Keeping this in one
 * place is what lets the host build exercise the *identical* pipeline the
 * firmware runs on the MCU.
 */
#ifndef EMBERSENSE_PIPELINE_H
#define EMBERSENSE_PIPELINE_H

#include <stdint.h>

#include "comms/frame.h"
#include "dsp/fir.h"
#include "dsp/iir.h"
#include "drivers/aqsensor.h"

#define PIPELINE_FIR_TAPS 8

typedef struct {
    fir_t fir;
    ema_t ema;
    float fir_taps[PIPELINE_FIR_TAPS];
    uint8_t node_id;
    uint8_t seq;
} aq_pipeline_t;

/* Initialise the pipeline (designs the smoothing filters). */
void pipeline_init(aq_pipeline_t *p, uint8_t node_id);

/* Process one reading at time `ts` (ms) into a telemetry record with the
 * smoothed PM2.5 and its AQI. Advances the sequence counter. */
void pipeline_process(aq_pipeline_t *p, const aq_reading_t *r, uint32_t ts,
                      telemetry_t *out);

#endif /* EMBERSENSE_PIPELINE_H */
