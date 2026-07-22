#include <zephyr.h>
#include <stdio.h>
#include <string.h>

#include <rcl/rcl.h>
#include <rcl/error_handling.h>
#include <std_msgs/msg/string.h>
#include <std_msgs/msg/int32.h>

#include <rclc/rclc.h>
#include <rclc/executor.h>

#include <rmw_microros/rmw_microros.h>
#include <microros_transports.h>

#include "bh_platform.h"
#include "bh_log.h"
#include "pid_wasm.h"
#include "wasm_export.h"
#include <stdbool.h>

#include <storage/flash_map.h>
#include <drivers/flash.h>

#include <stdint.h>

#include <sdio/control.h>
#include <sdio/state.h>
#include <sdio/telemetry.h>
#include <sdio/sensing.h>
#include <sdio/motor_io.h>
#include <sdio/config.h>
#include <sdio/event_publisher.h>
#include <sdio/app_init.h>
#include <sdio/wasm_runtime.h>
#include <sdio/command_processor.h>
#include <sdio/runtime_inspection.h>
#include <sdio/model_registry.h>
#include <sdio/plant_model.h>
#include <sdio/model_registry.h>
#include <sdio/model_deployment.h>
#include <sdio/model_binding.h>
#include <sdio/model_activation.h>
#include <sdio/model_inspection.h>
#include <sdio/communication_profile.h>
#include <sdio/mpc_engine.h>
#include <sdio/runtime_context.h>
#include <sdio/communication_service.h>
#include <sdio/communication_thread.h>
#include <sdio/control_thread.h>
#include <sdio/thread_manager.h>
#include <sdio/runtime_metrics.h>
#include <sdio/control_status.h>
#include <sdio/telemetry_queue.h>
#include <sdio/communication_profiler.h>

#define RCCHECK(fn) { rcl_ret_t temp_rc = fn; if((temp_rc != RCL_RET_OK)){printk("Failed line %d: %d\n",__LINE__,(int)temp_rc);}}
#define RCSOFTCHECK(fn) { rcl_ret_t temp_rc = fn; if((temp_rc != RCL_RET_OK)){printk("Soft fail line %d: %d\n",__LINE__,(int)temp_rc);}}


#define DEFAULT_PID_KP 2
#define DEFAULT_PID_KI 0
#define DEFAULT_PID_KD 1

#define DEFAULT_MODEL_A 0.66360145f
#define DEFAULT_MODEL_B 0.33347553f

#define DEFAULT_FILTER_ALPHA 0.2f

#define DEFAULT_MPC_HORIZON 20
#define DEFAULT_MPC_LAMBDA 0.0f

#define DMPC_PRED_HORIZON 4

K_MUTEX_DEFINE(ros_publish_mutex);

const char *active_model_name = "DEFAULT";

const char *active_controller_package_name = "MPC_NATIVE";

rcl_publisher_t publisher;
std_msgs__msg__String msg;

rcl_publisher_t event_publisher;

rcl_publisher_t prediction_publisher;
std_msgs__msg__String prediction_msg;
static char prediction_buffer[128];

rcl_subscription_t sdio_config_subscriber;
std_msgs__msg__String sdio_config_msg;
char sdio_config_buffer[256];

rcl_subscription_t neighbor_prediction_subscriber;
std_msgs__msg__String neighbor_prediction_msg;
static char neighbor_prediction_buffer[128];

static char telemetry_buffer[256];

static uint32_t last_ms = 0;

static int duty = 0;

static float filtered_speed = 0.0f;
float speed_filter_alpha = 0.2f;

static float target_speed = 0.0f;
static int requested_target_speed = 0;

static int open_loop_enabled = 0;
static int requested_open_loop_duty = 0;

static float mpc_best_cost = 0.0f;
static float mpc_best_predicted_speed = 0.0f;

static float control_effort_lambda = 0.0f;

static float neighbor_penalty_weight = 0.05f;

static volatile int control_enabled = 0;

static int neighbor_speed = 0;
static int neighbor_duty = 0;
static int neighbor_target = 0;

static float mpc_last_tracking_cost = 0.0f;
static float mpc_last_effort_cost = 0.0f;
static float mpc_last_neighbor_cost = 0.0f;

static uint32_t neighbor_last_update_ms = 0;

static int local_prediction[DMPC_PRED_HORIZON] = {0};

static int pid_integral = 0;
static int pid_prev_error = 0;

static int pid_kp = 2;
static int pid_ki = 0;
static int pid_kd = 1;

static int wasm_pid_integral = 0;
static int wasm_pid_prev_error = 0;

static int controller_mode = 1;  // 0 = PID, 1 = MPC
static int requested_controller_mode = 1;

#define CONFIG_APP_STACK_SIZE       8192
#define CONFIG_APP_HEAP_SIZE        16384

static bool wasm_pid_ready = false;

int sdio_is_wasm_pid_ready(void)
{
    return wasm_pid_ready ? 1 : 0;
}

static char wasm_error_buf[128];

#define PACKAGE_UPLOAD_BUFFER_SIZE 8192

static int package_upload_active = 0;
static char package_upload_name[32];
static int package_expected_size = 0;
static int package_received_size = 0;
static int package_chunk_count = 0;
static int uploaded_package_available = 0;
char uploaded_package_name[32] = "";
static int uploaded_package_size = 0;
static uint32_t uploaded_package_checksum = 0;

static uint8_t package_upload_buffer[PACKAGE_UPLOAD_BUFFER_SIZE]
    __attribute__((aligned(64)));

static uint32_t package_expected_checksum = 0;

static bool uploaded_pid_ready = false;

static wasm_module_t uploaded_wasm_module = NULL;
static wasm_module_inst_t uploaded_wasm_inst = NULL;
static wasm_exec_env_t uploaded_wasm_exec_env = NULL;
static wasm_function_inst_t uploaded_pid_func = NULL;

static int uploaded_pid_integral = 0;
static int uploaded_pid_prev_error = 0;

static int uploaded_pid_runtime_is_valid(void)
{
    return uploaded_pid_ready &&
           uploaded_wasm_module != NULL &&
           uploaded_wasm_inst != NULL &&
           uploaded_wasm_exec_env != NULL &&
           uploaded_pid_func != NULL;
}

int sdio_is_uploaded_pid_runtime_valid(void)
{
    return uploaded_pid_runtime_is_valid() ? 1 : 0;
}

typedef struct {
    const char *name;
    void (*init)(void);
    int (*update)(float target, float measurement);
    void (*reset)(void);
} ControllerInterface;

typedef struct {
    const char *name;

    float (*predict_next)(
        const DynamicPlantModel *model,
        float current_speed,
        float duty_percent);
} PlantModelInterface;

DynamicPlantModel dynamic_model = {
    .a = 0.66360145f,
    .b = 0.33347553f
};

typedef struct {
    const char *name;
    float a;
    float b;
    float filter_alpha;
} ModelRegistryEntry;

static ModelRegistryEntry model_registry[] = {
    {"DEFAULT", DEFAULT_MODEL_A, DEFAULT_MODEL_B, DEFAULT_FILTER_ALPHA},

    /* Default model slot for second SDIO node / future board-specific identification. */

    {"BOARD2", DEFAULT_MODEL_A, DEFAULT_MODEL_B, DEFAULT_FILTER_ALPHA}
};

static const int model_registry_count =
    sizeof(model_registry) / sizeof(model_registry[0]);

static void sdio_load_wasm_pid_package(void);
static uint32_t compute_package_checksum(void);
static void try_load_uploaded_wasm_package(void);
static void try_load_embedded_wasm_package(void);
static void unload_wasm_pid_package(void);
static void try_instantiate_uploaded_wasm_package(void);
static void test_uploaded_pid_call(void);
static void unload_uploaded_pid_package(void);
static void load_uploaded_pid_as_runtime_package(void);
static void publish_runtime_min_status(void);
static void publish_state_min_status(void);
void publish_thread_stack_status(void);

static int find_model_by_name(const char *name, ModelRegistryEntry *model_out);
static void apply_model_profile(const ModelRegistryEntry *model);

static float plant_predict_next_speed(
    const DynamicPlantModel *model,
    float current_speed,
    float duty_percent)
{
    return model->a * current_speed + model->b * duty_percent;
}

static PlantModelInterface native_linear_model = {
    .name = "NATIVE_LINEAR_MODEL",
    .predict_next = plant_predict_next_speed
};

PlantModelInterface *active_model_interface = &native_linear_model;

static int mpc_horizon = 20;

static int tiny_mpc_choose_duty(
    const DynamicPlantModel *model,
    float current_speed,
    float target,
    const SdioRuntimeContext *ctx)
{
    const int candidates[] =
    {
        0,
        10,
        20,
        30,
        40,
        50,
        60,
        70,
        80,
        90,
        100
    };

const int n = 11;

    int best_duty = 0;
    float best_cost = 1e9f;
    float best_predicted_speed = 0.0f;
    float tracking_sum = 0.0f;
    float effort_sum = 0.0f;
    float neighbor_sum = 0.0f;

    for (int i = 0; i < n; i++) {
        int u = candidates[i];

        float v_pred = current_speed;
        float cost = 0.0f;

        for (int h = 0; h < mpc_horizon; h++) {
            v_pred = active_model_interface->predict_next(model, v_pred, (float)u);

            float error = target - v_pred;
            float effort = control_effort_lambda * ((float)u) * ((float)u);

            float neighbor_error = 0.0f;
            float neighbor_penalty = 0.0f;

            if (ctx != NULL &&
                ctx->dmpc_enabled &&
                neighbor_last_update_ms > 0 &&
                h < DMPC_PRED_HORIZON) {

                neighbor_error =
                    v_pred - (float)ctx->neighbor_prediction[h];

                neighbor_penalty =
                    ctx->neighbor_penalty_weight *
                    neighbor_error *
                    neighbor_error;
            }

            tracking_sum += error * error;
            effort_sum += effort;
            neighbor_sum += neighbor_penalty;

            cost += error * error + effort + neighbor_penalty;
        }

        if (cost < best_cost) {
            best_cost = cost;
            best_duty = u;
            best_predicted_speed = v_pred;
        }
    }

    mpc_best_cost = best_cost;
    mpc_best_predicted_speed = best_predicted_speed;
    mpc_last_tracking_cost = tracking_sum;
    mpc_last_effort_cost = effort_sum;
    mpc_last_neighbor_cost = neighbor_sum;

    return best_duty;
}

typedef struct {
    char active_controller[32];
    int controller_mode;

    char active_controller_package[32];
    char active_model[32];
    float model_a;
    float model_b;
    float filter_alpha;

    RuntimeModelEntry models[MAX_RUNTIME_MODELS];
    int runtime_model_count;

    char active_binding_model[32];
    char active_comm_profile[32];
    int dmpc_enabled;

    int target_speed;

    int mpc_horizon;
    float control_effort_lambda;
    float neighbor_penalty_weight;

    char active_mpc_package[32];
} SdioPersistentState;

#define SDIO_RUNTIME_FLASH_MAGIC 0x53445243u
#define SDIO_RUNTIME_FLASH_VERSION 1u
#define SDIO_RUNTIME_FLASH_OFFSET 0
#define SDIO_RUNTIME_FLASH_ERASE_SIZE (16 * 1024)

