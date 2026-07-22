#include <stdio.h>
#include <string.h>

#include <rcl/rcl.h>
#include <std_msgs/msg/string.h>

#include <sdio/config.h>
#include <sdio/event_publisher.h>

#define SDIO_EVENT_BUFFER_SIZE 1024

static rcl_publisher_t *event_pub = NULL;
static std_msgs__msg__String event_msg;
static char event_buffer[SDIO_EVENT_BUFFER_SIZE];

static SdioEndpointEnabledFn endpoint_enabled_fn = NULL;

void sdio_event_publisher_init(void *publisher)
{
    event_pub = (rcl_publisher_t *)publisher;

    event_msg.data.data = event_buffer;
    event_msg.data.size = 0;
    event_msg.data.capacity = sizeof(event_buffer);
}

void sdio_event_publisher_set_endpoint_checker(SdioEndpointEnabledFn checker)
{
    endpoint_enabled_fn = checker;
}

void publish_event(const char *text)
{
    if (event_pub == NULL || text == NULL) {
        return;
    }

    if (endpoint_enabled_fn != NULL &&
        !endpoint_enabled_fn(SDIO_EVENT_TOPIC)) {
        return;
    }

    snprintf(event_buffer, sizeof(event_buffer), "%s", text);

    event_msg.data.data = event_buffer;
    event_msg.data.size = strlen(event_buffer);
    event_msg.data.capacity = sizeof(event_buffer);

    rcl_publish(event_pub, &event_msg, NULL);
}