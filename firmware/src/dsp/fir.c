#include "dsp/fir.h"

void fir_init(fir_t *f, const float *taps, size_t ntaps)
{
    if (ntaps > FIR_MAX_TAPS) {
        ntaps = FIR_MAX_TAPS;
    }
    f->taps = taps;
    f->ntaps = ntaps;
    f->pos = 0;
    for (size_t i = 0; i < FIR_MAX_TAPS; ++i) {
        f->buf[i] = 0.0f;
    }
}

/* FIR filter -- convolution of input with tap coefficients (Electrical Eng). */
float fir_step(fir_t *f, float x)
{
    f->buf[f->pos] = x;
    float acc = 0.0f;
    size_t k = f->pos;
    for (size_t n = 0; n < f->ntaps; ++n) {  /* y[n] = sum h[k]*x[n-k] */
        acc += f->taps[n] * f->buf[k];
        k = (k == 0) ? f->ntaps - 1 : k - 1;
    }
    f->pos = (f->pos + 1) % f->ntaps;
    return acc;
}

float fir_dc_gain(const fir_t *f)
{
    float g = 0.0f;
    for (size_t n = 0; n < f->ntaps; ++n) {
        g += f->taps[n];
    }
    return g;
}

void fir_design_moving_average(float *out, size_t ntaps)
{
    if (ntaps == 0) {
        return;
    }
    const float w = 1.0f / (float)ntaps;
    for (size_t n = 0; n < ntaps; ++n) {
        out[n] = w;
    }
}
