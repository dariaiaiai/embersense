#include "dsp/fft.h"

#include <math.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

int fft_is_pow2(size_t n)
{
    return n != 0 && (n & (n - 1)) == 0;
}

static void swapf(float *a, float *b)
{
    float t = *a;
    *a = *b;
    *b = t;
}

void fft_radix2(float *re, float *im, size_t n, int inverse)
{
    if (!fft_is_pow2(n)) {
        return;
    }

    /* Bit-reversal permutation. */
    size_t j = 0;
    for (size_t i = 1; i < n; ++i) {
        size_t bit = n >> 1;
        for (; j & bit; bit >>= 1) {
            j ^= bit;
        }
        j ^= bit;
        if (i < j) {
            swapf(&re[i], &re[j]);
            swapf(&im[i], &im[j]);
        }
    }

    /* Butterfly stages. */
    for (size_t len = 2; len <= n; len <<= 1) {
        const float ang = (inverse ? 2.0f : -2.0f) * (float)M_PI / (float)len;
        const float wr = cosf(ang);
        const float wi = sinf(ang);
        for (size_t i = 0; i < n; i += len) {
            float cur_r = 1.0f, cur_i = 0.0f;
            for (size_t k = 0; k < len / 2; ++k) {
                const size_t a = i + k;
                const size_t b = i + k + len / 2;
                const float tr = cur_r * re[b] - cur_i * im[b];
                const float ti = cur_r * im[b] + cur_i * re[b];
                re[b] = re[a] - tr;
                im[b] = im[a] - ti;
                re[a] += tr;
                im[a] += ti;
                const float nr = cur_r * wr - cur_i * wi;
                cur_i = cur_r * wi + cur_i * wr;
                cur_r = nr;
            }
        }
    }

    if (inverse) {
        for (size_t i = 0; i < n; ++i) {
            re[i] /= (float)n;
            im[i] /= (float)n;
        }
    }
}

void fft_magnitude(const float *re, const float *im, float *mag, size_t n)
{
    for (size_t i = 0; i < n; ++i) {
        mag[i] = sqrtf(re[i] * re[i] + im[i] * im[i]);
    }
}

size_t fft_dominant_bin(const float *re, const float *im, size_t n)
{
    size_t best = 0;
    float best_mag = -1.0f;
    for (size_t i = 0; i <= n / 2; ++i) {
        const float m = re[i] * re[i] + im[i] * im[i];
        if (m > best_mag) {
            best_mag = m;
            best = i;
        }
    }
    return best;
}
