#ifndef SDIO_MODEL_BINDING_H
#define SDIO_MODEL_BINDING_H

void bind_controller_model(
    const char *controller_name,
    const char *model_name
);

void show_controller_model_binding(void);

const char *sdio_model_binding_get_bound_model(void);
int sdio_model_binding_is_active(void);

#endif