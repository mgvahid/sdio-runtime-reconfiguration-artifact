#ifndef SDIO_EVENT_PUBLISHER_H
#define SDIO_EVENT_PUBLISHER_H

typedef int (*SdioEndpointEnabledFn)(const char *topic);

void sdio_event_publisher_init(void *publisher);
void sdio_event_publisher_set_endpoint_checker(SdioEndpointEnabledFn checker);
void publish_event(const char *text);

#endif