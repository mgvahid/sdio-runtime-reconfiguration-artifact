#include <zephyr.h>
#include <unistd.h>

#include <rcl/rcl.h>
#include <rcl/error_handling.h>
#include <std_msgs/msg/string.h>

#include <rclc/rclc.h>
#include <rclc/executor.h>

#include <rmw_microros/rmw_microros.h>
#include <microros_transports.h>

#include <sdio/config.h>
#include <sdio/event_publisher.h>
#include <sdio/app_init.h>

#define APP_RCCHECK(fn)                                      \
    do {                                                     \
        rcl_ret_t temp_rc = fn;                              \
        if (temp_rc != RCL_RET_OK) {                         \
            printk("APP init failed line %d: %d\n",          \
                   __LINE__, (int)temp_rc);                  \
            return -1;                                       \
        }                                                    \
    } while (0)

static rcl_allocator_t app_allocator;
static rclc_support_t app_support;
static rcl_node_t app_node;
static rcl_timer_t app_timer;
static rclc_executor_t app_executor;

int sdio_app_ros_init(
    rcl_publisher_t *telemetry_publisher,
    rcl_publisher_t *event_publisher,
    rcl_publisher_t *prediction_publisher,

    rcl_subscription_t *config_subscriber,
    std_msgs__msg__String *config_msg,
    char *config_buffer,
    size_t config_buffer_capacity,

    rcl_subscription_t *neighbor_prediction_subscriber,
    std_msgs__msg__String *neighbor_prediction_msg,
    char *neighbor_prediction_buffer,
    size_t neighbor_prediction_buffer_capacity,

    rcl_timer_callback_t timer_callback,
    SdioSubscriptionCallback neighbor_prediction_callback,
    SdioSubscriptionCallback config_callback
)
{
    rmw_uros_set_custom_transport(
        MICRO_ROS_FRAMING_REQUIRED,
        (void *) &default_params,
        zephyr_transport_open,
        zephyr_transport_close,
        zephyr_transport_write,
        zephyr_transport_read
    );

    app_allocator = rcl_get_default_allocator();

    rcl_init_options_t init_options = rcl_get_zero_initialized_init_options();

    APP_RCCHECK(rcl_init_options_init(
        &init_options,
        app_allocator
    ));

    rmw_init_options_t *rmw_options =
        rcl_init_options_get_rmw_init_options(&init_options);

    APP_RCCHECK(rmw_uros_options_set_client_key(
        SDIO_CLIENT_KEY,
        rmw_options
    ));

    APP_RCCHECK(rclc_support_init_with_options(
        &app_support,
        0,
        NULL,
        &init_options,
        &app_allocator
    ));

    APP_RCCHECK(rclc_node_init_default(
        &app_node,
        SDIO_NODE_NAME,
        "",
        &app_support
    ));

    rcl_publisher_options_t telemetry_pub_options =
        rcl_publisher_get_default_options();

    telemetry_pub_options.qos.reliability =
        RMW_QOS_POLICY_RELIABILITY_BEST_EFFORT;

    telemetry_pub_options.qos.history =
        RMW_QOS_POLICY_HISTORY_KEEP_LAST;

    telemetry_pub_options.qos.depth = 1;

    APP_RCCHECK(
        rcl_publisher_init(
            telemetry_publisher,
            &app_node,
            ROSIDL_GET_MSG_TYPE_SUPPORT(std_msgs, msg, String),
            SDIO_TELEMETRY_TOPIC,
            &telemetry_pub_options
        )
    );

    APP_RCCHECK(rclc_publisher_init_best_effort(
        event_publisher,
        &app_node,
        ROSIDL_GET_MSG_TYPE_SUPPORT(std_msgs, msg, String),
        SDIO_EVENT_TOPIC
    ));

    sdio_event_publisher_init(event_publisher);

    APP_RCCHECK(rclc_publisher_init_best_effort(
        prediction_publisher,
        &app_node,
        ROSIDL_GET_MSG_TYPE_SUPPORT(std_msgs, msg, String),
        SDIO_PREDICTION_TOPIC
    ));

    APP_RCCHECK(rclc_subscription_init_default(
        config_subscriber,
        &app_node,
        ROSIDL_GET_MSG_TYPE_SUPPORT(std_msgs, msg, String),
        SDIO_CONFIG_TOPIC
    ));

    config_msg->data.data = config_buffer;
    config_msg->data.size = 0;
    config_msg->data.capacity = config_buffer_capacity;

    neighbor_prediction_msg->data.data = neighbor_prediction_buffer;
    neighbor_prediction_msg->data.size = 0;
    neighbor_prediction_msg->data.capacity = neighbor_prediction_buffer_capacity;

    APP_RCCHECK(rclc_subscription_init_best_effort(
        neighbor_prediction_subscriber,
        &app_node,
        ROSIDL_GET_MSG_TYPE_SUPPORT(std_msgs, msg, String),
        SDIO_NEIGHBOR_PREDICTION_TOPIC
    ));

    APP_RCCHECK(rclc_timer_init_default(
        &app_timer,
        &app_support,
        RCL_MS_TO_NS(SDIO_PWM_WINDOW_MS),
        timer_callback
    ));

    APP_RCCHECK(rclc_executor_init(
        &app_executor,
        &app_support.context,
        3,
        &app_allocator
    ));

    APP_RCCHECK(rclc_executor_add_timer(
        &app_executor,
        &app_timer
    ));

    APP_RCCHECK(rclc_executor_add_subscription(
        &app_executor,
        neighbor_prediction_subscriber,
        neighbor_prediction_msg,
        neighbor_prediction_callback,
        ON_NEW_DATA
    ));

    APP_RCCHECK(rclc_executor_add_subscription(
        &app_executor,
        config_subscriber,
        config_msg,
        config_callback,
        ON_NEW_DATA
    ));

    return 0;
}

void sdio_app_spin_once(void)
{
    rclc_executor_spin_some(&app_executor, RCL_MS_TO_NS(100));
    usleep(10000);
}
