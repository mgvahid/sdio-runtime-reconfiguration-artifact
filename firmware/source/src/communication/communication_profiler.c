#include <stdio.h>
#include <string.h>

#include <sdio/communication_profiler.h>
#include <sdio/telemetry_queue.h>

static SdioCommunicationProfiler comm_profiler;

void sdio_comm_profiler_reset(void)
{
    memset(&comm_profiler, 0, sizeof(comm_profiler));
}

void sdio_comm_profiler_record_service_call(void)
{
    comm_profiler.communication_service_calls++;
}

void sdio_comm_profiler_record_telemetry_publish(
    int rc,
    uint32_t mutex_wait_us,
    uint32_t publish_us
)
{
    comm_profiler.telemetry_publish_attempts++;
    comm_profiler.telemetry_publish_last_rc = (uint32_t)rc;

    comm_profiler.telemetry_mutex_wait_last_us = mutex_wait_us;
    comm_profiler.telemetry_mutex_wait_total_us += mutex_wait_us;

    if (mutex_wait_us > comm_profiler.telemetry_mutex_wait_max_us) {
        comm_profiler.telemetry_mutex_wait_max_us = mutex_wait_us;
    }

    comm_profiler.telemetry_publish_last_us = publish_us;
    comm_profiler.telemetry_publish_total_us += publish_us;

    if (publish_us > comm_profiler.telemetry_publish_max_us) {
        comm_profiler.telemetry_publish_max_us = publish_us;
    }

    if (rc == 0) {
        comm_profiler.telemetry_publish_success++;
    } else {
        comm_profiler.telemetry_publish_fail++;
    }
}

void sdio_comm_profiler_format(char *buffer, uint32_t buffer_size)
{
    uint32_t avg_us = 0;

    if (comm_profiler.telemetry_publish_attempts > 0) {
        avg_us =
            comm_profiler.telemetry_publish_total_us /
            comm_profiler.telemetry_publish_attempts;
    }

    uint32_t mutex_avg_us = 0;

    if (comm_profiler.telemetry_publish_attempts > 0) {
        mutex_avg_us =
            comm_profiler.telemetry_mutex_wait_total_us /
            comm_profiler.telemetry_publish_attempts;
    }

    snprintf(
        buffer,
        buffer_size,
        "COMM_PROFILE CALLS=%u PUB_ATT=%u PUB_OK=%u PUB_FAIL=%u LAST_RC=%u "
        "PUB_LAST_US=%u PUB_AVG_US=%u PUB_MAX_US=%u "
        "MUTEX_LAST_US=%u MUTEX_AVG_US=%u MUTEX_MAX_US=%u "
        "Q_PUSH=%u Q_DROP=%u",
        comm_profiler.communication_service_calls,
        comm_profiler.telemetry_publish_attempts,
        comm_profiler.telemetry_publish_success,
        comm_profiler.telemetry_publish_fail,
        comm_profiler.telemetry_publish_last_rc,
        comm_profiler.telemetry_publish_last_us,
        avg_us,
        comm_profiler.telemetry_publish_max_us,
        comm_profiler.telemetry_mutex_wait_last_us,
        mutex_avg_us,
        comm_profiler.telemetry_mutex_wait_max_us,
        sdio_telemetry_queue_push_attempts(),
        sdio_telemetry_queue_push_failures()
    );
}
