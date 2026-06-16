#include "dsp/iir.h"
#include "unity.h"

void setUp(void) {}
void tearDown(void) {}

static void test_ema_primes_to_first_sample(void)
{
    ema_t e;
    ema_init(&e, 0.25f);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 3.0f, ema_step(&e, 3.0f));  /* first = input */
}

static void test_ema_converges_to_constant(void)
{
    ema_t e;
    ema_init(&e, 0.3f);
    float y = 0.0f;
    for (int i = 0; i < 200; ++i) {
        y = ema_step(&e, 10.0f);
    }
    TEST_ASSERT_FLOAT_WITHIN(1e-3f, 10.0f, y);
}

/* A low-pass biquad passes DC with unity gain. */
static void test_biquad_lowpass_unity_dc_gain(void)
{
    biquad_t bq;
    biquad_design_lowpass(&bq, 1000.0f, 100.0f, 0.707f);
    float y = 0.0f;
    for (int i = 0; i < 500; ++i) {
        y = biquad_step(&bq, 2.0f);
    }
    TEST_ASSERT_FLOAT_WITHIN(1e-3f, 2.0f, y);
}

/* A low-pass biquad strongly attenuates a high-frequency tone. */
static void test_biquad_attenuates_high_freq(void)
{
    biquad_t bq;
    biquad_design_lowpass(&bq, 1000.0f, 50.0f, 0.707f);
    float peak = 0.0f;
    for (int i = 200; i < 400; ++i) {
        /* alternating +/-1 == Nyquist, far above the 50 Hz cutoff */
        float x = (i % 2 == 0) ? 1.0f : -1.0f;
        float y = biquad_step(&bq, x);
        float a = y < 0 ? -y : y;
        if (a > peak) {
            peak = a;
        }
    }
    TEST_ASSERT_TRUE(peak < 0.2f);  /* heavily attenuated */
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_ema_primes_to_first_sample);
    RUN_TEST(test_ema_converges_to_constant);
    RUN_TEST(test_biquad_lowpass_unity_dc_gain);
    RUN_TEST(test_biquad_attenuates_high_freq);
    return UNITY_END();
}
