/*
 * FreeRTOS application wiring -- Computer Engineering (RTOS task model).
 *
 * Three tasks communicate through FreeRTOS queues:
 *
 *   sampling_task --(aq_reading_t)--> dsp_task --(telemetry_t)--> telemetry_task
 *
 * The DSP task additionally windows the smoothed PM2.5 stream in a lock-free
 * ring buffer and runs an FFT to find the dominant pollution cycle. This header
 * (and the task sources) are compiled only for the MCU target.
 */
#ifndef EMBERSENSE_APP_H
#define EMBERSENSE_APP_H

#include "FreeRTOS.h"
#include "queue.h"
#include "task.h"

#include "pipeline.h"
#include "util/ringbuf.h"

#define APP_NODE_ID 7u
#define SAMPLING_PERIOD_MS 100u
#define FFT_WINDOW 64u

typedef struct {
    QueueHandle_t reading_q;     /* sampling_task -> dsp_task   */
    QueueHandle_t telemetry_q;   /* dsp_task -> telemetry_task  */
    aq_pipeline_t pipeline;
    ringbuf_t fft_window;        /* DSP FFT accumulator         */
    float last_dominant_hz;
} app_t;

extern app_t g_app;

/* Create queues + tasks and start the scheduler (never returns). */
void app_start(void);

void sampling_task(void *pv);
void dsp_task(void *pv);
void telemetry_task(void *pv);

#endif /* EMBERSENSE_APP_H */