typedef struct {
    uint32_t magic;
    uint32_t version;
    uint32_t state_size;
    uint32_t checksum;
    SdioPersistentState state;
} FlashPersistentState;

static FlashPersistentState flash_state;

static SdioPerfMetric perf_controller = {0, UINT64_MAX, 0, 0};
static SdioPerfMetric perf_package = {0, UINT64_MAX, 0, 0};
static SdioPerfMetric perf_model = {0, UINT64_MAX, 0, 0};
static SdioPerfMetric perf_loop = {0, UINT64_MAX, 0, 0};
static SdioPerfMetric perf_control_thread = {0, UINT64_MAX, 0, 0};

static uint32_t perf_samples = 0;

static void publish_perf_stats(void);
static void reset_perf_stats(void);

static uint64_t last_reconfig_ns = 0;
static char last_reconfig_operation[64] = "NONE";

void record_reconfiguration(
    const char *operation,
    uint32_t t0,
    uint32_t t1)
{
    last_reconfig_ns =
        k_cyc_to_ns_floor64(t1 - t0);

    strncpy(
        last_reconfig_operation,
        operation,
        sizeof(last_reconfig_operation) - 1
    );

    last_reconfig_operation[
        sizeof(last_reconfig_operation) - 1
    ] = '\0';
}

// MPC wrapper functions

static void mpc_controller_init(void)
{
    filtered_speed = 0.0f;
}

static int mpc_controller_update(float target, float measurement)
{
    ARG_UNUSED(measurement);

    SdioRuntimeContext *ctx = sdio_runtime_context_get();

    if (sdio_mpc_engine_has_active_package()) {
        uint32_t pkg_t0 = k_cycle_get_32();

        int result = sdio_mpc_engine_dispatch(
            (int)target,
            (int)ctx->filtered_speed,
            ctx->duty,
            (int)(ctx->dynamic_model.a * 1000000.0f),
            (int)(ctx->dynamic_model.b * 1000000.0f),
            ctx->neighbor_prediction[0],
            ctx->neighbor_prediction[1],
            ctx->neighbor_prediction[2],
            ctx->neighbor_prediction[3],
            (int)(ctx->neighbor_penalty_weight * 1000.0f),
            ctx->dmpc_enabled
        );

        uint32_t pkg_t1 = k_cycle_get_32();

        sdio_perf_update(
            &perf_package,
            k_cyc_to_ns_floor64(pkg_t1 - pkg_t0)
        );

        return result;
    }

    return tiny_mpc_choose_duty(
        &ctx->dynamic_model,
        ctx->filtered_speed,
        target,
        ctx
    );
}


static void mpc_controller_reset(void)
{
    filtered_speed = 0.0f;
}

int mpc_package_update_native(
    int target,
    int current_speed,
    int current_duty,
    int model_a_scaled,
    int model_b_scaled,
    int neighbor_h0,
    int neighbor_h1,
    int neighbor_h2,
    int neighbor_h3,
    int neighbor_weight_scaled,
    int dmpc_on)
{
    ARG_UNUSED(current_duty);

    SdioRuntimeContext *ctx = sdio_runtime_context_get();

    DynamicPlantModel package_model;

    package_model.a = ((float)model_a_scaled) / 1000000.0f;
    package_model.b = ((float)model_b_scaled) / 1000000.0f;

    ctx->neighbor_prediction[0] = neighbor_h0;
    ctx->neighbor_prediction[1] = neighbor_h1;
    ctx->neighbor_prediction[2] = neighbor_h2;
    ctx->neighbor_prediction[3] = neighbor_h3;

    ctx->neighbor_penalty_weight =
        ((float)neighbor_weight_scaled) / 1000.0f;

    ctx->dmpc_enabled = dmpc_on;

    int result = tiny_mpc_choose_duty(
        &package_model,
        (float)current_speed,
        (float)target,
        ctx
    );

    return result;
}

static void test_mpc_package_abi(void)
{
    SdioRuntimeContext ctx;

    sdio_runtime_context_copy_to(&ctx);

    int result = mpc_package_update_native(
        ctx.target_speed,
        (int)ctx.filtered_speed,
        ctx.duty,
        (int)(ctx.dynamic_model.a * 1000000.0f),
        (int)(ctx.dynamic_model.b * 1000000.0f),
        ctx.neighbor_prediction[0],
        ctx.neighbor_prediction[1],
        ctx.neighbor_prediction[2],
        ctx.neighbor_prediction[3],
        (int)(ctx.neighbor_penalty_weight * 1000.0f),
        ctx.dmpc_enabled
    );

    char buffer[256];

    snprintf(
        buffer,
        sizeof(buffer),
        "MPC_PACKAGE_ABI_RESULT DUTY=%d TARGET=%d SPEED=%d DMPC=%d",
        result,
        ctx.target_speed,
        (int)ctx.filtered_speed,
        ctx.dmpc_enabled
    );

    publish_event(buffer);
}

// end of the MPC wrapper functions

static int clamp_int(int value, int min_value, int max_value)
{
    if (value < min_value) return min_value;
    if (value > max_value) return max_value;
    return value;
}

// PID controller functions
static void pid_controller_init(void)
{
    pid_integral = 0;
    pid_prev_error = 0;
}

static int pid_controller_update(float target, float measurement)
{
    int error = (int)(target - measurement);

    pid_integral += error;
    pid_integral = clamp_int(pid_integral, -100, 100);

    int derivative = error - pid_prev_error;

    int correction =
        pid_kp * error +
        pid_ki * pid_integral +
        pid_kd * derivative;

    pid_prev_error = error;

    duty += correction;
    duty = clamp_int(duty, 0, 100);

    return duty;
}

static void pid_controller_reset(void)
{
    pid_integral = 0;
    pid_prev_error = 0;
}

// end of the PID controller functions

static void wasm_pid_controller_init(void)
{
    /* WASM package loading is handled by runtime package commands. */
}

static void uploaded_pid_controller_init(void)
{
    uploaded_pid_integral = 0;
    uploaded_pid_prev_error = 0;
}

static int uploaded_pid_controller_update(float target, float measurement)
{
    if (!uploaded_pid_ready ||
        uploaded_pid_func == NULL ||
        uploaded_wasm_exec_env == NULL ||
        uploaded_wasm_inst == NULL) {
        return 0;
    }

    int speed_i = (int)measurement;
    int target_i = (int)target;
    int prev_duty_i = duty;

    uint32_t argv[3];

    argv[0] = (uint32_t)speed_i;
    argv[1] = (uint32_t)target_i;
    argv[2] = (uint32_t)prev_duty_i;

    bool ok = wasm_runtime_call_wasm(
        uploaded_wasm_exec_env,
        uploaded_pid_func,
        3,
        argv
    );

    if (!ok) {
        publish_event("ERR UPLOADED_CONTROLLER_CALL_FAILED");
        return duty;
    }

    int new_duty = (int)argv[0];
    new_duty = clamp_int(new_duty, 0, 100);

    return new_duty;
}

static void uploaded_pid_controller_reset(void)
{
    uploaded_pid_integral = 0;
    uploaded_pid_prev_error = 0;
}

// active controller

static ControllerInterface pid_controller = {
    .name = "PID",
    .init = pid_controller_init,
    .update = pid_controller_update,
    .reset = pid_controller_reset
};

static ControllerInterface mpc_controller = {
    .name = "MPC",
    .init = mpc_controller_init,
    .update = mpc_controller_update,
    .reset = mpc_controller_reset
};

static int wasm_pid_controller_update(float target, float measurement)
{
    return sdio_wasm_pid_update_with_gains(
        target,
        measurement,
        pid_kp,
        pid_ki,
        pid_kd
    );
}

static void wasm_pid_controller_reset(void)
{
    sdio_wasm_pid_reset();
}

static ControllerInterface wasm_pid_controller = {
    .name = "WASM_PID",
    .init = NULL,
    .update = wasm_pid_controller_update,
    .reset = sdio_wasm_pid_reset
};

static ControllerInterface uploaded_pid_controller = {
    .name = "UPLOADED_PID",
    .init = uploaded_pid_controller_init,
    .update = uploaded_pid_controller_update,
    .reset = uploaded_pid_controller_reset
};

typedef struct {
    const char *name;
    int mode;
    ControllerInterface *controller;
} ControllerRegistryEntry;

//controller registry

static ControllerRegistryEntry controller_registry[] = {
    {"PID", CONTROLLER_MODE_PID, &pid_controller},
    {"MPC", CONTROLLER_MODE_MPC, &mpc_controller},
    {"WASM_PID", CONTROLLER_MODE_WASM_PID, &wasm_pid_controller},
    {"UPLOADED_PID", CONTROLLER_MODE_UPLOADED_PID, &uploaded_pid_controller}
};

typedef struct {
    const char *package_name;
    const char *controller_name;
    int controller_mode;
    int is_wasm;
    int is_available;
} ControllerPackageEntry;

static ControllerPackageEntry controller_package_registry[] = {
    {"PID_NATIVE", "PID", CONTROLLER_MODE_PID, 0, 1},
    {"MPC_NATIVE", "MPC", CONTROLLER_MODE_MPC, 0, 1},

    /*
     * Future deployable package.
     * Registered now, executable later in M11.
     */
    {"WASM_PID_V1", "WASM_PID", CONTROLLER_MODE_WASM_PID, 1, 0}
};

static const int controller_package_count =
    sizeof(controller_package_registry) / sizeof(controller_package_registry[0]);

static const int controller_registry_count =
    sizeof(controller_registry) / sizeof(controller_registry[0]);

int find_controller_mode_by_name(const char *name, int *mode_out)
{
    for (int i = 0; i < controller_registry_count; i++) {
        if (strcmp(name, controller_registry[i].name) == 0) {
            *mode_out = controller_registry[i].mode;
            return 1;
        }
    }

    return 0;
}

void publish_controller_list(void)
{
    publish_event("CONTROLLERS PID MPC WASM_PID UPLOADED_PID");
}

static ControllerInterface *active_controller = &mpc_controller;

static void publish_uploaded_runtime_status(const char *tag)
{
    char buffer[320];

    snprintf(
        buffer,
        sizeof(buffer),
        "UPLOADED_RUNTIME TAG=%s READY=%d VALID=%d MODULE=%p INST=%p EXEC=%p FUNC=%p ACTIVE=%d EXEC_STACK=%d",
        tag != NULL ? tag : "NONE",
        uploaded_pid_ready ? 1 : 0,
        uploaded_pid_runtime_is_valid(),
        (void *)uploaded_wasm_module,
        (void *)uploaded_wasm_inst,
        (void *)uploaded_wasm_exec_env,
        (void *)uploaded_pid_func,
        active_controller == &uploaded_pid_controller ? 1 : 0,
        CONFIG_APP_STACK_SIZE
    );

    publish_event(buffer);
}

static const char *active_controller_safe_name(void)
{
    if (active_controller == &pid_controller) {
        return "PID";
    }

    if (active_controller == &mpc_controller) {
        return "MPC";
    }

    if (active_controller == &wasm_pid_controller) {
        return "WASM_PID";
    }

    if (active_controller == &uploaded_pid_controller) {
        return "UPLOADED_PID";
    }

    return "UNKNOWN";
}

