#include "dsp/fir.h"
#include "unity.h"

void setUp(void) {}
void tearDown(void) {}

/* The impulse response of an FIR equals its tap coefficients, in order. */
static void test_impulse_response_equals_taps(void)
{
    const float taps[4] = {0.1f, 0.2f, 0.3f, 0.4f};
    fir_t f;
    fir_init(&f, taps, 4);

    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.1f, fir_step(&f, 1.0f));  /* impulse */
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.2f, fir_step(&f, 0.0f));
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.3f, fir_step(&f, 0.0f));
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.4f, fir_step(&f, 0.0f));
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, fir_step(&f, 0.0f));
}

/* A normalised moving average has unity DC gain. */
static void test_moving_average_dc_gain(void)
{
    float taps[8];
    fir_design_moving_average(taps, 8);
    fir_t f;
    fir_init(&f, taps, 8);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 1.0f, fir_dc_gain(&f));

    float y = 0.0f;
    for (int i = 0; i < 32; ++i) {
        y = fir_step(&f, 5.0f);  /* constant input -> converges to input */
    }
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 5.0f, y);
}

/* The moving average attenuates an alternating (Nyquist) signal. */
static void test_moving_average_smooths(void)
{
    float taps[4];
    fir_design_moving_average(taps, 4);
    fir_t f;
    fir_init(&f, taps, 4);
    float y = 0.0f;
    for (int i = 0; i < 16; ++i) {
        y = fir_step(&f, (i % 2 == 0) ? 1.0f : -1.0f);
    }
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 0.0f, y);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_impulse_response_equals_taps);
    RUN_TEST(test_moving_average_dc_gain);
    RUN_TEST(test_moving_average_smooths);
    return UNITY_END();
}
