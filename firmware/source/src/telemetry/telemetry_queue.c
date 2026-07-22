#include <zephyr.h>

#include <sdio/telemetry_queue.h>

#define SDIO_TELEMETRY_QUEUE_DEPTH 1

K_MSGQ_DEFINE(
    telemetry_msgq,
    sizeof(SdioTelemetrySample),
    SDIO_TELEMETRY_QUEUE_DEPTH,
    4
);

static uint32_t telemetry_queue_push_attempts;
static uint32_t telemetry_queue_push_failures;

void sdio_telemetry_queue_init(void)
{
    k_msgq_purge(&telemetry_msgq);
    telemetry_queue_push_attempts = 0;
    telemetry_queue_push_failures = 0;
}

int sdio_telemetry_queue_push(
    const SdioTelemetrySample *sample
)
{
    int rc;

    if (sample == NULL) {
        return -1;
    }

    telemetry_queue_push_attempts++;

    rc = k_msgq_put(&telemetry_msgq, sample, K_NO_WAIT);

    if (rc != 0) {
        telemetry_queue_push_failures++;
    }

    return rc;
}

int sdio_telemetry_queue_pop(
    SdioTelemetrySample *sample
)
{
    if (sample == NULL) {
        return -1;
    }

    return k_msgq_get(&telemetry_msgq, sample, K_NO_WAIT);
}

uint32_t sdio_telemetry_queue_push_attempts(void)
{
    return telemetry_queue_push_attempts;
}

uint32_t sdio_telemetry_queue_push_failures(void)
{
    return telemetry_queue_push_failures;
}