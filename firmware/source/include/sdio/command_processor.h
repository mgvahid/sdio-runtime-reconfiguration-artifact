#ifndef SDIO_COMMAND_PROCESSOR_H
#define SDIO_COMMAND_PROCESSOR_H

int sdio_command_process_basic_debug(const char *cmd);
int sdio_command_process_runtime_inspection(const char *cmd);
int sdio_command_process_control(const char *cmd);
int sdio_command_process_model_profile_inspection(const char *cmd);

#endif