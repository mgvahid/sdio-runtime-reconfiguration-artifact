#ifndef SDIO_RUNTIME_INSPECTION_H
#define SDIO_RUNTIME_INSPECTION_H

void publish_bindings(void);
void publish_model_list(void);
void publish_controller_list(void);
void publish_runtime_status(void);

void publish_model_debug(void);
void show_model_registry(void);
void show_controller_model_binding(void);
void publish_communication_profiles(void);
void show_communication_status(void);
void show_mpc_package_registry(void);
void show_active_mpc_package(void);

#endif
