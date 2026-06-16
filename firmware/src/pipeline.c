#include "pipeline.h"

#include "aqi.h"

void pipeline_init(aq_pipeline_t *p, uint8_t node_id)
{
    fir_design_moving_average(p->fir_taps, PIPELINE_FIR_TAPS);
    fir_init(&p->fir, p->fir_taps, PIPELINE_FIR_TAPS);
    ema_init(&p->ema, 0.3f);
    p->node_id = node_id;
    p->seq = 0;
}

void pipeline_process(aq_pipeline_t *p, const aq_reading_t *r, uint32_t ts,
                      telemetry_t *out)
{
    /* DSP: cascade a moving-average FIR with an EMA to denoise the PM2.5
     * stream before classifying it. */
    float fir_out = fir_step(&p->fir, r->pm25);
    float pm25_smooth = ema_step(&p->ema, fir_out);

    /* Environmental: PM2.5 -> AQI. */
    int aqi = aqi_from_pm25(pm25_smooth);

    out->node_id = p->node_id;
    out->seq = p->seq++;
    out->timestamp = ts;
    out->pm25 = pm25_smooth;
    out->co2 = r->co2;
    out->temp_c = r->temp_c;
    out->humidity = r->humidity;
    out->aqi = (uint16_t)aqi;
}
