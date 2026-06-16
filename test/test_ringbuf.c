#include "unity.h"
#include "util/ringbuf.h"

void setUp(void) {}
void tearDown(void) {}

static void test_fifo_order(void)
{
    ringbuf_t r;
    ringbuf_init(&r);
    TEST_ASSERT_TRUE(ringbuf_empty(&r));
    for (int i = 0; i < 5; ++i) {
        TEST_ASSERT_EQUAL_INT(0, ringbuf_push(&r, (float)i));
    }
    TEST_ASSERT_EQUAL_UINT(5, ringbuf_count(&r));
    for (int i = 0; i < 5; ++i) {
        float v = -1.0f;
        TEST_ASSERT_EQUAL_INT(0, ringbuf_pop(&r, &v));
        TEST_ASSERT_EQUAL_FLOAT((float)i, v);
    }
    TEST_ASSERT_TRUE(ringbuf_empty(&r));
}

static void test_full_and_empty_guards(void)
{
    ringbuf_t r;
    ringbuf_init(&r);
    for (size_t i = 0; i < RINGBUF_CAP; ++i) {
        TEST_ASSERT_EQUAL_INT(0, ringbuf_push(&r, (float)i));
    }
    TEST_ASSERT_TRUE(ringbuf_full(&r));
    TEST_ASSERT_EQUAL_INT(-1, ringbuf_push(&r, 99.0f));  /* refuse when full */

    float v;
    TEST_ASSERT_EQUAL_INT(0, ringbuf_pop(&r, &v));
    TEST_ASSERT_EQUAL_FLOAT(0.0f, v);

    /* drain fully, then underflow guard */
    while (ringbuf_pop(&r, &v) == 0) {
    }
    TEST_ASSERT_EQUAL_INT(-1, ringbuf_pop(&r, &v));
}

static void test_wraparound(void)
{
    ringbuf_t r;
    ringbuf_init(&r);
    /* Push/pop more than capacity to exercise index wrap. */
    for (int round = 0; round < 4; ++round) {
        for (int i = 0; i < (int)RINGBUF_CAP - 4; ++i) {
            ringbuf_push(&r, (float)(round * 100 + i));
        }
        float v;
        for (int i = 0; i < (int)RINGBUF_CAP - 4; ++i) {
            TEST_ASSERT_EQUAL_INT(0, ringbuf_pop(&r, &v));
            TEST_ASSERT_EQUAL_FLOAT((float)(round * 100 + i), v);
        }
    }
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_fifo_order);
    RUN_TEST(test_full_and_empty_guards);
    RUN_TEST(test_wraparound);
    return UNITY_END();
}
