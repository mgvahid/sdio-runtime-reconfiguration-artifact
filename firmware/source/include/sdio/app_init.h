#ifndef SDIO_APP_INIT_H
#define SDIO_APP_INIT_H

#include <stddef.h>

#include <rcl/rcl.h>
#include <rclc/rclc.h>
#include <rclc/executor.h>
#include <std_msgs/msg/string.h>

typedef void (*SdioSubscriptionCallback)(const void *msgin);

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
);

void sdio_app_spin_once(void);

#endif
