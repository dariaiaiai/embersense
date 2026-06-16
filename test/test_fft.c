#include <math.h>

#include "dsp/fft.h"
#include "unity.h"

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

void setUp(void) {}
void tearDown(void) {}

static void test_pow2_detection(void)
{
    TEST_ASSERT_TRUE(fft_is_pow2(64));
    TEST_ASSERT_TRUE(fft_is_pow2(1));
    TEST_ASSERT_FALSE(fft_is_pow2(48));
    TEST_ASSERT_FALSE(fft_is_pow2(0));
}

/* A pure tone at bin k0 must produce its spectral peak at bin k0. */
static void test_known_tone_peaks_in_correct_bin(void)
{
    enum { N = 64 };
    const size_t k0 = 8;
    float re[N], im[N];
    for (size_t n = 0; n < N; ++n) {
        re[n] = cosf(2.0f * (float)M_PI * (float)k0 * (float)n / (float)N);
        im[n] = 0.0f;
    }
    fft_radix2(re, im, N, 0);
    TEST_ASSERT_EQUAL_UINT(k0, fft_dominant_bin(re, im, N));
}

/* Forward then inverse FFT recovers the original signal. */
static void test_round_trip_inverse(void)
{
    enum { N = 32 };
    float re[N], im[N], r0[N];
    for (size_t n = 0; n < N; ++n) {
        r0[n] = (float)((n * 7 + 3) % 11) - 5.0f;
        re[n] = r0[n];
        im[n] = 0.0f;
    }
    fft_radix2(re, im, N, 0);
    fft_radix2(re, im, N, 1);  /* inverse */
    for (size_t n = 0; n < N; ++n) {
        TEST_ASSERT_FLOAT_WITHIN(1e-3f, r0[n], re[n]);
        TEST_ASSERT_FLOAT_WITHIN(1e-3f, 0.0f, im[n]);
    }
}

/* A DC signal concentrates all energy in bin 0. */
static void test_dc_in_bin_zero(void)
{
    enum { N = 16 };
    float re[N], im[N];
    for (size_t n = 0; n < N; ++n) {
        re[n] = 3.0f;
        im[n] = 0.0f;
    }
    fft_radix2(re, im, N, 0);
    TEST_ASSERT_FLOAT_WITHIN(1e-4f, 48.0f, re[0]);  /* N * 3 */
    TEST_ASSERT_EQUAL_UINT(0, fft_dominant_bin(re, im, N));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_pow2_detection);
    RUN_TEST(test_known_tone_peaks_in_correct_bin);
    RUN_TEST(test_round_trip_inverse);
    RUN_TEST(test_dc_in_bin_zero);
    return UNITY_END();
}
