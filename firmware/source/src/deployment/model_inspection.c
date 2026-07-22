#include <stdio.h>

#include <sdio/model_inspection.h>
#include <sdio/model_binding.h>
#include <sdio/event_publisher.h>
#include <sdio/plant_model.h>
#include <sdio/runtime_context.h>

typedef struct
{
    const char *name;
    float (*predict_next)(
        const DynamicPlantModel *model,
        float current_speed,
        float duty_percent
    );
} PlantModelInterface;

extern DynamicPlantModel dynamic_model;
extern float speed_filter_alpha;
extern const char *active_model_name;
extern PlantModelInterface *active_model_interface;

void publish_model_debug(void)
{
    SdioRuntimeContext ctx;
    sdio_runtime_context_copy_to(&ctx);

    char buffer[256];

    snprintf(
        buffer,
        sizeof(buffer),
        "MODEL_DEBUG ACTIVE=%s BIND=%s A=%d B=%d ALPHA=%d IF=%s",
        active_model_name,
        sdio_model_binding_get_bound_model(),
        (int)(ctx.dynamic_model.a * 1000000.0f),
        (int)(ctx.dynamic_model.b * 1000000.0f),
        (int)(speed_filter_alpha * 1000.0f),
        active_model_interface->name
    );

    publish_event(buffer);
}