static int select_controller(int mode)
{
    ControllerInterface *new_controller = NULL;

    for (int i = 0; i < controller_registry_count; i++) {
        if (controller_registry[i].mode == mode) {
            new_controller = controller_registry[i].controller;
            break;
        }
    }

    if (mode == CONTROLLER_MODE_UPLOADED_PID) {
        publish_uploaded_runtime_status("SELECT_VALIDATE");

        if (!uploaded_pid_runtime_is_valid()) {
            publish_event("ERR UPLOADED_PID_RUNTIME_INVALID");
            return 0;
        }
    }

    if (new_controller == NULL) {
        publish_event("ERR CONTROLLER_NOT_FOUND");
        return 0;
    }

    if (new_controller == active_controller) {
        if (mode == CONTROLLER_MODE_UPLOADED_PID) {
            publish_uploaded_runtime_status("SELECT_ALREADY_ACTIVE");
        }

        return 1;
    }

    active_controller = new_controller;

    if (mode == CONTROLLER_MODE_UPLOADED_PID) {
        publish_uploaded_runtime_status("SELECT_AFTER_ASSIGN");
    }

    if (active_controller->reset != NULL) {
        active_controller->reset();
    }

    if (mode == CONTROLLER_MODE_UPLOADED_PID) {
        publish_uploaded_runtime_status("SELECT_AFTER_RESET");
    }

    if (active_controller == &mpc_controller) {
        ModelRegistryEntry selected_model;

        if (find_model_by_name(sdio_model_binding_get_bound_model(), &selected_model)) {
            apply_model_profile(&selected_model);
        }
    }

    publish_event("OK CONTROLLER_SWITCHED");
    printk("Switched controller to: %s\n", active_controller->name);

    return 1;
}

void neighbor_prediction_callback(const void *msgin)
{
    const std_msgs__msg__String *msg =
        (const std_msgs__msg__String *)msgin;

    int h0 = 0, h1 = 0, h2 = 0, h3 = 0;
    int duty = 0;
    int target = 0;

    if (sscanf(
            msg->data.data,
            "PRED node=%*s h0=%d h1=%d h2=%d h3=%d duty=%d target=%d",
            &h0, &h1, &h2, &h3, &duty, &target) == 6)
    {
        int parsed_prediction[DMPC_PRED_HORIZON] = {h0, h1, h2, h3};
        sdio_runtime_context_set_neighbor_prediction(parsed_prediction);

        neighbor_speed = h0;
        neighbor_duty = duty;
        neighbor_target = target;
        neighbor_last_update_ms = k_uptime_get_32();
    }
}

static void reset_pid_defaults(void)
{
    pid_kp = DEFAULT_PID_KP;
    pid_ki = DEFAULT_PID_KI;
    pid_kd = DEFAULT_PID_KD;
}

static void reset_model_defaults(void)
{
    dynamic_model.a = DEFAULT_MODEL_A;
    dynamic_model.b = DEFAULT_MODEL_B;
    speed_filter_alpha = DEFAULT_FILTER_ALPHA;
}

static void reset_mpc_defaults(void)
{
    mpc_horizon = DEFAULT_MPC_HORIZON;
    control_effort_lambda = DEFAULT_MPC_LAMBDA;
}

static void reset_all_defaults(void)
{
    reset_pid_defaults();
    reset_model_defaults();
    reset_mpc_defaults();
}

static void load_safe_profile(void)
{
    pid_kp = 1;
    pid_ki = 0;
    pid_kd = 0;

    mpc_horizon = 10;
    control_effort_lambda = 1.0f;
}

static void load_aggressive_profile(void)
{
    pid_kp = 4;
    pid_ki = 0;
    pid_kd = 2;

    mpc_horizon = 30;
    control_effort_lambda = 0.0f;
}

static int find_model_by_name(const char *name, ModelRegistryEntry *model_out)
{
    for (int i = 0; i < model_registry_count; i++) {
        if (strcmp(name, model_registry[i].name) == 0) {
            *model_out = model_registry[i];
            return 1;
        }
    }

    return 0;
}

static void apply_model_profile(const ModelRegistryEntry *model)
{
    dynamic_model.a = model->a;
    dynamic_model.b = model->b;
    speed_filter_alpha = model->filter_alpha;

    active_model_name = model->name;
}

void publish_model_list(void)
{
    char buffer[256];

    snprintf(
        buffer,
        sizeof(buffer),
        "MODELS DEFAULT BOARD2"
    );

    for (int i = 0; i < sdio_model_registry_count(); i++) {
        RuntimeModelEntry *entry = sdio_model_registry_get(i);

        if (entry != NULL && entry->available) {
            strncat(buffer, " ", sizeof(buffer) - strlen(buffer) - 1);
            strncat(buffer, entry->name,
                    sizeof(buffer) - strlen(buffer) - 1);
        }
    }

    publish_event(buffer);
}

void publish_bindings(void)
{
    char buffer[128];

    snprintf(buffer, sizeof(buffer),
             "BINDINGS MPC=%s", sdio_model_binding_get_bound_model());

    publish_event(buffer);
}

void publish_runtime_status(void)
{
    if (active_controller == &uploaded_pid_controller) {
        publish_runtime_min_status();
        return;
    }

    char runtime_buffer[512];

    snprintf(
        runtime_buffer,
        sizeof(runtime_buffer),
        "RUNTIME CTRL=%s MODEL=%s MPC_BIND=%s PACKAGE=%s TELEMETRY=%s EVENT=%s UPLOADED_READY=%s NEIGHBOR_SPEED=%d NEIGHBOR_TARGET=%d DMPC=%d MODEL_IF=%s BIND_ACTIVE=%d MPC_PKG=%s CONTROL_ENABLED=%d",
        active_controller_safe_name(),
        active_model_name,
        sdio_model_binding_get_bound_model(),
        active_controller_package_name,
        is_endpoint_enabled(SDIO_TELEMETRY_TOPIC) ? "ON" : "OFF",
        is_endpoint_enabled(SDIO_EVENT_TOPIC) ? "ON" : "OFF",
        uploaded_pid_ready ? "YES" : "NO",
        neighbor_speed,
        neighbor_target,
        sdio_runtime_context_get_dmpc_enabled(),
        active_model_interface->name,
        sdio_model_binding_is_active(),
        sdio_mpc_engine_get_active_package_name(),
        control_enabled
    );

    publish_event(runtime_buffer);
}

static void publish_runtime_min_status(void)
{
    char buffer[192];

    snprintf(
        buffer,
        sizeof(buffer),
        "RUNTIME_MIN MODE=%d CTRL=%s READY=%d VALID=%d ACTIVE=%d CONTROL=%d DUTY=%d",
        controller_mode,
        active_controller_safe_name(),
        uploaded_pid_ready ? 1 : 0,
        uploaded_pid_runtime_is_valid(),
        active_controller == &uploaded_pid_controller ? 1 : 0,
        control_enabled,
        duty
    );

    publish_event(buffer);
}

static void publish_state_min_status(void)
{
    char buffer[160];

    snprintf(
        buffer,
        sizeof(buffer),
        "STATE_MIN MODE=%d REQ_MODE=%d CONTROL=%d DUTY=%d OPEN_LOOP=%d REQ_DUTY=%d TARGET=%d",
        controller_mode,
        requested_controller_mode,
        control_enabled,
        duty,
        open_loop_enabled,
        requested_open_loop_duty,
        requested_target_speed
    );

    publish_event(buffer);
}

static void publish_sensing_debug(void)
{
    char buf[96];

    sdio_sensing_format_debug(buf, sizeof(buf));

    publish_event(buf);
}

static void publish_state_debug(void)
{
    char buf[160];

    sdio_state_format_debug(buf, sizeof(buf));

    publish_event(buf);
}

static void publish_control_queue_status(void)
{
    char buf[128];

    sdio_get_control_queue_status(buf, sizeof(buf));

    publish_event(buf);
}

static int find_controller_package_by_name(
    const char *package_name,
    ControllerPackageEntry *package_out)
{
    for (int i = 0; i < controller_package_count; i++) {
        if (strcmp(package_name, controller_package_registry[i].package_name) == 0) {
            *package_out = controller_package_registry[i];
            return 1;
        }
    }

    return 0;
}

static void publish_controller_package_list(void)
{
    char buffer[128];

    snprintf(
        buffer,
        sizeof(buffer),
        "PACKAGES PID_NATIVE MPC_NATIVE WASM_PID_V1"
    );

    if (uploaded_package_available) {
        strncat(buffer, " ", sizeof(buffer) - strlen(buffer) - 1);
        strncat(buffer, uploaded_package_name,
                sizeof(buffer) - strlen(buffer) - 1);
    }

    publish_event(buffer);
}

static void load_controller_package(const char *package_name)
{
    ControllerPackageEntry package;


    if (uploaded_package_available &&
        strcmp(package_name, uploaded_package_name) == 0) {

        load_uploaded_pid_as_runtime_package();

        if (uploaded_pid_ready) {
            active_controller_package_name = uploaded_package_name;
            requested_controller_mode = CONTROLLER_MODE_UPLOADED_PID;
            publish_event("OK LOAD_CONTROLLER_PACKAGE");
        }

        return;
    }

    if (!find_controller_package_by_name(package_name, &package)) {
        publish_event("ERR UNKNOWN_PACKAGE");
        return;
    }

    if (!package.is_available) {
        if (strcmp(package.package_name, "WASM_PID_V1") == 0) {
            sdio_wasm_pid_load_embedded();

            if (wasm_pid_ready) {
                active_controller_package_name = package.package_name;
                package.is_available = 1;
                requested_controller_mode = package.controller_mode;
                publish_event("OK LOAD_CONTROLLER_PACKAGE");
            }

            return;
        }

        publish_event("ERR PACKAGE_NOT_AVAILABLE");
        return;
    }

    active_controller_package_name = package.package_name;
    requested_controller_mode = package.controller_mode;

    publish_event("OK LOAD_CONTROLLER_PACKAGE");
}

//WAMR init function

static void unload_uploaded_pid_package(void)
{
    if (uploaded_wasm_exec_env != NULL) {
        wasm_runtime_destroy_exec_env(uploaded_wasm_exec_env);
        uploaded_wasm_exec_env = NULL;
    }

    if (uploaded_wasm_inst != NULL) {
        wasm_runtime_deinstantiate(uploaded_wasm_inst);
        uploaded_wasm_inst = NULL;
    }

    if (uploaded_wasm_module != NULL) {
        wasm_runtime_unload(uploaded_wasm_module);
        uploaded_wasm_module = NULL;
    }

    uploaded_pid_func = NULL;
    uploaded_pid_ready = false;
    uploaded_pid_integral = 0;
    uploaded_pid_prev_error = 0;

    publish_event("OK UNLOAD_UPLOADED_PID");
}

// WASM PID package load function

