#include <stdint.h>

#include <zephyr.h>

#include <sdio/model_activation.h>
#include <sdio/model_registry.h>
#include <sdio/model_binding.h>
#include <sdio/event_publisher.h>
#include <sdio/plant_model.h>

extern DynamicPlantModel dynamic_model;
extern float speed_filter_alpha;
extern const char *active_model_name;

extern void record_reconfiguration(
    const char *operation,
    uint32_t start_cycles,
    uint32_t end_cycles
);

void activate_uploaded_model(const char *name)
{
    RuntimeModelEntry *entry = sdio_model_registry_find(name);

    if (entry == NULL) {
        publish_event("ERR UNKNOWN_RUNTIME_MODEL");
        return;
    }

    uint32_t t0 = k_cycle_get_32();

    dynamic_model.a = entry->model.a;
    dynamic_model.b = entry->model.b;
    speed_filter_alpha = entry->filter_alpha;

    active_model_name = entry->name;

    bind_controller_model("MPC", entry->name);

    uint32_t t1 = k_cycle_get_32();

    record_reconfiguration(
        "MODEL_SWITCH",
        t0,
        t1
    );

    publish_event("OK ACTIVATE_MODEL");
}
