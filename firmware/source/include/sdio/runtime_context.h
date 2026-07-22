#ifndef SDIO_RUNTIME_CONTEXT_H
#define SDIO_RUNTIME_CONTEXT_H

#include <stdint.h>
#include <sdio/plant_model.h>
#include <sdio/config.h>

typedef struct
{
    float measured_speed;
    float filtered_speed;

    int target_speed;
    int duty;

    DynamicPlantModel dynamic_model;

    int neighbor_prediction[DMPC_PRED_HORIZON];
    float neighbor_penalty_weight;
    int dmpc_enabled;

} SdioRuntimeContext;

SdioRuntimeContext *sdio_runtime_context_get(void);

void sdio_runtime_context_init(
    DynamicPlantModel model,
    float measured_speed,
    float filtered_speed,
    int target_speed,
    int duty,
    const int *neighbor_prediction,
    float neighbor_penalty_weight,
    int dmpc_enabled
);

void sdio_runtime_context_sync_from_values(
    DynamicPlantModel model,
    float measured_speed,
    float filtered_speed,
    int target_speed,
    int duty,
    const int *neighbor_prediction,
    float neighbor_penalty_weight,
    int dmpc_enabled
);

void sdio_runtime_context_set_dmpc_enabled(int dmpc_enabled);
int sdio_runtime_context_get_dmpc_enabled(void);
void sdio_runtime_context_set_neighbor_prediction(
    const int *neighbor_prediction
);

void sdio_runtime_context_copy_to(
    SdioRuntimeContext *dst
);

#endif
