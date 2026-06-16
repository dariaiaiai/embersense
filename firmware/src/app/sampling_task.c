/*
 * Sampling task: timer-driven acquisition from the I2C air-quality sensor.
 *
 * Runs at a fixed cadence via vTaskDelayUntil and forwards each reading to the
 * DSP task through the reading queue.
 */
#include "app/app.h"

#include "drivers/aqsensor.h"
#include "hal/hal.h"

void sampling_task(void *pv)
{
    (void)pv;
    TickType_t last = xTaskGetTickCount();
    const TickType_t period = pdMS_TO_TICKS(SAMPLING_PERIOD_MS);

    for (;;) {
        aq_reading_t reading;
        if (aqsensor_read(&reading) == 0) {
            hal_gpio_set(0, 1);  /* heartbeat LED on */
            (void)xQueueSend(g_app.reading_q, &reading, 0);
            hal_gpio_set(0, 0);
        }
        vTaskDelayUntil(&last, period);
    }
}
