#ifndef SDIO_MODEL_DEPLOYMENT_H
#define SDIO_MODEL_DEPLOYMENT_H

void register_uploaded_model(
    const char *name,
    float a,
    float b,
    float filter_alpha
);

void show_uploaded_model_status(void);

#endif