static void try_load_uploaded_wasm_package(void)
{
    char error_buf[128];
    char msg[160];

    if (!sdio_wasm_is_initialized()) {
        sdio_wasm_runtime_init();

        if (!sdio_wasm_is_initialized()) {
            publish_event("ERR WAMR_NOT_INITIALIZED");
            return;
        }
    }

    snprintf(
        msg,
        sizeof(msg),
        "UPLOAD_LOAD ADDR=%p SIZE=%d",
        package_upload_buffer,
        uploaded_package_size
    );

    publish_event(msg);
    
    wasm_module_t uploaded_module =
        wasm_runtime_load(
            (uint8_t *)package_upload_buffer,
            uploaded_package_size,
            error_buf,
            sizeof(error_buf)
        );

    if (!uploaded_module) {
        char msg[192];

        snprintf(
            msg,
            sizeof(msg),
            "ERR UPLOADED_WASM_LOAD_FAILED %s",
            error_buf
        );

        publish_event(msg);
        return;
    }

    publish_event("OK UPLOADED_WASM_LOADED");

    wasm_runtime_unload(uploaded_module);

    publish_event("OK UPLOADED_WASM_UNLOADED");
}

static void try_instantiate_uploaded_wasm_package(void)
{
    if (!sdio_wasm_is_initialized()) {
        sdio_wasm_runtime_init();

        if (!sdio_wasm_is_initialized()) {
            publish_event("ERR WAMR_NOT_INITIALIZED");
            return;
        }
    }

    char error_buf[128];

    wasm_module_t uploaded_module =
        wasm_runtime_load(
            (uint8_t *)package_upload_buffer,
            uploaded_package_size,
            error_buf,
            sizeof(error_buf)
        );

    if (!uploaded_module) {
        char msg[192];

        snprintf(
            msg,
            sizeof(msg),
            "ERR UPLOADED_WASM_LOAD_FAILED %s",
            error_buf
        );

        publish_event(msg);
        return;
    }

    publish_event("OK UPLOADED_WASM_LOADED");

    wasm_module_inst_t uploaded_inst =
        wasm_runtime_instantiate(
            uploaded_module,
            CONFIG_APP_STACK_SIZE,
            CONFIG_APP_HEAP_SIZE,
            error_buf,
            sizeof(error_buf)
        );

    if (!uploaded_inst) {
        char msg[192];

        snprintf(
            msg,
            sizeof(msg),
            "ERR UPLOADED_WASM_INSTANTIATE_FAILED %s",
            error_buf
        );

        publish_event(msg);
        wasm_runtime_unload(uploaded_module);
        return;
    }

    publish_event("OK UPLOADED_WASM_INSTANTIATED");

    wasm_function_inst_t uploaded_pid_func =
        wasm_runtime_lookup_function(uploaded_inst, "controller_update");

    if (!uploaded_pid_func) {
        publish_event("ERR UPLOADED_PID_FUNC_NOT_FOUND");
        wasm_runtime_deinstantiate(uploaded_inst);
        wasm_runtime_unload(uploaded_module);
        return;
    }

    publish_event("OK UPLOADED_PID_FUNC_FOUND");

    wasm_runtime_deinstantiate(uploaded_inst);
    wasm_runtime_unload(uploaded_module);

    publish_event("OK UPLOADED_WASM_RELEASED");
}

static void test_uploaded_pid_call(void)
{
    if (!sdio_wasm_is_initialized()) {
        sdio_wasm_runtime_init();

        if (!sdio_wasm_is_initialized()) {
            publish_event("ERR WAMR_NOT_INITIALIZED");
            return;
        }
    }

    char error_buf[128];

    wasm_module_t uploaded_module =
        wasm_runtime_load(
            (uint8_t *)package_upload_buffer,
            uploaded_package_size,
            error_buf,
            sizeof(error_buf)
        );

    if (!uploaded_module) {
        char msg[192];

        snprintf(
            msg,
            sizeof(msg),
            "ERR UPLOADED_WASM_LOAD_FAILED %s",
            error_buf
        );

        publish_event(msg);
        return;
    }

    wasm_module_inst_t uploaded_inst =
        wasm_runtime_instantiate(
            uploaded_module,
            CONFIG_APP_STACK_SIZE,
            CONFIG_APP_HEAP_SIZE,
            error_buf,
            sizeof(error_buf)
        );

    if (!uploaded_inst) {
        publish_event("ERR UPLOADED_WASM_INSTANTIATE_FAILED");
        wasm_runtime_unload(uploaded_module);
        return;
    }

    wasm_function_inst_t uploaded_pid_func =
        wasm_runtime_lookup_function(uploaded_inst, "controller_update");

    if (!uploaded_pid_func) {
        publish_event("ERR UPLOADED_PID_FUNC_NOT_FOUND");
        wasm_runtime_deinstantiate(uploaded_inst);
        wasm_runtime_unload(uploaded_module);
        return;
    }

    wasm_exec_env_t uploaded_exec_env =
        wasm_runtime_create_exec_env(uploaded_inst, CONFIG_APP_STACK_SIZE);

    if (!uploaded_exec_env) {
        publish_event("ERR UPLOADED_EXEC_ENV_FAILED");
        wasm_runtime_deinstantiate(uploaded_inst);
        wasm_runtime_unload(uploaded_module);
        return;
    }

    int target_i = 70;
    int y_i = 60;
    int duty_i = 20;
    int integral_i = 0;
    int prev_error_i = 0;

    uint32_t gains_packed =
        ((uint32_t)pid_kp & 0xFF) |
        (((uint32_t)pid_ki & 0xFF) << 8) |
        (((uint32_t)pid_kd & 0xFF) << 16);

    uint32_t argv[6];

    argv[0] = (uint32_t)target_i;
    argv[1] = (uint32_t)y_i;
    argv[2] = (uint32_t)duty_i;
    argv[3] = (uint32_t)integral_i;
    argv[4] = (uint32_t)prev_error_i;
    argv[5] = gains_packed;

    bool ok = wasm_runtime_call_wasm(
        uploaded_exec_env,
        uploaded_pid_func,
        6,
        argv
    );

    if (!ok) {
        publish_event("ERR UPLOADED_PID_CALL_FAILED");

        wasm_runtime_destroy_exec_env(uploaded_exec_env);
        wasm_runtime_deinstantiate(uploaded_inst);
        wasm_runtime_unload(uploaded_module);
        return;
    }

    int packed = (int)argv[0];

    int new_duty = packed & 0xFFFF;
    int new_integral = (packed >> 16) & 0xFFFF;

    if (new_integral & 0x8000) {
        new_integral |= 0xFFFF0000;
    }

    char msg[128];

    snprintf(
        msg,
        sizeof(msg),
        "UPLOADED_PID_RESULT DUTY=%d INTEGRAL=%d",
        new_duty,
        new_integral
    );

    publish_event(msg);

    wasm_runtime_destroy_exec_env(uploaded_exec_env);
    wasm_runtime_deinstantiate(uploaded_inst);
    wasm_runtime_unload(uploaded_module);

    publish_event("OK UPLOADED_PID_TEST_RELEASED");
}

static void load_uploaded_pid_as_runtime_package(void)
{
    if (!uploaded_package_available) {
        publish_event("ERR NO_UPLOADED_PACKAGE");
        return;
    }

    if (!sdio_wasm_is_initialized()) {
        sdio_wasm_runtime_init();

        if (!sdio_wasm_is_initialized()) {
            publish_event("ERR WAMR_NOT_INITIALIZED");
            return;
        }
    }

    unload_uploaded_pid_package();

    char error_buf[128];

    uploaded_wasm_module =
        wasm_runtime_load(
            (uint8_t *)package_upload_buffer,
            uploaded_package_size,
            error_buf,
            sizeof(error_buf)
        );

    if (!uploaded_wasm_module) {
        char msg[192];
        snprintf(msg, sizeof(msg),
                 "ERR UPLOADED_WASM_LOAD_FAILED %s", error_buf);
        publish_event(msg);
        return;
    }

    uploaded_wasm_inst =
        wasm_runtime_instantiate(
            uploaded_wasm_module,
            4 * 1024,
            4 * 1024,
            error_buf,
            sizeof(error_buf)
        );

    if (!uploaded_wasm_inst) {
        char msg[192];
        snprintf(
            msg,
            sizeof(msg),
            "ERR UPLOADED_WASM_INSTANTIATE_FAILED %s",
            error_buf
        );
        publish_event(msg);
        unload_uploaded_pid_package();
        return;
    }

    uploaded_pid_func =
        wasm_runtime_lookup_function(uploaded_wasm_inst, "controller_update");

    if (!uploaded_pid_func) {
        publish_event("ERR UPLOADED_PID_FUNC_NOT_FOUND");
        unload_uploaded_pid_package();
        return;
    }

    uploaded_wasm_exec_env =
        wasm_runtime_create_exec_env(uploaded_wasm_inst, CONFIG_APP_STACK_SIZE);

    if (!uploaded_wasm_exec_env) {
        publish_event("ERR UPLOADED_EXEC_ENV_FAILED");
        unload_uploaded_pid_package();
        return;
    }

    uploaded_pid_ready = true;
    uploaded_pid_integral = 0;
    uploaded_pid_prev_error = 0;

    publish_event("OK UPLOADED_PID_READY");
}

static void try_load_embedded_wasm_package(void)
{
    char error_buf[128];

    char msg[160];

    if (!sdio_wasm_is_initialized()) {
        sdio_wasm_runtime_init();

        if (!sdio_wasm_is_initialized()) {
            publish_event("ERR WAMR_NOT_INITIALIZED");
            return;
        }
    }

    snprintf(
        msg,
        sizeof(msg),
        "EMBED_LOAD ADDR=%p SIZE=%u",
        pid_wasm,
        pid_wasm_len
    );

    publish_event(msg);

    wasm_module_t test_module =
        wasm_runtime_load(
            pid_wasm,
            pid_wasm_len,
            error_buf,
            sizeof(error_buf)
        );

    if (!test_module) {
        char msg[192];

        snprintf(
            msg,
            sizeof(msg),
            "ERR EMBEDDED_WASM_LOAD_FAILED %s",
            error_buf
        );

        publish_event(msg);
        return;
    }

    publish_event("OK EMBEDDED_WASM_LOADED");

    wasm_runtime_unload(test_module);
}

static void load_endpoint_profile(const char *profile_name)
{
    if (strcmp(profile_name, "NORMAL") == 0) {
        set_endpoint_enabled(SDIO_EVENT_TOPIC, 1);
        set_endpoint_enabled(SDIO_TELEMETRY_TOPIC, 1);
        publish_event("OK LOAD_ENDPOINT_PROFILE NORMAL");
        return;
    }

    if (strcmp(profile_name, "SILENT") == 0) {
        publish_event("OK LOAD_ENDPOINT_PROFILE SILENT");
        set_endpoint_enabled(SDIO_TELEMETRY_TOPIC, 0);
        set_endpoint_enabled(SDIO_EVENT_TOPIC, 0);
        return;
    }

    if (strcmp(profile_name, "DEBUG") == 0) {
        set_endpoint_enabled(SDIO_EVENT_TOPIC, 1);
        set_endpoint_enabled(SDIO_TELEMETRY_TOPIC, 1);
        publish_event("OK LOAD_ENDPOINT_PROFILE DEBUG");
        return;
    }

    publish_event("ERR UNKNOWN_ENDPOINT_PROFILE");
}

