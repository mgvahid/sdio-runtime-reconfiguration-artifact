#ifndef SDIO_MPC_ENGINE_H
#define SDIO_MPC_ENGINE_H

#include <stdint.h>

#define MAX_MPC_PACKAGES 4

typedef int (*SdioMpcPackageUpdateFn)(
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
    int dmpc_enabled
);

typedef struct {
    char name[32];
    SdioMpcPackageUpdateFn update;
    int available;
} MPCPackageEntry;

void sdio_mpc_engine_register_native_package(void);
void sdio_mpc_engine_set_active_package(const char *name);

void show_mpc_package_registry(void);
void show_active_mpc_package(void);

int sdio_mpc_engine_has_active_package(void);

int sdio_mpc_engine_dispatch(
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
    int dmpc_enabled
);

const char *sdio_mpc_engine_get_active_package_name(void);

#endif
