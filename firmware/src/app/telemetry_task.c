/*
 * Telemetry task: frame the record and transmit it over the LoRa UART.
 */
#include "app/app.h"

#include "comms/frame.h"
#include "hal/hal.h"

void telemetry_task(void *pv)
{
    (void)pv;
    for (;;) {
        telemetry_t tel;
        if (xQueueReceive(g_app.telemetry_q, &tel, portMAX_DELAY) != pdTRUE) {
            continue;
        }
        uint8_t frame[FRAME_SIZE];
        size_t n = frame_encode(&tel, frame, sizeof(frame));
        if (n > 0) {
            hal_uart_write(frame, n);  /* LoRa uplink */
        }
    }
}
