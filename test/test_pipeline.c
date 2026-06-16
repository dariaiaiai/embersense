#include "aqi.h"
#include "pipeline.h"
#include "unity.h"

void setUp(void) {}
void tearDown(void) {}

/* Constant input -> the smoothing chain converges to it and the AQI matches. */
static void test_pipeline_converges_and_classifies(void)
{
    aq_pipeline_t p;
    pipeline_init(&p, 7);

    aq_reading_t r = {.pm25 = 30.0f, .co2 = 700.0f, .temp_c = 22.0f, .humidity = 50.0f};
    telemetry_t t;
    for (int i = 0; i < 100; ++i) {
        pipeline_process(&p, &r, (uint32_t)(i * 100), &t);
    }
    TEST_ASSERT_FLOAT_WITHIN(0.1f, 30.0f, t.pm25);
    /* The reported AQI must be exactly the AQI of the smoothed PM2.5 value. */
    TEST_ASSERT_EQUAL_UINT16((uint16_t)aqi_from_pm25(t.pm25), t.aqi);
    TEST_ASSERT_EQUAL_UINT8(7, t.node_id);
}

/* The sequence counter advances once per processed sample. */
static void test_pipeline_sequence_increments(void)
{
    aq_pipeline_t p;
    pipeline_init(&p, 1);
    aq_reading_t r = {.pm25 = 10.0f, .co2 = 600.0f, .temp_c = 20.0f, .humidity = 40.0f};
    telemetry_t t0, t1, t2;
    pipeline_process(&p, &r, 0, &t0);
    pipeline_process(&p, &r, 100, &t1);
    pipeline_process(&p, &r, 200, &t2);
    TEST_ASSERT_EQUAL_UINT8(0, t0.seq);
    TEST_ASSERT_EQUAL_UINT8(1, t1.seq);
    TEST_ASSERT_EQUAL_UINT8(2, t2.seq);
    /* auxiliary channels pass through */
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 600.0f, t2.co2);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 20.0f, t2.temp_c);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_pipeline_converges_and_classifies);
    RUN_TEST(test_pipeline_sequence_increments);
    return UNITY_END();
}
