#ifndef SDIO_STATE_H
#define SDIO_STATE_H

typedef struct
{
    float measured_speed;
    float filtered_speed;

    float target_speed;
    int requested_target_speed;

    int duty;
    int control_enabled;

    int controller_mode;
    int requested_controller_mode;
} SdioSharedState;

extern SdioSharedState sdio_state;

void sdio_state_init(void);
void sdio_state_lock(void);
void sdio_state_unlock(void);

void sdio_state_set_speed(float measured_speed, float filtered_speed);
void sdio_state_get_speed(float *measured_speed, float *filtered_speed);

void sdio_state_set_target_request(int requested_target_speed);
int sdio_state_get_target_request(void);

void sdio_state_set_active_target(float target_speed);
float sdio_state_get_active_target(void);

void sdio_state_set_duty(int duty);
int sdio_state_get_duty(void);

void sdio_state_set_control_enabled(int enabled);
int sdio_state_get_control_enabled(void);

void sdio_state_set_controller_request(int requested_controller_mode);
int sdio_state_get_controller_request(void);

void sdio_state_set_controller_mode(int controller_mode);
int sdio_state_get_controller_mode(void);

void sdio_state_get_snapshot(SdioSharedState *snapshot);

void sdio_state_format_debug(char *buf, unsigned int buf_size);

#endif