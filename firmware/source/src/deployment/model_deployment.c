#include <stdio.h>
#include <string.h>

#include <sdio/model_deployment.h>
#include <sdio/model_registry.h>
#include <sdio/event_publisher.h>

static DynamicPlantModel uploaded_model = {
    .a = 0.0f,
    .b = 0.0f
};

static float uploaded_model_filter_alpha = 0.0f;
static int uploaded_model_available = 0;
static char uploaded_model_name[32] = "NONE";

void register_uploaded_model(
    const char *name,
    float a,
    float b,
    float filter_alpha)
{
    RuntimeModelEntry *entry =
        sdio_model_registry_add_or_replace(
            name,
            a,
            b,
            filter_alpha
        );

    if (entry == NULL) {
        publish_event("ERR MODEL_REGISTRY_FULL");
        return;
    }

    snprintf(uploaded_model_name, sizeof(uploaded_model_name), "%s", name);

    uploaded_model = entry->model;
    uploaded_model_filter_alpha = filter_alpha;
    uploaded_model_available = 1;

    publish_event("OK REGISTER_UPLOADED_MODEL");
}

void show_uploaded_model_status(void)
{
    char buffer[256];

    snprintf(
        buffer,
        sizeof(buffer),
        "UPLOADED_MODEL AVAILABLE=%d NAME=%s A=%d B=%d ALPHA=%d",
        uploaded_model_available,
        uploaded_model_name,
        (int)(uploaded_model.a * 1000000.0f),
        (int)(uploaded_model.b * 1000000.0f),
        (int)(uploaded_model_filter_alpha * 1000.0f)
    );

    publish_event(buffer);
}