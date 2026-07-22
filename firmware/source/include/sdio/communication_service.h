#ifndef SDIO_COMMUNICATION_SERVICE_H
#define SDIO_COMMUNICATION_SERVICE_H

#include <rcl/rcl.h>
#include <std_msgs/msg/string.h>
#include <zephyr.h>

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
);

void sdio_communication_service_step(void);

#endif