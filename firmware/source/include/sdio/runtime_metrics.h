#ifndef SDIO_RUNTIME_METRICS_H
#define SDIO_RUNTIME_METRICS_H

#include <stdint.h>

typedef struct {
    uint64_t sum_ns;
    uint64_t min_ns;
    uint64_t max_ns;
    uint32_t samples;
} SdioPerfMetric;

void sdio_perf_metric_init(SdioPerfMetric *metric);
void sdio_perf_update(SdioPerfMetric *metric, uint64_t value_ns);
uint64_t sdio_perf_avg(const SdioPerfMetric *metric);

#endif
