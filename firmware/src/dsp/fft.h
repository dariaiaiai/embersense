/*
 * Radix-2 Cooley-Tukey FFT -- Electrical Engineering / DSP.
 *
 * In-place iterative decimation-in-time FFT over split real/imaginary float
 * arrays (no <complex.h> dependency, so it builds on bare-metal toolchains).
 * Used on-device to find the dominant frequency component of the air-quality
 * signal (e.g. periodic combustion / HVAC cycles).
 */
#ifndef EMBERSENSE_DSP_FFT_H
#define EMBERSENSE_DSP_FFT_H

#include <stddef.h>

/* Non-zero if n is a power of two. */
int fft_is_pow2(size_t n);

/* In-place FFT (inverse != 0 for the inverse transform). n must be a power
 * of two; on the inverse transform the result is divided by n. */
void fft_radix2(float *re, float *im, size_t n, int inverse);

/* Magnitude spectrum mag[i] = sqrt(re[i]^2 + im[i]^2). */
void fft_magnitude(const float *re, const float *im, float *mag, size_t n);

/* Index of the largest magnitude bin in [0, n/2] (the dominant frequency). */
size_t fft_dominant_bin(const float *re, const float *im, size_t n);

#endif /* EMBERSENSE_DSP_FFT_H */
