#include <stdio.h>
#include <string.h>

#include <zephyr.h>

#include <sdio/model_binding.h>
#include <sdio/model_registry.h>
#include <sdio/event_publisher.h>

typedef struct
{
    char controller_name[32];
    char model_name[32];
    int active;
} ControllerModelBinding;

static ControllerModelBinding mpc_model_binding = {
    .controller_name = "MPC",
    .model_name = "DEFAULT",
    .active = 1
};

static const char *mpc_bound_model_name = "DEFAULT";

extern void record_reconfiguration(
    const char *operation,
    uint32_t start_cycles,
    uint32_t end_cycles
);

void show_controller_model_binding(void)
{
    char buffer[256];

    snprintf(
        buffer,
        sizeof(buffer),
        "BINDING CTRL=%s MODEL=%s ACTIVE=%d",
        mpc_model_binding.controller_name,
        mpc_model_binding.model_name,
        mpc_model_binding.active
    );

    publish_event(buffer);
}

void bind_controller_model(
    const char *controller_name,
    const char *model_name
)
{
    if (strcmp(controller_name, "MPC") != 0) {
        publish_event("ERR UNKNOWN_BIND_CONTROLLER");
        return;
    }

    if (strcmp(model_name, "DEFAULT") != 0 &&
        sdio_model_registry_find(model_name) == NULL) {
        publish_event("ERR UNKNOWN_BIND_MODEL");
        return;
    }

    uint32_t t0 = k_cycle_get_32();

    snprintf(
        mpc_model_binding.model_name,
        sizeof(mpc_model_binding.model_name),
        "%s",
        model_name
    );

    mpc_model_binding.active = 1;
    mpc_bound_model_name = mpc_model_binding.model_name;

    uint32_t t1 = k_cycle_get_32();

    record_reconfiguration(
        "MODEL_BIND",
        t0,
        t1
    );

    publish_event("OK BIND_CONTROLLER_MODEL");
}

const char *sdio_model_binding_get_bound_model(void)
{
    return mpc_bound_model_name;
}

int sdio_model_binding_is_active(void)
{
    return mpc_model_binding.active;
}