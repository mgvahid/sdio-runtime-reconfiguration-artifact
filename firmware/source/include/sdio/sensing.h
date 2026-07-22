#ifndef SDIO_SENSING_H
#define SDIO_SENSING_H

#include <stdint.h>

typedef struct
{
    uint32_t period_ms;
    int32_t count;
    int32_t delta;
    float sample_time_s;
    float measured_speed;
    float filtered_speed;
} SdioSensingSample;

void sdio_sensing_init(void);

void sdio_sensing_compute_sample(
    SdioSensingSample *sample,
    uint32_t period_ms,
    int32_t count,
    int32_t prev_count,
    float previous_filtered_speed,
    float speed_filter_alpha
);

void sdio_sensing_update(
    SdioSensingSample *sample,
    uint32_t period_ms,
    int32_t count,
    float speed_filter_alpha
);

void sdio_sensing_reset(void);

void sdio_sensing_format_debug(char *buf, unsigned int buf_size);

void sdio_sensing_service_step(
    uint32_t now_ms,
    uint32_t period_ms,
    int32_t encoder_count,
    float speed_filter_alpha
);

#endif