static void begin_package_upload(const char *name, int expected_size)
{
    if (expected_size <= 0 || expected_size > PACKAGE_UPLOAD_BUFFER_SIZE) {
        publish_event("ERR PACKAGE_SIZE_INVALID");
        return;
    }

    snprintf(package_upload_name, sizeof(package_upload_name), "%s", name);

    package_expected_size = expected_size;
    package_received_size = 0;
    package_chunk_count = 0;
    package_upload_active = 1;
    memset(package_upload_buffer, 0, sizeof(package_upload_buffer));

    publish_event("OK BEGIN_PACKAGE");
}

static void abort_package_upload(void)
{
    package_upload_active = 0;
    package_expected_size = 0;
    package_received_size = 0;
    package_chunk_count = 0;
    package_upload_name[0] = '\0';

    publish_event("OK ABORT_PACKAGE");
}

static void show_package_upload_status(void)
{
    char buffer[128];

    snprintf(
        buffer,
        sizeof(buffer),
        "PACKAGE_UPLOAD ACTIVE=%d NAME=%s EXPECTED=%d RECEIVED=%d CHUNKS=%d",
        package_upload_active,
        package_upload_name,
        package_expected_size,
        package_received_size,
        package_chunk_count
    );

    publish_event(buffer);
}

static int hex_char_to_value(char c)
{
    if (c >= '0' && c <= '9') {
        return c - '0';
    }

    if (c >= 'A' && c <= 'F') {
        return c - 'A' + 10;
    }

    if (c >= 'a' && c <= 'f') {
        return c - 'a' + 10;
    }

    return -1;
}

static int decode_hex_to_buffer(const char *hex, uint8_t *out, int max_out)
{
    int hex_len = strlen(hex);

    if ((hex_len % 2) != 0) {
        return -1;
    }

    int out_len = hex_len / 2;

    if (out_len > max_out) {
        return -1;
    }

    for (int i = 0; i < out_len; i++) {
        int high = hex_char_to_value(hex[2 * i]);
        int low  = hex_char_to_value(hex[2 * i + 1]);

        if (high < 0 || low < 0) {
            return -1;
        }

        out[i] = (uint8_t)((high << 4) | low);
    }

    return out_len;
}

static void receive_package_chunk(int chunk_index, const char *data)
{
    ARG_UNUSED(chunk_index);

    if (!package_upload_active) {
        publish_event("ERR PACKAGE_UPLOAD_NOT_ACTIVE");
        return;
    }

    if (data == NULL) {
        publish_event("ERR PACKAGE_CHUNK_NULL");
        return;
    }

    int len = strlen(data);

    if (package_received_size + len > PACKAGE_UPLOAD_BUFFER_SIZE) {
        publish_event("ERR PACKAGE_BUFFER_OVERFLOW");
        return;
    }

    memcpy(
        &package_upload_buffer[package_received_size],
        data,
        len
    );

    package_received_size += len;
    package_chunk_count++;

    publish_event("OK PACKAGE_CHUNK");
}

static void receive_package_hex_chunk(int chunk_index, const char *hex_data)
{
    ARG_UNUSED(chunk_index);

    if (!package_upload_active) {
        publish_event("ERR PACKAGE_UPLOAD_NOT_ACTIVE");
        return;
    }

    if (hex_data == NULL) {
        publish_event("ERR PACKAGE_HEX_NULL");
        return;
    }

    uint8_t decoded[64];

    int decoded_len =
        decode_hex_to_buffer(
            hex_data,
            decoded,
            sizeof(decoded)
        );

    if (decoded_len < 0) {
        publish_event("ERR PACKAGE_HEX_DECODE");
        return;
    }

    if (package_received_size + decoded_len > PACKAGE_UPLOAD_BUFFER_SIZE) {
        publish_event("ERR PACKAGE_BUFFER_OVERFLOW");
        return;
    }

    memcpy(
        &package_upload_buffer[package_received_size],
        decoded,
        decoded_len
    );

    package_received_size += decoded_len;
    package_chunk_count++;

    publish_event("OK PACKAGE_HEX_CHUNK");
}

static void register_uploaded_package(void)
{
    snprintf(
        uploaded_package_name,
        sizeof(uploaded_package_name),
        "%s_UPLOADED",
        package_upload_name
    );

    uploaded_package_available = 1;
    uploaded_package_size = package_received_size;
    uploaded_package_checksum = compute_package_checksum();

    publish_event("OK REGISTER_UPLOADED_PACKAGE");
}

static void end_package_upload(void)
{
    if (package_received_size != package_expected_size) {
        publish_event("ERR PACKAGE_SIZE_MISMATCH");
        return;
    }

    uint32_t actual_checksum = compute_package_checksum();

    if (actual_checksum != package_expected_checksum) {
        publish_event("ERR PACKAGE_CHECKSUM_MISMATCH");
        return;
    }

    package_upload_active = 0;

    register_uploaded_package();

    publish_event("OK END_PACKAGE");
}

static void show_package_buffer_prefix(void)
{
    char buffer[128];

    int n = package_received_size;

    if (n > 32) {
        n = 32;
    }

    char preview[40];
    memset(preview, 0, sizeof(preview));

    memcpy(preview, package_upload_buffer, n);

    snprintf(
        buffer,
        sizeof(buffer),
        "PACKAGE_BUFFER_PREFIX %s",
        preview
    );

    publish_event(buffer);
}

static uint32_t compute_package_checksum(void)
{
    uint32_t sum = 0;

    for (int i = 0; i < package_received_size; i++) {
        sum += (uint8_t)package_upload_buffer[i];
    }

    return sum;
}

static void show_uploaded_package_status(void)
{
    char buffer[128];

    snprintf(
        buffer,
        sizeof(buffer),
        "UPLOADED_PACKAGE AVAILABLE=%d NAME=%s SIZE=%d CHECKSUM=%u",
        uploaded_package_available,
        uploaded_package_name,
        uploaded_package_size,
        uploaded_package_checksum
    );

    publish_event(buffer);
}

static void compare_uploaded_with_embedded(void)
{
    if (uploaded_package_size != pid_wasm_len) {
        publish_event("ERR PACKAGE_SIZE_DIFFERENT");
        return;
    }

    for (int i = 0; i < pid_wasm_len; i++) {

        if ((uint8_t)package_upload_buffer[i] !=
            (uint8_t)pid_wasm[i]) {

            char msg[128];

            snprintf(
                msg,
                sizeof(msg),
                "ERR PACKAGE_DIFF OFFSET=%d UP=%02X EMB=%02X",
                i,
                (uint8_t)package_upload_buffer[i],
                (uint8_t)pid_wasm[i]
            );

            publish_event(msg);
            return;
        }
    }

    publish_event("OK PACKAGE_IDENTICAL");
}

static void show_package_alignment(void)
{
    char msg[128];

    snprintf(
        msg,
        sizeof(msg),
        "ALIGN UPLOADED=%p EMBEDDED=%p",
        package_upload_buffer,
        pid_wasm
    );

    publish_event(msg);
}

static void publish_mpc_debug(void)
{
    char buffer[256];
    SdioRuntimeContext ctx;
    sdio_runtime_context_copy_to(&ctx);

    snprintf(
        buffer,
        sizeof(buffer),
        "MPC_DEBUG DUTY=%d TRACK=%d EFFORT=%d NEIGHBOR=%d WEIGHT=%d N_SPEED=%d N_TARGET=%d DMPC=%d PKG=%s",
        ctx.duty,
        (int)mpc_last_tracking_cost,
        (int)mpc_last_effort_cost,
        (int)mpc_last_neighbor_cost,
        (int)(ctx.neighbor_penalty_weight * 1000.0f),
        neighbor_speed,
        neighbor_target,
        ctx.dmpc_enabled,
        sdio_mpc_engine_get_active_package_name()
    );

    publish_event(buffer);
}

static uint32_t persistence_checksum32(const void *data, size_t len)
{
    const uint8_t *bytes = (const uint8_t *)data;
    uint32_t checksum = 2166136261u;

    for (size_t i = 0; i < len; i++) {
        checksum ^= bytes[i];
        checksum *= 16777619u;
    }

    return checksum;
}

static void force_persisted_restore_safe_control_off(void)
{
    control_enabled = 0;
    duty = 0;
    open_loop_enabled = 0;
    requested_open_loop_duty = 0;

    sdio_state_set_control_enabled(0);
    sdio_state_set_duty(0);

    sdio_apply_actuator_output();
}

static void capture_runtime_state(void)
{
    memset(&flash_state, 0, sizeof(flash_state));

    SdioPersistentState *persistent_state = &flash_state.state;
    
    const char *controller_name = "UNKNOWN";
    int controller_mode_value = -1;

    if (active_controller == &pid_controller) {
        controller_name = "PID";
        controller_mode_value = CONTROLLER_MODE_PID;
    }
    else if (active_controller == &mpc_controller) {
        controller_name = "MPC";
        controller_mode_value = CONTROLLER_MODE_MPC;
    }
    else if (active_controller == &wasm_pid_controller) {
        controller_name = "WASM_PID";
        controller_mode_value = CONTROLLER_MODE_WASM_PID;
    }
    else if (active_controller == &uploaded_pid_controller) {
        controller_name = "UPLOADED_PID";
        controller_mode_value = CONTROLLER_MODE_UPLOADED_PID;
    }

    snprintf(
        persistent_state->active_controller,
        sizeof(persistent_state->active_controller),
        "%s",
        controller_name
    );

    persistent_state->controller_mode = controller_mode_value;

    snprintf(
        persistent_state->active_controller_package,
        sizeof(persistent_state->active_controller_package),
        "%s",
        active_controller_package_name
    );

    snprintf(
        persistent_state->active_model,
        sizeof(persistent_state->active_model),
        "%s",
        active_model_name
    );

    persistent_state->model_a = dynamic_model.a;
    persistent_state->model_b = dynamic_model.b;
    persistent_state->filter_alpha = speed_filter_alpha;

    int model_count = sdio_model_registry_count();
    if (model_count > MAX_RUNTIME_MODELS) {
        model_count = MAX_RUNTIME_MODELS;
    }

    persistent_state->runtime_model_count = model_count;

    for (int i = 0; i < model_count; i++) {
        RuntimeModelEntry *entry = sdio_model_registry_get(i);

        if (entry != NULL) {
            persistent_state->models[i] = *entry;
        }
    }

    snprintf(
        persistent_state->active_binding_model,
        sizeof(persistent_state->active_binding_model),
        "%s",
        sdio_model_binding_get_bound_model()
    );

    snprintf(
        persistent_state->active_comm_profile,
        sizeof(persistent_state->active_comm_profile),
        "%s",
        sdio_get_active_communication_profile()
    );

    persistent_state->dmpc_enabled =
        sdio_runtime_context_get_dmpc_enabled();

    persistent_state->target_speed =
        sdio_state_get_target_request();

    persistent_state->mpc_horizon = mpc_horizon;
    persistent_state->control_effort_lambda = control_effort_lambda;
    persistent_state->neighbor_penalty_weight = neighbor_penalty_weight;

    snprintf(
        persistent_state->active_mpc_package,
        sizeof(persistent_state->active_mpc_package),
        "%s",
        sdio_mpc_engine_get_active_package_name()
    );
}


