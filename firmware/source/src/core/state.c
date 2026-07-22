#include <kernel.h>
#include <stdio.h>

#include <sdio/state.h>

SdioSharedState sdio_state = {
    .measured_speed = 0.0f,
    .filtered_speed = 0.0f,
    .target_speed = 0.0f,
    .requested_target_speed = 0,
    .duty = 0,
    .control_enabled = 0,
    .controller_mode = 0,
    .requested_controller_mode = 0
};

K_MUTEX_DEFINE(sdio_state_mutex);

void sdio_state_lock(void)
{
    k_mutex_lock(&sdio_state_mutex, K_FOREVER);
}

void sdio_state_unlock(void)
{
    k_mutex_unlock(&sdio_state_mutex);
}

void sdio_state_get_snapshot(SdioSharedState *snapshot)
{
    if (snapshot == 0) {
        return;
    }

    sdio_state_lock();
    *snapshot = sdio_state;
    sdio_state_unlock();
}

void sdio_state_set_speed(float measured_speed, float filtered_speed)
{
    sdio_state_lock();
    sdio_state.measured_speed = measured_speed;
    sdio_state.filtered_speed = filtered_speed;
    sdio_state_unlock();
}

void sdio_state_get_speed(float *measured_speed, float *filtered_speed)
{
    sdio_state_lock();

    if (measured_speed != 0) {
        *measured_speed = sdio_state.measured_speed;
    }

    if (filtered_speed != 0) {
        *filtered_speed = sdio_state.filtered_speed;
    }

    sdio_state_unlock();
}

void sdio_state_set_target_request(int requested_target_speed)
{
    sdio_state_lock();
    sdio_state.requested_target_speed = requested_target_speed;
    sdio_state_unlock();
}

int sdio_state_get_target_request(void)
{
    int value;

    sdio_state_lock();
    value = sdio_state.requested_target_speed;
    sdio_state_unlock();

    return value;
}

void sdio_state_set_active_target(float target_speed)
{
    sdio_state_lock();
    sdio_state.target_speed = target_speed;
    sdio_state_unlock();
}

float sdio_state_get_active_target(void)
{
    float value;

    sdio_state_lock();
    value = sdio_state.target_speed;
    sdio_state_unlock();

    return value;
}

void sdio_state_set_duty(int duty)
{
    sdio_state_lock();
    sdio_state.duty = duty;
    sdio_state_unlock();
}

int sdio_state_get_duty(void)
{
    int value;

    sdio_state_lock();
    value = sdio_state.duty;
    sdio_state_unlock();

    return value;
}

void sdio_state_set_control_enabled(int enabled)
{
    sdio_state_lock();
    sdio_state.control_enabled = enabled;
    sdio_state_unlock();
}

int sdio_state_get_control_enabled(void)
{
    int value;

    sdio_state_lock();
    value = sdio_state.control_enabled;
    sdio_state_unlock();

    return value;
}

void sdio_state_set_controller_request(int requested_controller_mode)
{
    sdio_state_lock();
    sdio_state.requested_controller_mode = requested_controller_mode;
    sdio_state_unlock();
}

int sdio_state_get_controller_request(void)
{
    int value;

    sdio_state_lock();
    value = sdio_state.requested_controller_mode;
    sdio_state_unlock();

    return value;
}

void sdio_state_set_controller_mode(int controller_mode)
{
    sdio_state_lock();
    sdio_state.controller_mode = controller_mode;
    sdio_state_unlock();
}

int sdio_state_get_controller_mode(void)
{
    int value;

    sdio_state_lock();
    value = sdio_state.controller_mode;
    sdio_state_unlock();

    return value;
}

void sdio_state_init(void)
{
}

void sdio_state_format_debug(char *buf, unsigned int buf_size)
{
    SdioSharedState snapshot;

    if (buf == 0 || buf_size == 0) {
        return;
    }

    if (k_mutex_lock(&sdio_state_mutex, K_NO_WAIT) != 0) {
        snprintf(
            buf,
            buf_size,
            "STATE_DEBUG BUSY"
        );
        return;
    }

    snapshot = sdio_state;
    sdio_state_unlock();

    snprintf(
        buf,
        buf_size,
        "STATE_DEBUG MS=%d FS=%d TARGET=%d REQ_TARGET=%d DUTY=%d CONTROL=%d CTRL=%d REQ_CTRL=%d",
        (int)snapshot.measured_speed,
        (int)snapshot.filtered_speed,
        (int)snapshot.target_speed,
        snapshot.requested_target_speed,
        snapshot.duty,
        snapshot.control_enabled,
        snapshot.controller_mode,
        snapshot.requested_controller_mode
    );
}
