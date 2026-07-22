#ifndef SDIO_TELEMETRY_H
#define SDIO_TELEMETRY_H

#include <stddef.h>
#include <stdint.h>

typedef struct
{
    uint32_t now_ms;
    uint32_t period_ms;
    int duty;
    long count;
    long delta;

    int measured_speed;
    int filtered_speed;
    int predicted_next_speed;
    int prediction_error;
    int filtered_prediction_error;

    int target_speed;

    int mpc_best_cost;
    int mpc_best_predicted_speed;

    int controller_mode;

    int pid_kp;
    int pid_ki;
    int pid_kd;

    int model_a_scaled;
    int model_b_scaled;
    int alpha_scaled;

    int mpc_horizon;
    int effort_lambda_scaled;
    int neighbor_weight_scaled;

    int mpc_tracking_cost;
    int mpc_effort_cost;
    int mpc_neighbor_cost;
} SdioTelemetrySample;

void sdio_telemetry_init(void);

void sdio_format_telemetry_csv(
    char *buf,
    size_t buf_size,
    uint32_t now_ms,
    uint32_t period_ms,
    int duty,
    long count,
    long delta,
    int measured_speed,
    int filtered_speed,
    int predicted_next_speed,
    int prediction_error,
    int filtered_prediction_error,
    int target_speed,
    int mpc_best_cost,
    int mpc_best_predicted_speed,
    int controller_mode,
    int pid_kp,
    int pid_ki,
    int pid_kd,
    int model_a_scaled,
    int model_b_scaled,
    int alpha_scaled,
    int mpc_horizon,
    int effort_lambda_scaled,
    int neighbor_weight_scaled,
    int mpc_tracking_cost,
    int mpc_effort_cost,
    int mpc_neighbor_cost
);

void sdio_format_prediction_msg(
    char *buf,
    size_t buf_size,
    const char *node_id,
    int h0,
    int h1,
    int h2,
    int h3,
    int duty,
    int target
);

void sdio_format_telemetry_sample_csv(
    char *buf,
    size_t buf_size,
    const SdioTelemetrySample *sample
);

void sdio_build_telemetry_sample(
    SdioTelemetrySample *sample,
    uint32_t now_ms,
    uint32_t period_ms,
    int duty,
    long count,
    long delta,
    int measured_speed,
    int filtered_speed,
    int predicted_next_speed,
    int prediction_error,
    int filtered_prediction_error,
    int target_speed,
    int mpc_best_cost,
    int mpc_best_predicted_speed,
    int controller_mode,
    int pid_kp,
    int pid_ki,
    int pid_kd,
    int model_a_scaled,
    int model_b_scaled,
    int alpha_scaled,
    int mpc_horizon,
    int effort_lambda_scaled,
    int neighbor_weight_scaled,
    int mpc_tracking_cost,
    int mpc_effort_cost,
    int mpc_neighbor_cost
);

typedef float (*SdioPredictFn)(
    const void *model,
    float current_speed,
    float duty
);

void sdio_build_prediction_horizon(
    int *prediction,
    int horizon,
    int initial_speed,
    const void *model,
    float duty,
    SdioPredictFn predict_fn
);

#endif