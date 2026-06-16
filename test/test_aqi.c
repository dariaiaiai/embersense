#include "aqi.h"
#include "unity.h"

void setUp(void) {}
void tearDown(void) {}

/* AQI must hit the EPA breakpoint values exactly at the band edges. */
static void test_aqi_breakpoints(void)
{
    TEST_ASSERT_EQUAL_INT(0, aqi_from_pm25(0.0f));
    TEST_ASSERT_EQUAL_INT(50, aqi_from_pm25(12.0f));
    TEST_ASSERT_EQUAL_INT(100, aqi_from_pm25(35.4f));
    TEST_ASSERT_EQUAL_INT(150, aqi_from_pm25(55.4f));
    TEST_ASSERT_EQUAL_INT(200, aqi_from_pm25(150.4f));
    TEST_ASSERT_EQUAL_INT(300, aqi_from_pm25(250.4f));
}

static void test_aqi_midband_interpolation(void)
{
    /* PM2.5 = 9.0 in the 0-12 / 0-50 band -> 50/12 * 9 = 37.5 -> 38 */
    TEST_ASSERT_EQUAL_INT(38, aqi_from_pm25(9.0f));
}

static void test_aqi_clamps_and_caps(void)
{
    TEST_ASSERT_EQUAL_INT(0, aqi_from_pm25(-5.0f));
    TEST_ASSERT_EQUAL_INT(500, aqi_from_pm25(10000.0f));
}

static void test_aqi_categories(void)
{
    TEST_ASSERT_EQUAL_INT(AQI_GOOD, aqi_category(25));
    TEST_ASSERT_EQUAL_INT(AQI_MODERATE, aqi_category(75));
    TEST_ASSERT_EQUAL_INT(AQI_UNHEALTHY_SENSITIVE, aqi_category(125));
    TEST_ASSERT_EQUAL_INT(AQI_UNHEALTHY, aqi_category(175));
    TEST_ASSERT_EQUAL_INT(AQI_VERY_UNHEALTHY, aqi_category(250));
    TEST_ASSERT_EQUAL_INT(AQI_HAZARDOUS, aqi_category(400));
    TEST_ASSERT_EQUAL_STRING("Good", aqi_category_name(AQI_GOOD));
}

static void test_co2_classification(void)
{
    TEST_ASSERT_EQUAL_STRING("Excellent", co2_air_quality(450.0f));
    TEST_ASSERT_EQUAL_STRING("Good", co2_air_quality(800.0f));
    TEST_ASSERT_EQUAL_STRING("Moderate", co2_air_quality(1200.0f));
    TEST_ASSERT_EQUAL_STRING("Unhealthy", co2_air_quality(2500.0f));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_aqi_breakpoints);
    RUN_TEST(test_aqi_midband_interpolation);
    RUN_TEST(test_aqi_clamps_and_caps);
    RUN_TEST(test_aqi_categories);
    RUN_TEST(test_co2_classification);
    return UNITY_END();
}
