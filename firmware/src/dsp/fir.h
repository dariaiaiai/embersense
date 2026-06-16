/*
 * FIR (finite impulse response) filter -- Electrical Engineering / DSP.
 *
 * Direct-form FIR with a circular delay line. The filter computes the discrete
 * convolution  y[n] = sum_{k=0}^{N-1} h[k] * x[n-k]  one sample at a time,
 * which is the work-horse of on-device signal conditioning (anti-alias / noise
 * smoothing of the raw air-quality sensor stream).
 */
#ifndef EMBERSENSE_DSP_FIR_H
#define EMBERSENSE_DSP_FIR_H

#include <stddef.h>

#define FIR_MAX_TAPS 64

typedef struct {
    const float *taps;        /* tap coefficients h[0..ntaps-1] */
    float buf[FIR_MAX_TAPS];  /* circular delay line            */
    size_t ntaps;
    size_t pos;               /* index of the most recent sample */
} fir_t;

/* Initialise the filter with a tap array (length <= FIR_MAX_TAPS). */
void fir_init(fir_t *f, const float *taps, size_t ntaps);

/* Push one input sample x and return the filtered output y. */
float fir_step(fir_t *f, float x);

/* Sum of the tap coefficients == the filter's DC gain. */
float fir_dc_gain(const fir_t *f);

/* Design a normalised N-tap moving-average low-pass (taps written to out). */
void fir_design_moving_average(float *out, size_t ntaps);

#endif /* EMBERSENSE_DSP_FIR_H */
