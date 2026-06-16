/*
 * Host simulation harness.
 *
 * Ingests synthetic environmental data (air_quality.csv) and pushes every row
 * through the *same* firmware pipeline used on the MCU:
 *
 *   CSV -> host HAL I2C register image -> aqsensor driver -> FIR/EMA DSP ->
 *   AQI -> telemetry frame (+CRC) -> decode -> print.
 *
 * A radix-2 FFT over the smoothed PM2.5 series reports the dominant pollution
 * cycle. No hardware required.
 */
#include <stdio.h>
#include <stdlib.h>

#include "aqi.h"
#include "comms/frame.h"
#include "drivers/aqsensor.h"
#include "dsp/fft.h"
#include "hal/hal.h"
#include "hal/hal_host.h"
#include "pipeline.h"

#define MAX_ROWS 256

int main(int argc, char **argv)
{
    const char *path = (argc > 1) ? argv[1] : "sim/data/air_quality.csv";
    FILE *f = fopen(path, "r");
    if (!f) {
        fprintf(stderr, "error: cannot open %s\n", path);
        return 1;
    }

    hal_init();
    if (aqsensor_init() != 0) {
        fprintf(stderr, "error: aqsensor not detected\n");
        fclose(f);
        return 1;
    }

    aq_pipeline_t pipe;
    pipeline_init(&pipe, 7);

    char line[256];
    if (!fgets(line, sizeof line, f)) {  /* header */
        fclose(f);
        return 1;
    }

    static float pm_series[MAX_ROWS];
    int nrows = 0;
    uint32_t ts = 0;
    int bad_crc = 0;

    printf("seq   ts(ms)   pm25   co2   temp   rh   AQI  category\n");
    printf("----------------------------------------------------------------\n");

    while (fgets(line, sizeof line, f) && nrows < MAX_ROWS) {
        aq_reading_t r;
        if (sscanf(line, "%f,%f,%f,%f", &r.pm25, &r.co2, &r.temp_c, &r.humidity) != 4) {
            continue;
        }

        /* Inject the row into the simulated sensor, then read it back through
         * the real driver + HAL I2C path. */
        hal_host_set_reading(&r);
        hal_host_set_millis(ts);
        aq_reading_t got;
        if (aqsensor_read(&got) != 0) {
            continue;
        }

        telemetry_t tel;
        pipeline_process(&pipe, &got, ts, &tel);

        /* Frame + CRC the telemetry (uplink), then decode it (downlink). */
        uint8_t frame[FRAME_SIZE];
        frame_encode(&tel, frame, sizeof frame);
        telemetry_t dec;
        int rc = frame_decode(frame, FRAME_SIZE, &dec);
        if (rc != 0) {
            bad_crc++;
            continue;
        }

        printf("%3u  %7u  %5.1f  %5.0f  %5.1f  %4.1f  %3u  %s\n",
               dec.seq, dec.timestamp, dec.pm25, dec.co2, dec.temp_c,
               dec.humidity, dec.aqi, aqi_category_name(aqi_category(dec.aqi)));

        pm_series[nrows++] = tel.pm25;
        ts += 100;
    }
    fclose(f);

    /* Spectral analysis: largest power-of-two window, DC-removed. */
    size_t n = 1;
    while (n * 2 <= (size_t)nrows) {
        n *= 2;
    }
    if (n >= 4) {
        static float re[MAX_ROWS], im[MAX_ROWS];
        float mean = 0.0f;
        for (size_t i = 0; i < n; ++i) {
            mean += pm_series[i];
        }
        mean /= (float)n;
        for (size_t i = 0; i < n; ++i) {
            re[i] = pm_series[i] - mean;  /* remove DC so the cycle dominates */
            im[i] = 0.0f;
        }
        fft_radix2(re, im, n, 0);
        size_t bin = fft_dominant_bin(re, im, n);
        const float fs = 10.0f;  /* 100 ms sampling -> 10 Hz */
        printf("\nFFT over %zu smoothed samples: dominant bin %zu = %.3f Hz",
               n, bin, (float)bin * fs / (float)n);
        if (bin > 0) {
            printf(" (period %.1f samples)", (float)n / (float)bin);
        }
        printf("\n");
    }

    printf("\nProcessed %d rows, %d CRC failures.\n", nrows, bad_crc);
    printf("Pipeline OK: sampling -> I2C driver -> FIR/EMA DSP -> AQI -> frame/CRC -> decode.\n");
    return (bad_crc == 0) ? 0 : 2;
}
