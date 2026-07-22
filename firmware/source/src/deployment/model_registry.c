#include <stdio.h>
#include <string.h>

#include <sdio/model_registry.h>
#include <sdio/event_publisher.h>

static RuntimeModelEntry runtime_model_registry[MAX_RUNTIME_MODELS];
static int runtime_model_count = 0;

void sdio_model_registry_init(void)
{
    memset(runtime_model_registry, 0, sizeof(runtime_model_registry));
    runtime_model_count = 0;
}

RuntimeModelEntry *sdio_model_registry_find(const char *name)
{
    if (name == NULL) {
        return NULL;
    }

    for (int i = 0; i < runtime_model_count; i++) {
        if (runtime_model_registry[i].available &&
            strcmp(runtime_model_registry[i].name, name) == 0) {
            return &runtime_model_registry[i];
        }
    }

    return NULL;
}

RuntimeModelEntry *sdio_model_registry_add_or_replace(
    const char *name,
    float a,
    float b,
    float filter_alpha
)
{
    RuntimeModelEntry *existing = sdio_model_registry_find(name);

    if (existing != NULL) {
        existing->model.a = a;
        existing->model.b = b;
        existing->filter_alpha = filter_alpha;
        existing->available = 1;
        return existing;
    }

    if (runtime_model_count >= MAX_RUNTIME_MODELS) {
        return NULL;
    }

    RuntimeModelEntry *entry = &runtime_model_registry[runtime_model_count];

    snprintf(entry->name, sizeof(entry->name), "%s", name);
    entry->model.a = a;
    entry->model.b = b;
    entry->filter_alpha = filter_alpha;
    entry->available = 1;

    runtime_model_count++;

    return entry;
}

int sdio_model_registry_count(void)
{
    return runtime_model_count;
}

RuntimeModelEntry *sdio_model_registry_get(int index)
{
    if (index < 0 || index >= runtime_model_count) {
        return NULL;
    }

    return &runtime_model_registry[index];
}

void show_model_registry(void)
{
    char buffer[256];

    snprintf(
        buffer,
        sizeof(buffer),
        "MODEL_REGISTRY COUNT=%d",
        runtime_model_count
    );

    publish_event(buffer);

    for (int i = 0; i < runtime_model_count; i++) {
        RuntimeModelEntry *entry = &runtime_model_registry[i];

        snprintf(
            buffer,
            sizeof(buffer),
            "MODEL[%d] NAME=%s A=%d B=%d ALPHA=%d",
            i,
            entry->name,
            (int)(entry->model.a * 1000000.0f),
            (int)(entry->model.b * 1000000.0f),
            (int)(entry->filter_alpha * 1000.0f)
        );

        publish_event(buffer);
    }
}