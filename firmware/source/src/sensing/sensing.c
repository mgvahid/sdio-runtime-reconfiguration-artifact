#include <sdio/sensing.h>
#include <stdio.h>
#include <sdio/state.h>
#include <sdio/runtime_context.h>
#include <zephyr.h>
#include <sdio/config.h>
#include <sdio/telemetry_queue.h>
#include <sdio/control_status.h>

static int32_t sensing_prev_count = 0;
static float sensing_filtered_speed = 0.0f;

extern DynamicPlantModel dynamic_model;

void sdio_sensing_init(void)
{
    sdio_sensing_reset();
}

void sdio_sensing_compute_sample(
    SdioSensingSample *sample,
    uint32_t period_ms,
    int32_t count,
    int32_t prev_count,
    float previous_filtered_speed,
    float speed_filter_alpha
)
{
    if (sample == 0) {
        return;
    }

    sample->period_ms = period_ms;
    sample->count = count;
    sample->delta = count - prev_count;
    sample->sample_time_s = ((float)period_ms) / 1000.0f;
    sample->measured_speed = 0.0f;

    if (sample->sample_time_s > 0.0f) {
        sample->measured_speed = ((float)sample->delta) / sample->sample_time_s;
    }

    sample->filtered_speed =
        (1.0f - speed_filter_alpha) * previous_filtered_speed
        + speed_filter_alpha * sample->measured_speed;
}

void sdio_sensing_update(
    SdioSensingSample *sample,
    uint32_t period_ms,
    int32_t count,
    float speed_filter_alpha
)
{
    sdio_sensing_compute_sample(
        sample,
        period_ms,
        count,
        sensing_prev_count,
        sensing_filtered_speed,
        speed_filter_alpha
    );

    if (sample != 0) {
        sensing_prev_count = count;
        sensing_filtered_speed = sample->filtered_speed;
    }
}

void sdio_sensing_reset(void)
{
    sensing_prev_count = 0;
    sensing_filtered_speed = 0.0f;
}

void sdio_sensing_format_debug(char *buf, unsigned int buf_size)
{
    if (buf == 0 || buf_size == 0) {
        return;
    }

    snprintf(
        buf,
        buf_size,
        "SENSING_DEBUG PREV_COUNT=%ld FILTERED=%d",
        (long)sensing_prev_count,
        (int)sensing_filtered_speed
    );
}

void sdio_sensing_service_step(
    uint32_t now_ms,
    uint32_t period_ms,
    int32_t encoder_count,
    float speed_filter_alpha
)
{
    ARG_UNUSED(now_ms);

    SdioSensingSample sensing_sample;

    sdio_sensing_update(
        &sensing_sample,
        period_ms,
        encoder_count,
        speed_filter_alpha
    );

    sdio_state_set_speed(
        sensing_sample.measured_speed,
        sensing_sample.filtered_speed
    );

    int local_duty = sdio_state_get_duty();
    int local_target = (int)sdio_state_get_active_target();

    SdioRuntimeContext *ctx = sdio_runtime_context_get();

    sdio_runtime_context_sync_from_values(
        dynamic_model,
        sensing_sample.measured_speed,
        sensing_sample.filtered_speed,
        local_target,
        local_duty,
        ctx->neighbor_prediction,
        ctx->neighbor_penalty_weight,
        ctx->dmpc_enabled
    );

    float predicted_next_speed =
        dynamic_model.a * sensing_sample.filtered_speed +
        dynamic_model.b * (float)local_duty;

    float prediction_error =
        sensing_sample.measured_speed - predicted_next_speed;

    float filtered_prediction_error =
        sensing_sample.filtered_speed - predicted_next_speed;

    SdioControlStatus control_status;
    sdio_control_status_copy_to(&control_status);
    SdioTelemetrySample telemetry_sample;

    sdio_build_telemetry_sample(
        &telemetry_sample,
        now_ms,
        period_ms,
        local_duty,
        (long)encoder_count,
        (long)sensing_sample.delta,
        (int)sensing_sample.measured_speed,
        (int)sensing_sample.filtered_speed,
        (int)predicted_next_speed,
        (int)prediction_error,
        (int)filtered_prediction_error,
        local_target,
        control_status.mpc_best_cost,
        control_status.mpc_best_predicted_speed,
        control_status.controller_mode,
        control_status.pid_kp,
        control_status.pid_ki,
        control_status.pid_kd,
        (int)(dynamic_model.a * 1000.0f),
        (int)(dynamic_model.b * 1000.0f),
        (int)(speed_filter_alpha * 1000.0f),
        control_status.mpc_horizon,
        control_status.control_effort_lambda_scaled,
        (int)(ctx->neighbor_penalty_weight * 1000.0f),
        control_status.mpc_last_tracking_cost,
        control_status.mpc_last_effort_cost,
        control_status.mpc_last_neighbor_cost
    );

    static uint32_t telemetry_decimation_counter = 0;

    telemetry_decimation_counter++;

    if (telemetry_decimation_counter >= 10) {
        telemetry_decimation_counter = 0;
        sdio_telemetry_queue_push(&telemetry_sample);
    }
   
}
