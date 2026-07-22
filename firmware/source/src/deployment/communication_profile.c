#include <zephyr.h>
#include <stdio.h>
#include <string.h>

#include <sdio/config.h>
#include <sdio/event_publisher.h>
#include <sdio/communication_profile.h>
#include <sdio/runtime_context.h>

typedef struct {
    const char *name;
    int telemetry_enabled;
    int event_enabled;
    int prediction_enabled;
    int dmpc_enabled;
} CommunicationProfileEntry;

static CommunicationProfileEntry communication_profiles[] = {
    {"COMMAND_SAFE", 0, 1, 0, 0},
    {"NORMAL", 1, 1, 0, 0},
    {"SILENT", 0, 0, 0, 0},
    {"DEBUG", 1, 1, 0, 0},
    {"DMPC", 1, 1, 1, 1}
};

static const int communication_profile_count =
    sizeof(communication_profiles) / sizeof(communication_profiles[0]);

static const char *active_communication_profile = "COMMAND_SAFE";

static CommunicationProfileEntry *find_communication_profile(const char *name)
{
    for (int i = 0; i < communication_profile_count; i++) {
        if (strcmp(communication_profiles[i].name, name) == 0) {
            return &communication_profiles[i];
        }
    }

    return NULL;
}

typedef struct {
    const char *direction;
    const char *name;
    int enabled;
    int critical;
} EndpointRegistryEntry;

static EndpointRegistryEntry endpoint_registry[] = {
    {"PUB", SDIO_TELEMETRY_TOPIC, 0, 0},
    {"PUB", SDIO_EVENT_TOPIC, 1, 0},
    {"PUB", SDIO_PREDICTION_TOPIC, 0, 0},
    {"SUB", SDIO_CONFIG_TOPIC, 1, 1},
};

static const int endpoint_registry_count =
    sizeof(endpoint_registry) / sizeof(endpoint_registry[0]);

static int find_endpoint_by_name(const char *name)
{
    for (int i = 0; i < endpoint_registry_count; i++) {
        if (strcmp(name, endpoint_registry[i].name) == 0) {
            return i;
        }
    }

    return -1;
}

int is_endpoint_enabled(const char *name)
{
    int index = find_endpoint_by_name(name);

    if (index < 0) {
        return 0;
    }

    return endpoint_registry[index].enabled;
}

void apply_communication_profile(const char *name)
{
    CommunicationProfileEntry *profile = find_communication_profile(name);

    if (profile == NULL) {
        publish_event("ERR UNKNOWN_COMM_PROFILE");
        return;
    }

    uint32_t t0 = k_cycle_get_32();

    set_endpoint_enabled_silent(SDIO_TELEMETRY_TOPIC, profile->telemetry_enabled);
    set_endpoint_enabled_silent(SDIO_PREDICTION_TOPIC, profile->prediction_enabled);
    set_endpoint_enabled_silent(SDIO_EVENT_TOPIC, profile->event_enabled);
    sdio_runtime_context_set_dmpc_enabled(profile->dmpc_enabled);

    active_communication_profile = profile->name;

    uint32_t t1 = k_cycle_get_32();

    record_reconfiguration("COMM_PROFILE", t0, t1);

    publish_event("OK APPLY_COMM_PROFILE");
}

void publish_communication_profiles(void)
{
    char buffer[256];

    snprintf(buffer, sizeof(buffer), "COMM_PROFILES");

    for (int i = 0; i < communication_profile_count; i++) {
        strncat(buffer, " ", sizeof(buffer) - strlen(buffer) - 1);
        strncat(buffer, communication_profiles[i].name,
                sizeof(buffer) - strlen(buffer) - 1);
    }

    publish_event(buffer);
}

void show_communication_status(void)
{
    char buffer[256];

    snprintf(
        buffer,
        sizeof(buffer),
        "COMM_STATUS PROFILE=%s TELEMETRY=%s EVENT=%s PREDICTION=%s DMPC=%d",
        active_communication_profile,
        is_endpoint_enabled(SDIO_TELEMETRY_TOPIC) ? "ON" : "OFF",
        is_endpoint_enabled(SDIO_EVENT_TOPIC) ? "ON" : "OFF",
        is_endpoint_enabled(SDIO_PREDICTION_TOPIC) ? "ON" : "OFF",
        sdio_runtime_context_get_dmpc_enabled()
    );

    publish_event(buffer);
}

void set_endpoint_enabled(const char *name, int enabled)
{
    int index = find_endpoint_by_name(name);

    if (index < 0) {
        publish_event("ERR UNKNOWN_ENDPOINT");
        return;
    }

    /*
     * Safety rule for now:
     * Do not disable config command channel,
     * otherwise we may lock ourselves out.
     */

    if (enabled == 0 && endpoint_registry[index].critical) {
        publish_event("ERR CANNOT_DISABLE_CRITICAL_ENDPOINT");
        return;
    }

    if (enabled) {
        endpoint_registry[index].enabled = 1;
        publish_event("OK ENABLE_ENDPOINT");
    } else {
        publish_event("OK DISABLE_ENDPOINT");
        endpoint_registry[index].enabled = 0;
    }

}

void set_endpoint_enabled_silent(const char *name, int enabled)
{
    int index = find_endpoint_by_name(name);

    if (index < 0) {
        return;
    }

    endpoint_registry[index].enabled = enabled ? 1 : 0;
}

void publish_endpoint_list(void)
{
    char buffer[128];

    snprintf(buffer, sizeof(buffer), "ENDPOINTS");

    for (int i = 0; i < endpoint_registry_count; i++) {
        char item[32];

        snprintf(
            item,
            sizeof(item),
            " %s:%s:%s",
            endpoint_registry[i].direction,
            endpoint_registry[i].name,
            endpoint_registry[i].enabled ? "ON" : "OFF"
        );

        strncat(buffer, item, sizeof(buffer) - strlen(buffer) - 1);
    }

    publish_event(buffer);
}

void publish_endpoint_status(const char *name)
{
    int index = find_endpoint_by_name(name);

    if (index < 0) {
        publish_event("ERR UNKNOWN_ENDPOINT");
        return;
    }

    char buffer[128];

    snprintf(
        buffer,
        sizeof(buffer),
        "ENDPOINT %s DIR=%s STATE=%s CRITICAL=%s",
        endpoint_registry[index].name,
        endpoint_registry[index].direction,
        endpoint_registry[index].enabled ? "ON" : "OFF",
        endpoint_registry[index].critical ? "YES" : "NO"
    );

    publish_event(buffer);
}

const char *sdio_get_active_communication_profile(void)
{
    return active_communication_profile;
}
