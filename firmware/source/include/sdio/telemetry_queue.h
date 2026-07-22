#ifndef SDIO_TELEMETRY_QUEUE_H
#define SDIO_TELEMETRY_QUEUE_H

#include <stdint.h>
#include <sdio/telemetry.h>

void sdio_telemetry_queue_init(void);

int sdio_telemetry_queue_push(
    const SdioTelemetrySample *sample
);

int sdio_telemetry_queue_pop(
    SdioTelemetrySample *sample
);

uint32_t sdio_telemetry_queue_push_attempts(void);
uint32_t sdio_telemetry_queue_push_failures(void);

#endif
