#include <stdio.h>
#include <string.h>

#include <zephyr.h>

#include <sdio/mpc_engine.h>
#include <sdio/event_publisher.h>
#include <sdio/plant_model.h>
#include <sdio/config.h>

extern void record_reconfiguration(
    const char *operation,
    uint32_t start_cycles,
    uint32_t end_cycles
);

extern int target_speed;
extern float filtered_speed;
extern int duty;
extern DynamicPlantModel dynamic_model;

extern int mpc_package_update_native(
    int target,
    int current_speed,
    int duty,
    int model_a_scaled,
    int model_b_scaled,
    int neighbor_h0,
    int neighbor_h1,
    int neighbor_h2,
    int neighbor_h3,
    int neighbor_weight_scaled,
    int dmpc_on
);

static MPCPackageEntry mpc_package_registry[MAX_MPC_PACKAGES];
static int mpc_package_count = 0;

static MPCPackageEntry *active_mpc_package = NULL;

static MPCPackageEntry *find_mpc_package(const char *name)
{
    for (int i = 0; i < mpc_package_count; i++) {
        if (mpc_package_registry[i].available &&
            strcmp(mpc_package_registry[i].name, name) == 0) {
            return &mpc_package_registry[i];
        }
    }

    return NULL;
}

void sdio_mpc_engine_register_native_package(void)
{
    if (find_mpc_package("MPC_NATIVE_ABI") != NULL) {
        publish_event("OK MPC_NATIVE_ALREADY_REGISTERED");
        return;
    }

    if (mpc_package_count >= MAX_MPC_PACKAGES) {
        publish_event("ERR MPC_PACKAGE_REGISTRY_FULL");
        return;
    }

    MPCPackageEntry *entry = &mpc_package_registry[mpc_package_count];

    snprintf(entry->name, sizeof(entry->name), "MPC_NATIVE_ABI");
    entry->update = mpc_package_update_native;
    entry->available = 1;

    mpc_package_count++;

    publish_event("OK REGISTER_MPC_NATIVE_ABI");
}

void sdio_mpc_engine_set_active_package(const char *name)
{
    MPCPackageEntry *package = find_mpc_package(name);

    if (package == NULL) {
        publish_event("ERR UNKNOWN_MPC_PACKAGE");
        return;
    }

    uint32_t t0 = k_cycle_get_32();

    active_mpc_package = package;

    uint32_t t1 = k_cycle_get_32();

    record_reconfiguration(
        "PACKAGE_SWITCH",
        t0,
        t1
    );

    publish_event("OK SET_MPC_PACKAGE");
}

void show_mpc_package_registry(void)
{
    char buffer[256];

    snprintf(
        buffer,
        sizeof(buffer),
        "MPC_PACKAGES COUNT=%d",
        mpc_package_count
    );

    publish_event(buffer);

    for (int i = 0; i < mpc_package_count; i++) {
        snprintf(
            buffer,
            sizeof(buffer),
            "MPC_PACKAGE[%d] NAME=%s",
            i,
            mpc_package_registry[i].name
        );

        publish_event(buffer);
    }
}

void show_active_mpc_package(void)
{
    char buffer[128];

    snprintf(
        buffer,
        sizeof(buffer),
        "ACTIVE_MPC_PACKAGE NAME=%s",
        sdio_mpc_engine_get_active_package_name()
    );

    publish_event(buffer);
}

int sdio_mpc_engine_has_active_package(void)
{
    return active_mpc_package != NULL &&
           active_mpc_package->available &&
           active_mpc_package->update != NULL;
}

int sdio_mpc_engine_dispatch(
    int target,
    int current_speed,
    int duty_value,
    int model_a_scaled,
    int model_b_scaled,
    int neighbor_h0,
    int neighbor_h1,
    int neighbor_h2,
    int neighbor_h3,
    int neighbor_weight_scaled,
    int dmpc_enabled_value
)
{
    if (!sdio_mpc_engine_has_active_package()) {
        return -1;
    }

    return active_mpc_package->update(
        target,
        current_speed,
        duty_value,
        model_a_scaled,
        model_b_scaled,
        neighbor_h0,
        neighbor_h1,
        neighbor_h2,
        neighbor_h3,
        neighbor_weight_scaled,
        dmpc_enabled_value
    );
}

const char *sdio_mpc_engine_get_active_package_name(void)
{
    return active_mpc_package ? active_mpc_package->name : "NONE";
}
