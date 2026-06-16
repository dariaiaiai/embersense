/*
 * DSP task: smoothing, AQI classification and spectral analysis.
 *
 * Consumes raw readings, runs the shared FIR+EMA+AQI pipeline to build a
 * telemetry record, windows the smoothed PM2.5 stream in a ring buffer and runs
 * a radix-2 FFT to estimate the dominant pollution cycle, then forwards the
 * telemetry to the uplink task.
 */
#include "app/app.h"

#include "dsp/fft.h"

void dsp_task(void *pv)
{
    (void)pv;
    static float re[FFT_WINDOW];
    static float im[FFT_WINDOW];

    for (;;) {
        aq_reading_t reading;
        if (xQueueReceive(g_app.reading_q, &reading, portMAX_DELAY) != pdTRUE) {
            continue;
        }

        telemetry_t tel;
        pipeline_process(&g_app.pipeline, &reading, xTaskGetTickCount(), &tel);

        /* Window the smoothed PM2.5 for spectral analysis. */
        if (ringbuf_full(&g_app.fft_window)) {
            float dump;
            (void)ringbuf_pop(&g_app.fft_window, &dump);
        }
        (void)ringbuf_push(&g_app.fft_window, tel.pm25);

        if (ringbuf_count(&g_app.fft_window) == FFT_WINDOW) {
            for (size_t i = 0; i < FFT_WINDOW; ++i) {
                (void)ringbuf_pop(&g_app.fft_window, &re[i]);
                im[i] = 0.0f;
                (void)ringbuf_push(&g_app.fft_window, re[i]);  /* keep window */
            }
            fft_radix2(re, im, FFT_WINDOW, 0);
            size_t bin = fft_dominant_bin(re, im, FFT_WINDOW);
            float fs = 1000.0f / (float)SAMPLING_PERIOD_MS;  /* sample rate (Hz) */
            g_app.last_dominant_hz = (float)bin * fs / (float)FFT_WINDOW;
        }

        (void)xQueueSend(g_app.telemetry_q, &tel, 0);
    }
}
