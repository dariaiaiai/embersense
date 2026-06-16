#include "comms/frame.h"
#include "unity.h"

void setUp(void) {}
void tearDown(void) {}

/* Canonical CRC-16/CCITT-FALSE check value for ASCII "123456789". */
static void test_crc16_ccitt_known_vector(void)
{
    const uint8_t msg[] = {'1', '2', '3', '4', '5', '6', '7', '8', '9'};
    TEST_ASSERT_EQUAL_HEX16(0x29B1, crc16_ccitt(msg, sizeof msg));
}

static void test_frame_round_trip(void)
{
    telemetry_t t = {
        .node_id = 7, .seq = 42, .timestamp = 123456u,
        .pm25 = 18.6f, .co2 = 720.0f, .temp_c = 21.5f,
        .humidity = 47.25f, .aqi = 64,
    };
    uint8_t buf[FRAME_SIZE];
    TEST_ASSERT_EQUAL_UINT(FRAME_SIZE, frame_encode(&t, buf, sizeof buf));

    telemetry_t out;
    TEST_ASSERT_EQUAL_INT(0, frame_decode(buf, FRAME_SIZE, &out));
    TEST_ASSERT_EQUAL_UINT8(7, out.node_id);
    TEST_ASSERT_EQUAL_UINT8(42, out.seq);
    TEST_ASSERT_EQUAL_UINT32(123456u, out.timestamp);
    TEST_ASSERT_FLOAT_WITHIN(0.05f, 18.6f, out.pm25);
    TEST_ASSERT_FLOAT_WITHIN(0.5f, 720.0f, out.co2);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 21.5f, out.temp_c);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 47.25f, out.humidity);
    TEST_ASSERT_EQUAL_UINT16(64, out.aqi);
}

static void test_frame_detects_corruption(void)
{
    telemetry_t t = {0};
    t.node_id = 1;
    t.aqi = 100;
    uint8_t buf[FRAME_SIZE];
    frame_encode(&t, buf, sizeof buf);

    buf[5] ^= 0x40;  /* flip a payload bit */
    telemetry_t out;
    TEST_ASSERT_EQUAL_INT(-3, frame_decode(buf, FRAME_SIZE, &out));  /* CRC error */
}

static void test_frame_rejects_bad_sync(void)
{
    telemetry_t t = {0};
    uint8_t buf[FRAME_SIZE];
    frame_encode(&t, buf, sizeof buf);
    buf[0] = 0x00;  /* wrong sync byte */
    telemetry_t out;
    TEST_ASSERT_EQUAL_INT(-2, frame_decode(buf, FRAME_SIZE, &out));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_crc16_ccitt_known_vector);
    RUN_TEST(test_frame_round_trip);
    RUN_TEST(test_frame_detects_corruption);
    RUN_TEST(test_frame_rejects_bad_sync);
    return UNITY_END();
}
