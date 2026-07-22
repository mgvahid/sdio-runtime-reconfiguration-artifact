#ifndef SDIO_COMMUNICATION_PROFILER_H
#define SDIO_COMMUNICATION_PROFILER_H

#include <stdint.h>

typedef struct {
    uint32_t telemetry_publish_attempts;
    uint32_t telemetry_publish_success;
    uint32_t telemetry_publish_fail;
    uint32_t telemetry_publish_last_rc;

    uint32_t telemetry_publish_last_us;
    uint32_t telemetry_publish_max_us;
    uint32_t telemetry_publish_total_us;

    uint32_t telemetry_mutex_wait_last_us;
    uint32_t telemetry_mutex_wait_max_us;
    uint32_t telemetry_mutex_wait_total_us;

    uint32_t communication_service_calls;
} SdioCommunicationProfiler;

void sdio_comm_profiler_reset(void);
void sdio_comm_profiler_record_service_call(void);
void sdio_comm_profiler_record_telemetry_publish(
    int rc,
    uint32_t mutex_wait_us,
    uint32_t publish_us
);
void sdio_comm_profiler_format(char *buffer, uint32_t buffer_size);

#endif
