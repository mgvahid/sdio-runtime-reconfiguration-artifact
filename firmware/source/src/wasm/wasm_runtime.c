#include <zephyr.h>
#include <stdbool.h>
#include <stdint.h>

#include "bh_platform.h"
#include "bh_log.h"
#include "wasm_export.h"

#include <sdio/wasm_runtime.h>
#include <sdio/event_publisher.h>

#define WAMR_STACK_SIZE 8192
#define WAMR_HEAP_SIZE  (128 * 1024)

static bool wamr_initialized = false;

static wasm_module_t wasm_module = NULL;
static wasm_module_inst_t wasm_module_inst = NULL;
static wasm_exec_env_t wasm_exec_env = NULL;
static wasm_function_inst_t wasm_pid_func = NULL;

static char wasm_error_buf[128];

static int wasm_pid_integral = 0;
static int wasm_pid_prev_error = 0;

static const uint8_t *embedded_pid_image = NULL;
static uint32_t embedded_pid_image_size = 0;

bool sdio_wasm_runtime_init(void)
{
    if (wamr_initialized) {
        return true;
    }

    static char global_heap_buf[WAMR_HEAP_SIZE];

    RuntimeInitArgs init_args;
    memset(&init_args, 0, sizeof(RuntimeInitArgs));

    init_args.mem_alloc_type = Alloc_With_Pool;
    init_args.mem_alloc_option.pool.heap_buf = global_heap_buf;
    init_args.mem_alloc_option.pool.heap_size = sizeof(global_heap_buf);

    if (!wasm_runtime_full_init(&init_args)) {
        publish_event("ERR WAMR_INIT_FAILED");
        return false;
    }

    wamr_initialized = true;
    publish_event("OK WAMR_INIT");
    return true;
}

void sdio_wasm_pid_unload_embedded(void)
{
    if (wasm_exec_env != NULL) {
        wasm_runtime_destroy_exec_env(wasm_exec_env);
        wasm_exec_env = NULL;
    }

    if (wasm_module_inst != NULL) {
        wasm_runtime_deinstantiate(wasm_module_inst);
        wasm_module_inst = NULL;
    }

    if (wasm_module != NULL) {
        wasm_runtime_unload(wasm_module);
        wasm_module = NULL;
    }

    wasm_pid_func = NULL;
    publish_event("OK UNLOAD_WASM_PID");
}

void sdio_wasm_pid_load_embedded(void)
{
    sdio_wasm_pid_unload_embedded();

    if (!sdio_wasm_runtime_init()) {
        publish_event("ERR WAMR_NOT_INITIALIZED");
        return;
    }

    if (embedded_pid_image == NULL || embedded_pid_image_size == 0) {
        publish_event("ERR WASM_PID_IMAGE_NOT_SET");
        return;
    }

    wasm_module =
        wasm_runtime_load(embedded_pid_image, embedded_pid_image_size,
                          wasm_error_buf, sizeof(wasm_error_buf));

    if (!wasm_module) {
        char buffer[128];

        snprintf(buffer, sizeof(buffer),
                 "ERR WASM_LOAD_FAILED %s", wasm_error_buf);

        publish_event(buffer);
        return;
    }

    wasm_module_inst =
        wasm_runtime_instantiate(
            wasm_module,
            WAMR_STACK_SIZE,
            WAMR_HEAP_SIZE,
            wasm_error_buf,
            sizeof(wasm_error_buf)
        );

    if (!wasm_module_inst) {
        publish_event("ERR WASM_INSTANTIATE_FAILED");
        return;
    }

    wasm_pid_func =
        wasm_runtime_lookup_function(wasm_module_inst, "controller_update");

    if (!wasm_pid_func) {
        publish_event("ERR WASM_PID_FUNC_NOT_FOUND");
        return;
    }

    wasm_exec_env =
        wasm_runtime_create_exec_env(wasm_module_inst, WAMR_STACK_SIZE);

    if (!wasm_exec_env) {
        publish_event("ERR WASM_EXEC_ENV_FAILED");
        return;
    }

    publish_event("OK WASM_PID_READY");
}

bool sdio_wasm_pid_is_ready(void)
{
    return wasm_pid_func != NULL &&
           wasm_exec_env != NULL &&
           wasm_module_inst != NULL;
}

int sdio_wasm_pid_update_with_gains(
    float target,
    float measurement,
    int kp,
    int ki,
    int kd
)
{
    if (!sdio_wasm_pid_is_ready()) {
        return 0;
    }

    uint32_t gains_packed =
        ((uint32_t)(kp & 0xFF)) |
        ((uint32_t)(ki & 0xFF) << 8) |
        ((uint32_t)(kd & 0xFF) << 16);

    uint32_t argv[6];

    argv[0] = (uint32_t)((int)target);
    argv[1] = (uint32_t)((int)measurement);
    argv[2] = 0;
    argv[3] = (uint32_t)wasm_pid_integral;
    argv[4] = (uint32_t)wasm_pid_prev_error;
    argv[5] = gains_packed;

    if (!wasm_runtime_call_wasm(
            wasm_exec_env,
            wasm_pid_func,
            6,
            argv)) {
        publish_event("ERR WASM_PID_CALL_FAILED");
        return 0;
    }

    int packed = (int)argv[0];

    int duty = packed & 0xFF;
    wasm_pid_integral = (packed >> 8) & 0xFFFF;
    wasm_pid_prev_error = ((int)target) - ((int)measurement);

    if (wasm_pid_integral & 0x8000) {
        wasm_pid_integral |= 0xFFFF0000;
    }

    return duty;
}

void sdio_wasm_pid_reset(void)
{
    wasm_pid_integral = 0;
    wasm_pid_prev_error = 0;
}

bool sdio_wasm_is_initialized(void)
{
    return wamr_initialized;
}

void sdio_wasm_pid_set_embedded_image(const uint8_t *image, uint32_t size)
{
    embedded_pid_image = image;
    embedded_pid_image_size = size;
}