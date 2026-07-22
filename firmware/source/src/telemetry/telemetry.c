#include <stdio.h>

#include <sdio/telemetry.h>

void sdio_telemetry_init(void)
{
}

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
)
{
    if (buf == 0 || buf_size == 0) {
        return;
    }

    snprintf(
        buf,
        buf_size,
        "%u,%u,%d,%ld,%ld,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d",
        now_ms,
        period_ms,
        duty,
        count,
        delta,
        measured_speed,
        filtered_speed,
        predicted_next_speed,
        prediction_error,
        filtered_prediction_error,
        target_speed,
        mpc_best_cost,
        mpc_best_predicted_speed,
        controller_mode,
        pid_kp,
        pid_ki,
        pid_kd,
        model_a_scaled,
        model_b_scaled,
        alpha_scaled,
        mpc_horizon,
        effort_lambda_scaled,
        neighbor_weight_scaled,
        mpc_tracking_cost,
        mpc_effort_cost,
        mpc_neighbor_cost
    );
}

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
)
{
    if (buf == 0 || buf_size == 0 || node_id == 0) {
        return;
    }

    snprintf(
        buf,
        buf_size,
        "PRED node=%s h0=%d h1=%d h2=%d h3=%d duty=%d target=%d",
        node_id,
        h0,
        h1,
        h2,
        h3,
        duty,
        target
    );
}

void sdio_format_telemetry_sample_csv(
    char *buf,
    size_t buf_size,
    const SdioTelemetrySample *sample
)
{
    if (buf == 0 || buf_size == 0 || sample == 0) {
        return;
    }

    sdio_format_telemetry_csv(
        buf,
        buf_size,
        sample->now_ms,
        sample->period_ms,
        sample->duty,
        sample->count,
        sample->delta,
        sample->measured_speed,
        sample->filtered_speed,
        sample->predicted_next_speed,
        sample->prediction_error,
        sample->filtered_prediction_error,
        sample->target_speed,
        sample->mpc_best_cost,
        sample->mpc_best_predicted_speed,
        sample->controller_mode,
        sample->pid_kp,
        sample->pid_ki,
        sample->pid_kd,
        sample->model_a_scaled,
        sample->model_b_scaled,
        sample->alpha_scaled,
        sample->mpc_horizon,
        sample->effort_lambda_scaled,
        sample->neighbor_weight_scaled,
        sample->mpc_tracking_cost,
        sample->mpc_effort_cost,
        sample->mpc_neighbor_cost
    );
}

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
)
{
    if (sample == 0) {
        return;
    }

    sample->now_ms = now_ms;
    sample->period_ms = period_ms;
    sample->duty = duty;
    sample->count = count;
    sample->delta = delta;

    sample->measured_speed = measured_speed;
    sample->filtered_speed = filtered_speed;
    sample->predicted_next_speed = predicted_next_speed;
    sample->prediction_error = prediction_error;
    sample->filtered_prediction_error = filtered_prediction_error;

    sample->target_speed = target_speed;

    sample->mpc_best_cost = mpc_best_cost;
    sample->mpc_best_predicted_speed = mpc_best_predicted_speed;

    sample->controller_mode = controller_mode;

    sample->pid_kp = pid_kp;
    sample->pid_ki = pid_ki;
    sample->pid_kd = pid_kd;

    sample->model_a_scaled = model_a_scaled;
    sample->model_b_scaled = model_b_scaled;
    sample->alpha_scaled = alpha_scaled;

    sample->mpc_horizon = mpc_horizon;
    sample->effort_lambda_scaled = effort_lambda_scaled;
    sample->neighbor_weight_scaled = neighbor_weight_scaled;

    sample->mpc_tracking_cost = mpc_tracking_cost;
    sample->mpc_effort_cost = mpc_effort_cost;
    sample->mpc_neighbor_cost = mpc_neighbor_cost;
}

void sdio_build_prediction_horizon(
    int *prediction,
    int horizon,
    int initial_speed,
    const void *model,
    float duty,
    SdioPredictFn predict_fn
)
{
    int pred_speed = initial_speed;

    if (prediction == 0 || horizon <= 0 || predict_fn == 0) {
        return;
    }

    for (int i = 0; i < horizon; i++) {
        pred_speed = (int)predict_fn(
            model,
            (float)pred_speed,
            duty
        );

        prediction[i] = pred_speed;
    }
}
