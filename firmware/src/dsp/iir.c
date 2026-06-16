#include "dsp/iir.h"

#include <math.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

void ema_init(ema_t *e, float alpha)
{
    e->alpha = alpha;
    e->y = 0.0f;
    e->primed = 0;
}

float ema_step(ema_t *e, float x)
{
    if (!e->primed) {
        e->y = x;
        e->primed = 1;
    } else {
        e->y += e->alpha * (x - e->y);  /* y += a*(x - y) */
    }
    return e->y;
}

void biquad_reset(biquad_t *bq)
{
    bq->z1 = 0.0f;
    bq->z2 = 0.0f;
}

/* Transposed Direct Form II: one multiply-add chain, two state words. */
float biquad_step(biquad_t *bq, float x)
{
    float y = bq->b0 * x + bq->z1;
    bq->z1 = bq->b1 * x - bq->a1 * y + bq->z2;
    bq->z2 = bq->b2 * x - bq->a2 * y;
    return y;
}

/* RBJ audio-EQ-cookbook low-pass biquad. */
void biquad_design_lowpass(biquad_t *bq, float fs, float fc, float q)
{
    const float w0 = 2.0f * (float)M_PI * fc / fs;
    const float cw = cosf(w0);
    const float sw = sinf(w0);
    const float alpha = sw / (2.0f * q);

    const float a0 = 1.0f + alpha;
    const float b0 = (1.0f - cw) * 0.5f;
    const float b1 = 1.0f - cw;
    const float b2 = (1.0f - cw) * 0.5f;
    const float a1 = -2.0f * cw;
    const float a2 = 1.0f - alpha;

    bq->b0 = b0 / a0;
    bq->b1 = b1 / a0;
    bq->b2 = b2 / a0;
    bq->a1 = a1 / a0;
    bq->a2 = a2 / a0;
    biquad_reset(bq);
}