static void show_persistent_state(void)
{
    capture_runtime_state();

    SdioPersistentState *persistent_state = &flash_state.state;

    char buffer[256];

    snprintf(
        buffer,
        sizeof(buffer),
        "PERSIST CTRL=%s MODE=%d MODEL=%s BIND=%s COMM=%s DMPC=%d TARGET=%d MPCPKG=%s",
        persistent_state->active_controller,
        persistent_state->controller_mode,
        persistent_state->active_model,
        persistent_state->active_binding_model,
        persistent_state->active_comm_profile,
        persistent_state->dmpc_enabled,
        persistent_state->target_speed,
        persistent_state->active_mpc_package
    );

    publish_event(buffer);
}

static void save_runtime_state(void)
{
    capture_runtime_state();

    publish_event("OK SAVE_RUNTIME_STATE");
}

static void load_runtime_state(void)
{
    SdioPersistentState *persistent_state = &flash_state.state;

    force_persisted_restore_safe_control_off();

    if (strlen(persistent_state->active_controller) == 0 &&
        strlen(persistent_state->active_model) == 0 &&
        strlen(persistent_state->active_comm_profile) == 0) {
        publish_event("ERR NO_RUNTIME_STATE");
        return;
    }

    if (strlen(persistent_state->active_comm_profile) > 0) {
        apply_communication_profile(persistent_state->active_comm_profile);
    }

    sdio_runtime_context_set_dmpc_enabled(
        persistent_state->dmpc_enabled ? 1 : 0
    );

    requested_target_speed = persistent_state->target_speed;
    target_speed = (float)persistent_state->target_speed;
    sdio_state_set_target_request(persistent_state->target_speed);
    sdio_state_set_active_target(target_speed);

    if (persistent_state->mpc_horizon > 0) {
        mpc_horizon = persistent_state->mpc_horizon;
    }

    control_effort_lambda = persistent_state->control_effort_lambda;
    neighbor_penalty_weight = persistent_state->neighbor_penalty_weight;

    sdio_model_registry_init();

    for (int i = 0;
         i < persistent_state->runtime_model_count &&
         i < MAX_RUNTIME_MODELS;
         i++) {
        RuntimeModelEntry *entry = &persistent_state->models[i];

        if (entry->available) {
            sdio_model_registry_add_or_replace(
                entry->name,
                entry->model.a,
                entry->model.b,
                entry->filter_alpha
            );
        }
    }

    if (strlen(persistent_state->active_model) > 0 &&
        strcmp(persistent_state->active_model, "DEFAULT") != 0) {

        if (sdio_model_registry_find(persistent_state->active_model) == NULL) {
            sdio_model_registry_add_or_replace(
                persistent_state->active_model,
                persistent_state->model_a,
                persistent_state->model_b,
                persistent_state->filter_alpha
            );
        }

        activate_uploaded_model(
            persistent_state->active_model
        );
    }
    else {
        dynamic_model.a = persistent_state->model_a;
        dynamic_model.b = persistent_state->model_b;
        speed_filter_alpha = persistent_state->filter_alpha;
        active_model_name = "DEFAULT";
    }

    if (strlen(persistent_state->active_binding_model) > 0) {

        bind_controller_model(
            "MPC",
            persistent_state->active_binding_model
        );
    }

    if (strlen(persistent_state->active_mpc_package) > 0 &&
        strcmp(persistent_state->active_mpc_package, "NONE") != 0) {

        if (strcmp(persistent_state->active_mpc_package,
                   "MPC_NATIVE_ABI") == 0) {
            sdio_mpc_engine_set_active_package(
                persistent_state->active_mpc_package
            );
        }
        else {
            publish_event("WARN RESTORE_SKIP_MPC_PACKAGE");
        }
    }

    if (persistent_state->controller_mode == CONTROLLER_MODE_PID ||
        persistent_state->controller_mode == CONTROLLER_MODE_MPC) {

        requested_controller_mode = persistent_state->controller_mode;
        sdio_state_set_controller_request(persistent_state->controller_mode);
        sdio_send_control_command(
            SDIO_CONTROL_CMD_SET_CONTROLLER,
            persistent_state->controller_mode
        );

        if (persistent_state->controller_mode == CONTROLLER_MODE_PID) {
            active_controller_package_name = "PID_NATIVE";
        }
        else {
            active_controller_package_name = "MPC_NATIVE";
        }
    }
    else if (strlen(persistent_state->active_controller) > 0) {
        publish_event("WARN RESTORE_SKIP_CONTROLLER");
    }

    force_persisted_restore_safe_control_off();

    publish_event("OK LOAD_RUNTIME_STATE");
}


static void save_runtime_state_flash(void)
{
    capture_runtime_state();

    flash_state.magic = SDIO_RUNTIME_FLASH_MAGIC;
    flash_state.version = SDIO_RUNTIME_FLASH_VERSION;
    flash_state.state_size = sizeof(SdioPersistentState);
    flash_state.checksum =
        persistence_checksum32(&flash_state.state, sizeof(flash_state.state));

    if (sizeof(flash_state) > SDIO_RUNTIME_FLASH_ERASE_SIZE) {
        publish_event("ERR FLASH_STATE_TOO_LARGE");
        return;
    }

    const struct flash_area *fa;
    int rc = flash_area_open(FLASH_AREA_ID(storage), &fa);

    if (rc) {
        publish_event("ERR FLASH_OPEN");
        return;
    }

    rc = flash_area_erase(
        fa,
        SDIO_RUNTIME_FLASH_OFFSET,
        SDIO_RUNTIME_FLASH_ERASE_SIZE
    );
    if (rc) {
        flash_area_close(fa);
        publish_event("ERR FLASH_ERASE");
        return;
    }

    rc = flash_area_write(
        fa,
        SDIO_RUNTIME_FLASH_OFFSET,
        &flash_state,
        sizeof(flash_state)
    );
    flash_area_close(fa);

    if (rc) {
        publish_event("ERR FLASH_WRITE");
        return;
    }

    publish_event("OK SAVE_FLASH_STATE");
}

static void save_uploaded_package_flash(void)
{
    publish_event("ERR PACKAGE_FLASH_DISABLED_M72");
}

static void load_runtime_state_flash(void)
{
    const struct flash_area *fa;
    int rc = flash_area_open(FLASH_AREA_ID(storage), &fa);

    if (rc) {
        publish_event("ERR FLASH_OPEN");
        return;
    }

    rc = flash_area_read(
        fa,
        SDIO_RUNTIME_FLASH_OFFSET,
        &flash_state,
        sizeof(flash_state)
    );
    flash_area_close(fa);

    if (rc) {
        publish_event("ERR FLASH_READ");
        return;
    }

    if (flash_state.magic != SDIO_RUNTIME_FLASH_MAGIC) {
        publish_event("ERR FLASH_MAGIC");
        return;
    }

    if (flash_state.version != SDIO_RUNTIME_FLASH_VERSION) {
        publish_event("ERR FLASH_VERSION");
        return;
    }

    if (flash_state.state_size != sizeof(SdioPersistentState)) {
        publish_event("ERR FLASH_STATE_SIZE");
        return;
    }

    uint32_t checksum =
        persistence_checksum32(&flash_state.state, sizeof(flash_state.state));

    if (checksum != flash_state.checksum) {
        publish_event("ERR FLASH_CHECKSUM");
        return;
    }

    if (flash_state.state.runtime_model_count < 0 ||
        flash_state.state.runtime_model_count > MAX_RUNTIME_MODELS) {
        publish_event("ERR FLASH_MODEL_COUNT");
        return;
    }

    load_runtime_state();

    publish_event("OK LOAD_FLASH_STATE");
}

static void load_uploaded_package_flash(void)
{
    publish_event("ERR PACKAGE_FLASH_DISABLED_M72");
}

static void publish_perf_stats(void)
{
    char buffer[256];

    snprintf(
        buffer,
        sizeof(buffer),
        "PERF_CTRL SAMPLES=%u AVG=%llu MIN=%llu MAX=%llu",
        perf_controller.samples,
        sdio_perf_avg(&perf_controller),
        perf_controller.min_ns == UINT64_MAX ? 0 : perf_controller.min_ns,
        perf_controller.max_ns
    );
    publish_event(buffer);

    snprintf(
        buffer,
        sizeof(buffer),
        "PERF_PKG SAMPLES=%u AVG=%llu MIN=%llu MAX=%llu",
        perf_package.samples,
        sdio_perf_avg(&perf_package),
        perf_package.min_ns == UINT64_MAX ? 0 : perf_package.min_ns,
        perf_package.max_ns
    );
    publish_event(buffer);

    snprintf(
        buffer,
        sizeof(buffer),
        "PERF_MODEL SAMPLES=%u AVG=%llu MIN=%llu MAX=%llu",
        perf_model.samples,
        sdio_perf_avg(&perf_model),
        perf_model.min_ns == UINT64_MAX ? 0 : perf_model.min_ns,
        perf_model.max_ns
    );
    publish_event(buffer);

    snprintf(
        buffer,
        sizeof(buffer),
        "PERF_LOOP SAMPLES=%u AVG=%llu MIN=%llu MAX=%llu",
        perf_loop.samples,
        sdio_perf_avg(&perf_loop),
        perf_loop.min_ns == UINT64_MAX ? 0 : perf_loop.min_ns,
        perf_loop.max_ns
    );
    publish_event(buffer);

    snprintf(
        buffer,
        sizeof(buffer),
        "PERF_CONTROL_THREAD SAMPLES=%u AVG=%llu MIN=%llu MAX=%llu",
        perf_control_thread.samples,
        sdio_perf_avg(&perf_control_thread),
        perf_control_thread.min_ns == UINT64_MAX ? 0 : perf_control_thread.min_ns,
        perf_control_thread.max_ns
    );
    publish_event(buffer);

}

static void reset_perf_stats(void)
{
    sdio_perf_metric_init(&perf_controller);
    sdio_perf_metric_init(&perf_package);
    sdio_perf_metric_init(&perf_model);
    sdio_perf_metric_init(&perf_loop);
    sdio_perf_metric_init(&perf_control_thread);

    perf_samples = 0;

    publish_event("OK RESET_PERF_STATS");
}

static float telemetry_predict_adapter(
    const void *model,
    float current_speed,
    float duty_percent
)
{
    return plant_predict_next_speed(
        (const DynamicPlantModel *)model,
        current_speed,
        duty_percent
    );
}

