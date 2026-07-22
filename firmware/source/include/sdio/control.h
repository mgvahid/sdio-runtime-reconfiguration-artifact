#ifndef SDIO_CONTROL_H
#define SDIO_CONTROL_H

#include <kernel.h>
#include <stdint.h>

extern struct k_msgq sdio_control_cmd_queue;

extern uint32_t control_cmd_sent_count;
extern uint32_t control_cmd_handled_count;
extern uint32_t control_cmd_drop_count;

/* ------------------------------------------------------ */
/*  Types and definitions                                 */
/* ------------------------------------------------------ */

typedef enum
{
    SDIO_CONTROL_CMD_NONE = 0,
    SDIO_CONTROL_CMD_SET_TARGET,
    SDIO_CONTROL_CMD_SET_CONTROLLER,
    SDIO_CONTROL_CMD_SET_ENABLE,
    SDIO_CONTROL_CMD_SET_OPEN_LOOP,
    SDIO_CONTROL_CMD_SET_DUTY
} SdioControlCommandType;

typedef struct
{
    SdioControlCommandType type;
    int value;
} SdioControlCommand;

//  Callback type 

typedef void (*SdioControlCommandHandler)(const SdioControlCommand *cmd);
typedef void (*SdioActuatorWriteFn)(int duty_percent, int window_ms);

// Function declarations

void sdio_control_init(void);
void sdio_control_start(void);
void sdio_send_control_command(SdioControlCommandType type, int value);
void sdio_process_control_commands(SdioControlCommandHandler handler);
void sdio_get_control_queue_status(char *buf, size_t buf_size);
void sdio_reset_control_queue_stats(void);
void sdio_apply_actuator_output(void);
void sdio_control_set_actuator_writer(SdioActuatorWriteFn writer);
void sdio_control_set_actuator_window_ms(int window_ms);
void sdio_control_service_step(void);

#endif