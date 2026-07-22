#include <string.h>

#include <rcl/rcl.h>
#include <std_msgs/msg/string.h>
#include <zephyr.h>

#include <sdio/communication_service.h>
#include <sdio/runtime_context.h>
#include <sdio/telemetry.h>
#include <sdio/config.h>
#include <sdio/control_status.h>
#include <sdio/telemetry_queue.h>
#include <sdio/communication_profiler.h>

#define COMM_RCSOFTCHECK(fn) \
    do { \
        rcl_ret_t temp_rc = fn; \
        (void)temp_rc; \
    } while (0)

static rcl_publisher_t *svc_prediction_publisher = NULL;
static std_msgs__msg__String *svc_prediction_msg = NULL;
static char *svc_prediction_buffer = NULL;
static size_t svc_prediction_buffer_size = 0;
static struct k_mutex *svc_ros_publish_mutex = NULL;

static rcl_publisher_t *svc_telemetry_publisher = NULL;
static std_msgs__msg__String *svc_telemetry_msg = NULL;
static char *svc_telemetry_buffer = NULL;
static size_t svc_telemetry_buffer_size = 0;

void sdio_communication_service_init(
    rcl_publisher_t *telemetry_publisher,
    std_msgs__msg__String *telemetry_msg,
    char *telemetry_buffer,
    size_t telemetry_buffer_size,

    rcl_publisher_t *prediction_publisher,
    std_msgs__msg__String *prediction_msg,
    char *prediction_buffer,
    size_t prediction_buffer_size,

    struct k_mutex *ros_publish_mutex
)
{
    svc_telemetry_publisher = telemetry_publisher;
    svc_telemetry_msg = telemetry_msg;
    svc_telemetry_buffer = telemetry_buffer;
    svc_telemetry_buffer_size = telemetry_buffer_size;

    svc_prediction_publisher = prediction_publisher;
    svc_prediction_msg = prediction_msg;
    svc_prediction_buffer = prediction_buffer;
    svc_prediction_buffer_size = prediction_buffer_size;

    svc_ros_publish_mutex = ros_publish_mutex;
}

static void sdio_communication_service_publish_telemetry(void)
{
    if (svc_telemetry_publisher == NULL ||
        svc_telemetry_msg == NULL ||
        svc_telemetry_buffer == NULL ||
        svc_ros_publish_mutex == NULL) {
        return;
    }

    if (!is_endpoint_enabled(SDIO_TELEMETRY_TOPIC)) {
        return;
    }

    SdioTelemetrySample sample;

    if (sdio_telemetry_queue_pop(&sample) != 0) {
        return;
    }

    sdio_format_telemetry_sample_csv(
        svc_telemetry_buffer,
        svc_telemetry_buffer_size,
        &sample
    );

    svc_telemetry_msg->data.data = svc_telemetry_buffer;
    svc_telemetry_msg->data.size = strlen(svc_telemetry_buffer);
    svc_telemetry_msg->data.capacity = svc_telemetry_buffer_size;

    uint32_t lock_t0 = k_cycle_get_32();
    if (k_mutex_lock(svc_ros_publish_mutex, K_NO_WAIT) != 0) {
        return;
    }
    uint32_t mutex_wait_us =
        k_cyc_to_us_floor32(k_cycle_get_32() - lock_t0);

    uint32_t pub_t0 = k_cycle_get_32();

    rcl_ret_t rc = rcl_publish(
        svc_telemetry_publisher,
        svc_telemetry_msg,
        NULL
    );

    uint32_t publish_us =
        k_cyc_to_us_floor32(k_cycle_get_32() - pub_t0);

    sdio_comm_profiler_record_telemetry_publish(
        rc,
        mutex_wait_us,
        publish_us
    );

    k_mutex_unlock(svc_ros_publish_mutex);
}

void sdio_communication_service_step(void)
{
    sdio_comm_profiler_record_service_call();
    
    if (svc_prediction_publisher == NULL ||
        svc_prediction_msg == NULL ||
        svc_prediction_buffer == NULL ||
        svc_ros_publish_mutex == NULL) {
        return;
    }    

    SdioRuntimeContext *ctx = sdio_runtime_context_get();

    /* Telemetry temporarily disabled until prediction path is stable. */
    sdio_communication_service_publish_telemetry(); 

    if (!is_endpoint_enabled(SDIO_PREDICTION_TOPIC)) {
        return;
    }

    int comm_prediction[DMPC_PRED_HORIZON] = {0};

    float pred_speed = ctx->filtered_speed;

    for (int i = 0; i < DMPC_PRED_HORIZON; i++) {
        pred_speed =
            ctx->dynamic_model.a * pred_speed +
            ctx->dynamic_model.b * (float)ctx->duty;

        comm_prediction[i] = (int)pred_speed;
    }

    sdio_format_prediction_msg(
        svc_prediction_buffer,
        svc_prediction_buffer_size,
        SDIO_NODE_ID,
        comm_prediction[0],
        comm_prediction[1],
        comm_prediction[2],
        comm_prediction[3],
        ctx->duty,
        ctx->target_speed
    );

    svc_prediction_msg->data.data = svc_prediction_buffer;
    svc_prediction_msg->data.size = strlen(svc_prediction_buffer);
    svc_prediction_msg->data.capacity = svc_prediction_buffer_size;

    if (k_mutex_lock(svc_ros_publish_mutex, K_NO_WAIT) != 0) {
        return;
    }
    COMM_RCSOFTCHECK(rcl_publish(
        svc_prediction_publisher,
        svc_prediction_msg,
        NULL
    ));
    k_mutex_unlock(svc_ros_publish_mutex);
}
