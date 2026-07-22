#include <string.h>

#include <sdio/runtime_context.h>

static SdioRuntimeContext runtime_ctx;

SdioRuntimeContext *sdio_runtime_context_get(void)
{
    return &runtime_ctx;
}

void sdio_runtime_context_init(
    DynamicPlantModel model,
    float measured_speed,
    float filtered_speed,
    int target_speed,
    int duty,
    const int *neighbor_prediction,
    float neighbor_penalty_weight,
    int dmpc_enabled
)
{
    runtime_ctx.dynamic_model = model;
    runtime_ctx.measured_speed = measured_speed;
    runtime_ctx.filtered_speed = filtered_speed;
    runtime_ctx.target_speed = target_speed;
    runtime_ctx.duty = duty;
    runtime_ctx.neighbor_penalty_weight = neighbor_penalty_weight;
    runtime_ctx.dmpc_enabled = dmpc_enabled;

    for (int i = 0; i < DMPC_PRED_HORIZON; i++) {
        runtime_ctx.neighbor_prediction[i] =
            neighbor_prediction ? neighbor_prediction[i] : 0;
    }
}

void sdio_runtime_context_sync_from_values(
    DynamicPlantModel model,
    float measured_speed,
    float filtered_speed,
    int target_speed,
    int duty,
    const int *neighbor_prediction,
    float neighbor_penalty_weight,
    int dmpc_enabled
)
{
    runtime_ctx.dynamic_model = model;
    runtime_ctx.measured_speed = measured_speed;
    runtime_ctx.filtered_speed = filtered_speed;
    runtime_ctx.target_speed = target_speed;
    runtime_ctx.duty = duty;
    runtime_ctx.neighbor_penalty_weight = neighbor_penalty_weight;
    runtime_ctx.dmpc_enabled = dmpc_enabled;

    for (int i = 0; i < DMPC_PRED_HORIZON; i++) {
        runtime_ctx.neighbor_prediction[i] = neighbor_prediction[i];
    }
}

void sdio_runtime_context_set_dmpc_enabled(int dmpc_enabled)
{
    runtime_ctx.dmpc_enabled = dmpc_enabled ? 1 : 0;
}

int sdio_runtime_context_get_dmpc_enabled(void)
{
    return runtime_ctx.dmpc_enabled;
}

void sdio_runtime_context_set_neighbor_prediction(
    const int *neighbor_prediction
)
{
    if (neighbor_prediction == NULL) {
        return;
    }

    for (int i = 0; i < DMPC_PRED_HORIZON; i++) {
        runtime_ctx.neighbor_prediction[i] = neighbor_prediction[i];
    }
}

void sdio_runtime_context_copy_to(
    SdioRuntimeContext *dst
)
{
    *dst = runtime_ctx;
}
