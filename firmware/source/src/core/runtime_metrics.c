#include <stdint.h>
#include <limits.h>

#include <sdio/runtime_metrics.h>

void sdio_perf_metric_init(SdioPerfMetric *metric)
{
    if (metric == NULL) {
        return;
    }

    metric->sum_ns = 0;
    metric->min_ns = UINT64_MAX;
    metric->max_ns = 0;
    metric->samples = 0;
}

void sdio_perf_update(SdioPerfMetric *metric, uint64_t value_ns)
{
    if (metric == NULL) {
        return;
    }

    metric->sum_ns += value_ns;

    if (value_ns < metric->min_ns) {
        metric->min_ns = value_ns;
    }

    if (value_ns > metric->max_ns) {
        metric->max_ns = value_ns;
    }

    metric->samples++;
}

uint64_t sdio_perf_avg(const SdioPerfMetric *metric)
{
    if (metric == NULL || metric->samples == 0) {
        return 0;
    }

    return metric->sum_ns / metric->samples;
}
