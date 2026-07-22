#ifndef SDIO_MODEL_REGISTRY_H
#define SDIO_MODEL_REGISTRY_H

#include <stdint.h>
#include <sdio/plant_model.h>

#define MAX_RUNTIME_MODELS 4

typedef struct
{
    char name[32];
    DynamicPlantModel model;
    float filter_alpha;
    int available;
} RuntimeModelEntry;

void sdio_model_registry_init(void);

RuntimeModelEntry *sdio_model_registry_find(const char *name);

RuntimeModelEntry *sdio_model_registry_add_or_replace(
    const char *name,
    float a,
    float b,
    float filter_alpha
);

int sdio_model_registry_count(void);

RuntimeModelEntry *sdio_model_registry_get(int index);

void show_model_registry(void);

#endif