//SDIO config callback
void sdio_config_callback(const void * msgin)
{
    const std_msgs__msg__String * msg =
        (const std_msgs__msg__String *)msgin;

    const char *cmd = msg->data.data;

    if (cmd == NULL) {
        publish_event("ERR NULL_CMD");
        return;
    }

    if (sdio_command_process_basic_debug(cmd)) {
        return;
    }

    if (sdio_command_process_runtime_inspection(cmd)) {
        return;
    }

    if (sdio_command_process_control(cmd)) {
        return;
    }

    if (strcmp(cmd, "LIST_CONTROLLER_PACKAGES") == 0) {
        publish_controller_package_list();
        return;
    }

    if (strncmp(cmd, "BEGIN_PACKAGE ", 14) == 0) {
        char name[32];
        int size = 0;
        uint32_t checksum = 0;

        if (sscanf(cmd, "BEGIN_PACKAGE %31s %d %u", name, &size, &checksum) == 3) {
            package_expected_checksum = checksum;
            begin_package_upload(name, size);
        } else {
            publish_event("ERR BEGIN_PACKAGE_PARSE");
        }

        return;
    }

    if (strncmp(cmd, "PACKAGE_CHUNK ", 14) == 0) {
        int chunk_index = 0;
        char data[64];

        if (sscanf(cmd, "PACKAGE_CHUNK %d %63s", &chunk_index, data) == 2) {
            receive_package_chunk(chunk_index, data);
        } else {
            publish_event("ERR PACKAGE_CHUNK_PARSE");
        }

        return;
    }

    if (strncmp(cmd, "PACKAGE_HEX_CHUNK ", 18) == 0) {
        int chunk_index = 0;
        char hex_data[224];

        if (sscanf(cmd, "PACKAGE_HEX_CHUNK %d %223s",
                   &chunk_index, hex_data) == 2) {
            receive_package_hex_chunk(chunk_index, hex_data);
        } else {
            publish_event("ERR PACKAGE_HEX_CHUNK_PARSE");
        }

        return;
    }

    if (strcmp(cmd, "END_PACKAGE") == 0) {
        end_package_upload();
        return;
    }

    if (strcmp(cmd, "ABORT_PACKAGE") == 0) {
        abort_package_upload();
        return;
    }

    if (strcmp(cmd, "SHOW_PACKAGE_UPLOAD") == 0) {
        show_package_upload_status();
        return;
    }

    if (strcmp(cmd, "SHOW_UPLOADED_PACKAGE") == 0) {
        show_uploaded_package_status();
        return;
    }

    if (strcmp(cmd, "SHOW_RUNTIME_MIN") == 0) {
        publish_runtime_min_status();
        return;
    }

    if (strcmp(cmd, "SHOW_STATE_MIN") == 0) {
        publish_state_min_status();
        return;
    }

    if (strcmp(cmd, "CHECK_UPLOADED_RUNTIME") == 0) {
        publish_uploaded_runtime_status("CHECK");
        return;
    }

    if (strcmp(cmd, "SHOW_PACKAGE_BUFFER") == 0) {
        show_package_buffer_prefix();
        return;
    }

    if (strcmp(cmd, "LIST_ENDPOINTS") == 0) {
        publish_endpoint_list();
        return;
    }

    if (strncmp(cmd, "SHOW_ENDPOINT ", 14) == 0) {
        const char *endpoint_name = cmd + 14;
        publish_endpoint_status(endpoint_name);
        return;
    }

    if (strncmp(cmd, "LOAD_ENDPOINT_PROFILE ", 22) == 0) {
        const char *profile_name = cmd + 22;
        load_endpoint_profile(profile_name);
        return;
    }

    if (strncmp(cmd, "ENABLE_ENDPOINT ", 16) == 0) {
        const char *endpoint_name = cmd + 16;
        set_endpoint_enabled(endpoint_name, 1);
        return;
    }

    if (strncmp(cmd, "DISABLE_ENDPOINT ", 17) == 0) {
        const char *endpoint_name = cmd + 17;
        set_endpoint_enabled(endpoint_name, 0);
        return;
    }

    if (strncmp(cmd, "LOAD_CONTROLLER_PACKAGE ", 24) == 0) {
        const char *package_name = cmd + 24;
        load_controller_package(package_name);
        return;
    }


    if (strcmp(cmd, "SHOW_CONTROL") == 0) {
        char buf[64];

        snprintf(
            buf,
            sizeof(buf),
            "CONTROL ENABLED=%d DUTY=%d",
            control_enabled,
            duty
        );

        publish_event(buf);
        return;
    }

    if (strncmp(cmd, "SET_MODEL ", 10) == 0) {
        const char *name = cmd + 10;
        ModelRegistryEntry selected_model;

        if (find_model_by_name(name, &selected_model)) {
            apply_model_profile(&selected_model);
            publish_event("OK SET_MODEL");
        } else {
            publish_event("ERR UNKNOWN_MODEL");
        }

        return;
    }

    if (strcmp(cmd, "RESET_PID") == 0) {
        reset_pid_defaults();
        publish_event("OK RESET_PID");
        return;
    }

    if (strcmp(cmd, "RESET_MODEL") == 0) {
        reset_model_defaults();
        publish_event("OK RESET_MODEL");
        return;
    }

    if (strcmp(cmd, "RESET_MPC") == 0) {
        reset_mpc_defaults();
        publish_event("OK RESET_MPC");
        return;
    }

    if (strcmp(cmd, "RESET_ALL") == 0) {
        reset_all_defaults();
        publish_event("OK RESET_ALL");
        return;
    }

    if (strcmp(cmd, "LOAD_PROFILE SAFE") == 0) {
        load_safe_profile();
        publish_event("OK LOAD_PROFILE SAFE");
        return;
    }

    if (strcmp(cmd, "LOAD_PROFILE AGGRESSIVE") == 0) {
        load_aggressive_profile();
        publish_event("OK LOAD_PROFILE AGGRESSIVE");
        return;
    }

    int value = 0;
    float fvalue = 0.0f;

    if (sscanf(cmd, "SET_PID_KP %d", &value) == 1) {
        if (value >= 0 && value <= 20) {
            pid_kp = value;
            publish_event("OK SET_PID_KP");
        } else {
            publish_event("ERR PID_KP_OUT_OF_RANGE");
        }
        return;
    }

    if (sscanf(cmd, "SET_PID_KI %d", &value) == 1) {
        if (value >= 0 && value <= 20) {
            pid_ki = value;
            publish_event("OK SET_PID_KI");
        } else {
            publish_event("ERR PID_KI_OUT_OF_RANGE");
        }
        return;
    }

    if (sscanf(cmd, "SET_PID_KD %d", &value) == 1) {
        if (value >= 0 && value <= 20) {
            pid_kd = value;
            publish_event("OK SET_PID_KD");
        } else {
            publish_event("ERR PID_KD_OUT_OF_RANGE");
        }
        return;
    }

    if (sscanf(cmd, "SET_MODEL_A %f", &fvalue) == 1) {
        if (fvalue >= -2.0f && fvalue <= 2.0f) {
            dynamic_model.a = fvalue;
            publish_event("OK SET_MODEL_A");
        } else {
            publish_event("ERR MODEL_A_OUT_OF_RANGE");
        }
        return;
    }

    if (sscanf(cmd, "SET_MODEL_B %f", &fvalue) == 1) {
        if (fvalue >= -2.0f && fvalue <= 2.0f) {
            dynamic_model.b = fvalue;
            publish_event("OK SET_MODEL_B");
        } else {
            publish_event("ERR MODEL_B_OUT_OF_RANGE");
        }
        return;
    }

    if (sscanf(cmd, "SET_FILTER_ALPHA %f", &fvalue) == 1) {
        if (fvalue >= 0.01f && fvalue <= 1.0f) {
            speed_filter_alpha = fvalue;
            publish_event("OK SET_FILTER_ALPHA");
        } else {
            publish_event("ERR FILTER_ALPHA_OUT_OF_RANGE");
        }
        return;
    }

    if (sscanf(cmd, "SET_MPC_HORIZON %d", &value) == 1) {
        if (value >= 1 && value <= 50) {
            mpc_horizon = value;
            publish_event("OK SET_MPC_HORIZON");
        } else {
            publish_event("ERR MPC_HORIZON_OUT_OF_RANGE");
        }
        return;
    }

    if (sscanf(cmd, "SET_MPC_LAMBDA %f", &fvalue) == 1) {
        if (fvalue >= 0.0f && fvalue <= 10.0f) {
            control_effort_lambda = fvalue;
            publish_event("OK SET_MPC_LAMBDA");
        } else {
            publish_event("ERR MPC_LAMBDA_OUT_OF_RANGE");
        }
        return;
    }

    if (sscanf(cmd, "SET_NEIGHBOR_WEIGHT %f", &fvalue) == 1) {
        if (fvalue >= 0.0f && fvalue <= 10.0f) {
            neighbor_penalty_weight = fvalue;
            publish_event("OK SET_NEIGHBOR_WEIGHT");
        } else {
            publish_event("ERR NEIGHBOR_WEIGHT_OUT_OF_RANGE");
        }
        return;
    }

    if (strcmp(cmd, "TEST_EMBEDDED_WAMR_LOAD") == 0) {
        try_load_embedded_wasm_package();
        return;
    }

    if (strcmp(cmd, "UNLOAD_WASM_PID") == 0) {
        sdio_wasm_pid_unload_embedded();
        return;
    }

    if (strcmp(cmd, "COMPARE_UPLOADED_PACKAGE") == 0) {
        compare_uploaded_with_embedded();
        return;
    }

    if (strcmp(cmd, "SHOW_PACKAGE_ALIGNMENT") == 0) {
        show_package_alignment();
        return;
    }

    if (strcmp(cmd, "TEST_UPLOADED_PID_CALL") == 0) {
        test_uploaded_pid_call();
        return;
    }

    if (strcmp(cmd, "LOAD_UPLOADED_PID_RUNTIME") == 0) {
        load_uploaded_pid_as_runtime_package();
        return;
    }

    if (strcmp(cmd, "UNLOAD_UPLOADED_PID_RUNTIME") == 0) {
        unload_uploaded_pid_package();
        return;
    }

    if (strcmp(cmd, "SHOW_MPC_DEBUG") == 0) {
        publish_mpc_debug();
        return;
    }

    if (strcmp(cmd, "SET_DMPC ON") == 0) {
        sdio_runtime_context_set_dmpc_enabled(1);
        publish_event("OK SET_DMPC ON");
        return;
    }

    if (strcmp(cmd, "SET_DMPC OFF") == 0) {
        sdio_runtime_context_set_dmpc_enabled(0);
        publish_event("OK SET_DMPC OFF");
        return;
    }

    if (strncmp(cmd, "REGISTER_MODEL ", 15) == 0) {
        char name[32];
        float a = 0.0f;
        float b = 0.0f;
        float alpha = 0.0f;

        if (sscanf(cmd, "REGISTER_MODEL %31s %f %f %f", name, &a, &b, &alpha) == 4) {
            register_uploaded_model(name, a, b, alpha);
        } else {
            publish_event("ERR REGISTER_MODEL_PARSE");
        }

        return;
    }

    if (strcmp(cmd, "SHOW_UPLOADED_MODEL") == 0) {
        show_uploaded_model_status();
        return;
    }

    if (strncmp(cmd, "ACTIVATE_MODEL ", 15) == 0) {
        const char *name = cmd + 15;
        activate_uploaded_model(name);
        return;
    }

    if (strcmp(cmd, "SHOW_MODEL_DEBUG") == 0) {
        publish_model_debug();
        return;
    }

    if (strcmp(cmd, "SHOW_MODEL_REGISTRY") == 0) {
        show_model_registry();
        return;
    }

    if (strcmp(cmd, "SHOW_BINDING") == 0) {
        show_controller_model_binding();
        return;
    }

    if (strncmp(cmd, "BIND_CONTROLLER_MODEL ", 22) == 0) {
        char controller_name[32];
        char model_name[32];

        if (sscanf(cmd, "BIND_CONTROLLER_MODEL %31s %31s",
               controller_name, model_name) == 2) {
            bind_controller_model(controller_name, model_name);
        } else {
            publish_event("ERR BIND_PARSE");
        }

        return;
    }

    if (strcmp(cmd, "LIST_COMM_PROFILES") == 0) {
        publish_communication_profiles();
        return;
    }

    if (strncmp(cmd, "APPLY_COMM_PROFILE ", 19) == 0) {
        const char *profile_name = cmd + 19;
        apply_communication_profile(profile_name);
        return;
    }

    if (strcmp(cmd, "SHOW_COMM_STATUS") == 0) {
        show_communication_status();
        return;
    }

    if (strcmp(cmd, "TEST_MPC_PACKAGE_ABI") == 0) {
        test_mpc_package_abi();
        return;
    }

    if (strcmp(cmd, "SHOW_MPC_PACKAGES") == 0) {
        show_mpc_package_registry();
        return;
    }

    if (strcmp(cmd, "REGISTER_MPC_NATIVE_ABI") == 0) {
        sdio_mpc_engine_register_native_package();
        return;
    }

    if (strncmp(cmd, "SET_MPC_PACKAGE ", 16) == 0) {
        const char *name = cmd + 16;
        sdio_mpc_engine_set_active_package(name);
        return;
    }

    if (strcmp(cmd, "SHOW_ACTIVE_MPC_PACKAGE") == 0) {
        show_active_mpc_package();
        return;
    }

    if (strcmp(cmd, "SHOW_PERSIST_STATE") == 0) {
        show_persistent_state();
        return;
    }

    if (strcmp(cmd, "SAVE_RUNTIME_STATE") == 0) {
        save_runtime_state();
        return;
    }

    if (strcmp(cmd, "LOAD_RUNTIME_STATE") == 0) {
        load_runtime_state();
        return;
    }

    if (strcmp(cmd, "SAVE_FLASH_STATE") == 0) {
        save_runtime_state_flash();
        return;
    }

    if (strcmp(cmd, "SAVE_UPLOADED_PACKAGE_FLASH") == 0) {
        save_uploaded_package_flash();
        return;
    }

    if (strcmp(cmd, "LOAD_UPLOADED_PACKAGE_FLASH") == 0) {
        load_uploaded_package_flash();
        return;
    }

    if (strcmp(cmd, "LOAD_FLASH_STATE") == 0) {
        load_runtime_state_flash();
        return;
    }

    if (strcmp(cmd, "SHOW_PERF_STATS") == 0) {
        publish_perf_stats();
        return;
    }

    if (strcmp(cmd, "RESET_PERF_STATS") == 0) {
        reset_perf_stats();
        return;
    }

    if (strcmp(cmd, "SHOW_RECONFIG_STATS") == 0) {

        char buffer[128];

        snprintf(
            buffer,
            sizeof(buffer),
            "RECONFIG OP=%s LATENCY_NS=%llu",
            last_reconfig_operation,
            last_reconfig_ns
        );

        publish_event(buffer);
        return;
    }

    if (strcmp(cmd, "SHOW_COMM_PROFILE") == 0) {
        char buf[256];
        sdio_comm_profiler_format(buf, sizeof(buf));
        publish_event(buf);
        return;
    }

    if (strcmp(cmd, "RESET_COMM_PROFILE") == 0) {
        sdio_comm_profiler_reset();
        publish_event("OK RESET_COMM_PROFILE");
        return;
    }

    publish_event("ERR UNKNOWN_COMMAND");
}

