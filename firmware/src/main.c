/*
 * EmberSense firmware entry point -- Computer Engineering.
 *
 * Brings up the HAL and sensor, creates the inter-task queues and the three
 * application tasks, and starts the FreeRTOS scheduler. Built for the STM32
 * Cortex-M4F target (cross-compiled in CI).
 */
#include "app/app.h"

#include "drivers/aqsensor.h"
#include "hal/hal.h"

app_t g_app;

void app_start(void)
{
    hal_init();
    (void)aqsensor_init();
    pipeline_init(&g_app.pipeline, APP_NODE_ID);
    ringbuf_init(&g_app.fft_window);
    g_app.last_dominant_hz = 0.0f;

    g_app.reading_q = xQueueCreate(8, sizeof(aq_reading_t));
    g_app.telemetry_q = xQueueCreate(8, sizeof(telemetry_t));
    configASSERT(g_app.reading_q != NULL);
    configASSERT(g_app.telemetry_q != NULL);

    xTaskCreate(sampling_task, "sample", configMINIMAL_STACK_SIZE + 128,
                NULL, 3, NULL);
    xTaskCreate(dsp_task, "dsp", configMINIMAL_STACK_SIZE + 256, NULL, 2, NULL);
    xTaskCreate(telemetry_task, "tele", configMINIMAL_STACK_SIZE + 128,
                NULL, 1, NULL);

    vTaskStartScheduler();

    for (;;) {
        /* The scheduler only returns on fatal allocation failure. */
    }
}

int main(void)
{
    app_start();
    return 0;
}
