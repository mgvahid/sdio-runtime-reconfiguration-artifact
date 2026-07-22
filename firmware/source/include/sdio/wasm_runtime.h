#ifndef SDIO_WASM_RUNTIME_H
#define SDIO_WASM_RUNTIME_H

#include <stdbool.h>
#include <stdint.h>

bool sdio_wasm_runtime_init(void);
bool sdio_wasm_is_initialized(void);

void sdio_wasm_pid_load_embedded(void);
void sdio_wasm_pid_unload_embedded(void);

int sdio_wasm_pid_update_with_gains(
    float target,
    float measurement,
    int kp,
    int ki,
    int kd
);

void sdio_wasm_pid_reset(void);

bool sdio_wasm_pid_is_ready(void);

void sdio_wasm_pid_set_embedded_image(const uint8_t *image, uint32_t size);

#endif