static void sdio_handle_control_command(const SdioControlCommand *cmd)
{
    if (cmd == NULL) {
        return;
    }

    switch (cmd->type) {
    case SDIO_CONTROL_CMD_SET_TARGET:
        requested_target_speed = cmd->value;

        sdio_state_set_target_request(cmd->value);

        break;

    case SDIO_CONTROL_CMD_SET_ENABLE:
        control_enabled = cmd->value;

        sdio_state_set_control_enabled(cmd->value);

        if (!control_enabled) {
            duty = 0;
            open_loop_enabled = 0;
            requested_open_loop_duty = 0;
            sdio_state_set_duty(0);
        }

        break;

    case SDIO_CONTROL_CMD_SET_CONTROLLER:
        requested_controller_mode = cmd->value;

        sdio_state_set_controller_request(cmd->value);

        break;

    case SDIO_CONTROL_CMD_SET_OPEN_LOOP:
        open_loop_enabled = cmd->value ? 1 : 0;

        if (!open_loop_enabled) {
            requested_open_loop_duty = 0;
        }

        break;

    case SDIO_CONTROL_CMD_SET_DUTY:
        requested_open_loop_duty = clamp_int(cmd->value, 0, 100);
        break;

    default:
        break;
    }
}

static void sdio_control_step(void)
{
    int local_control_enabled;
    float local_filtered_speed;
    float local_target_speed;
    int local_requested_target;
    
    int local_requested_controller_mode;

    local_requested_controller_mode = sdio_state_get_controller_request();

    if (local_requested_controller_mode != controller_mode)
    {
        int previous_controller_mode = controller_mode;

        if (local_requested_controller_mode == CONTROLLER_MODE_UPLOADED_PID) {
            publish_uploaded_runtime_status("SELECT_BEFORE");
        }

        if (select_controller(local_requested_controller_mode)) {
            controller_mode = local_requested_controller_mode;

            sdio_state_set_controller_mode(controller_mode);
            sdio_state_set_controller_request(local_requested_controller_mode);

            if (local_requested_controller_mode == CONTROLLER_MODE_UPLOADED_PID) {
                publish_uploaded_runtime_status("SELECT_STATE_UPDATED");
            }
        }
        else {
            sdio_state_set_controller_mode(previous_controller_mode);
            sdio_state_set_controller_request(previous_controller_mode);
        }
    }

    sdio_state_lock();

    sdio_state_get_speed(NULL, &local_filtered_speed);
    local_requested_target = sdio_state_get_target_request();
    local_control_enabled = sdio_state_get_control_enabled();

    sdio_state_unlock();

    local_target_speed = (float)local_requested_target;
    target_speed = local_target_speed;

    if (!local_control_enabled)
    {
        duty = 0;

        sdio_state_set_active_target(local_target_speed);
        sdio_state_set_duty(0);

        return;
    }

    sdio_state_set_active_target(local_target_speed);

    if (open_loop_enabled) {
        duty = clamp_int(requested_open_loop_duty, 0, 100);
        sdio_state_set_duty(duty);
        return;
    }

    uint32_t ctrl_t0 = k_cycle_get_32();

    duty = active_controller->update(
        local_target_speed,
        local_filtered_speed
    );

    uint32_t ctrl_t1 = k_cycle_get_32();

    sdio_perf_update(
        &perf_controller,
        k_cyc_to_ns_floor64(ctrl_t1 - ctrl_t0)
    );

    duty = clamp_int(duty, 0, 100);

    sdio_state_set_duty(duty);
}

static void update_control_status(void)
{
    SdioControlStatus status = {
        .controller_mode = controller_mode,

        .pid_kp = pid_kp,
        .pid_ki = pid_ki,
        .pid_kd = pid_kd,

        .mpc_horizon = mpc_horizon,
        .control_effort_lambda_scaled =
            (int)(control_effort_lambda * 1000.0f),

        .mpc_best_cost = (int)mpc_best_cost,
        .mpc_best_predicted_speed =
            (int)mpc_best_predicted_speed,

        .mpc_last_tracking_cost =
            (int)mpc_last_tracking_cost,
        .mpc_last_effort_cost =
            (int)mpc_last_effort_cost,
        .mpc_last_neighbor_cost =
            (int)mpc_last_neighbor_cost
    };

    sdio_control_status_update(&status);
}

void sdio_control_service_step(void)
{
    uint32_t t0 = k_cycle_get_32();

    sdio_process_control_commands(sdio_handle_control_command);

    sdio_control_step();

    sdio_apply_actuator_output();

    uint32_t t1 = k_cycle_get_32();

    sdio_perf_update(
        &perf_control_thread,
        k_cyc_to_ns_floor64(t1 - t0)
    );

    update_control_status();
}

void timer_callback(rcl_timer_t * timer, int64_t last_call_time)
{
    RCLC_UNUSED(last_call_time);

    if (timer != NULL) {

        /*
         * E2.1 Sensing Service:
         * The timer callback is now only a scheduler hook.
         *
         * It provides timing and raw encoder count to the sensing service.
         * Sensing, filtering, state update, and Runtime Context synchronization
         * are owned by sdio_sensing_service_step().
         */

        uint32_t now_ms = k_uptime_get_32();
        uint32_t period_ms = now_ms - last_ms;
        last_ms = now_ms;

        int32_t count = sdio_motor_io_get_encoder_count();

        sdio_sensing_service_step(
            now_ms,
            period_ms,
            count,
            speed_filter_alpha
        );
    }
}

void main(void)
{
    printk("F3b micro-ROS real motor encoder telemetry with soft PWM duty\n");

    if (sdio_motor_io_init() != 0) {
        return;
    }

    sdio_control_set_actuator_writer(sdio_motor_io_apply_pwm);
    sdio_control_set_actuator_window_ms(PWM_WINDOW_MS);

    if (sdio_app_ros_init(
            &publisher,
            &event_publisher,
            &prediction_publisher,

            &sdio_config_subscriber,
            &sdio_config_msg,
            sdio_config_buffer,
            sizeof(sdio_config_buffer),

            &neighbor_prediction_subscriber,
            &neighbor_prediction_msg,
            neighbor_prediction_buffer,
            sizeof(neighbor_prediction_buffer),

            timer_callback,
            neighbor_prediction_callback,
            sdio_config_callback
        ) != 0) {
        return;
    }

    sdio_event_publisher_set_endpoint_checker(is_endpoint_enabled);

    sdio_communication_service_init(
        &publisher,
        &msg,
        telemetry_buffer,
        sizeof(telemetry_buffer),

        &prediction_publisher,
        &prediction_msg,
        prediction_buffer,
        sizeof(prediction_buffer),

        &ros_publish_mutex
    );

    sdio_comm_profiler_reset();

    publish_event("OK DIRECT_FLASH_BACKEND_SELECTED");

    sdio_state_init();
    
    sdio_control_init();
    sdio_control_start();
    sdio_telemetry_init();
    sdio_telemetry_queue_init();
    sdio_sensing_init();
    sdio_model_registry_init();

    int initial_neighbor_prediction[DMPC_PRED_HORIZON] = {0};

    sdio_runtime_context_init(
        dynamic_model,
        0.0f,
        0.0f,
        0,
        0,
        initial_neighbor_prediction,
        neighbor_penalty_weight,
        0
    );
    
    sdio_wasm_pid_set_embedded_image((const uint8_t *)pid_wasm, pid_wasm_len);

    /* Restore persistent runtime configuration from flash */
    //load_runtime_state_flash();

    /* Restore uploaded controller package bytes from flash */
    /*load_uploaded_package_flash();  */

    last_ms = k_uptime_get_32();

    select_controller(controller_mode);

    sdio_mpc_engine_register_native_package();
    sdio_mpc_engine_set_active_package("MPC_NATIVE_ABI");

    sdio_threads_start();

    while (1) {
        sdio_app_spin_once();
    }

    sdio_motor_io_stop();;
}
