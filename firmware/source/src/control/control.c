#include <stdio.h>
#include <kernel.h>
#include <stdint.h>

#include <sdio/control.h>
#include <sdio/state.h>

K_MSGQ_DEFINE(
    sdio_control_cmd_queue,
    sizeof(SdioControlCommand),
    8,
    4
);

uint32_t control_cmd_sent_count = 0;
uint32_t control_cmd_handled_count = 0;
uint32_t control_cmd_drop_count = 0;

static SdioActuatorWriteFn actuator_write_fn = 0;
static int actuator_window_ms = 20;

void sdio_send_control_command(SdioControlCommandType type, int value)
{
    SdioControlCommand cmd = {
        .type = type,
        .value = value
    };

    int ret = k_msgq_put(&sdio_control_cmd_queue, &cmd, K_NO_WAIT);

    if (ret != 0) {
        control_cmd_drop_count++;
    } else {
        control_cmd_sent_count++;
    }
}

void sdio_process_control_commands(SdioControlCommandHandler handler)
{
    SdioControlCommand cmd;

    while (k_msgq_get(&sdio_control_cmd_queue, &cmd, K_NO_WAIT) == 0) {
        if (handler != 0) {
            handler(&cmd);
        }

        control_cmd_handled_count++;
    }
}

void sdio_control_init(void)
{
    /* C4 Step 6: control module owns queue storage */
}

void sdio_control_start(void)
{
    /* C4 Step 6: placeholder for future control thread startup */
}

void sdio_get_control_queue_status(char *buf, size_t buf_size)
{
    if (buf == 0 || buf_size == 0) {
        return;
    }

    snprintf(
        buf,
        buf_size,
        "CONTROL_QUEUE SENT=%u HANDLED=%u DROPPED=%u",
        control_cmd_sent_count,
        control_cmd_handled_count,
        control_cmd_drop_count
    );
}

void sdio_reset_control_queue_stats(void)
{
    control_cmd_sent_count = 0;
    control_cmd_handled_count = 0;
    control_cmd_drop_count = 0;
}

void sdio_control_set_actuator_writer(SdioActuatorWriteFn writer)
{
    actuator_write_fn = writer;
}

void sdio_apply_actuator_output(void)
{
    int local_control_enabled;
    int local_duty;

    local_control_enabled = sdio_state_get_control_enabled();
    local_duty = sdio_state_get_duty();

    if (!local_control_enabled) {
        if (actuator_write_fn != 0) {
            actuator_write_fn(0, actuator_window_ms);
        }
        return;
    }

    if (local_duty < 0) {
        local_duty = 0;
    }
    if (local_duty > 100) {
        local_duty = 100;
    }

    if (actuator_write_fn != 0) {
        actuator_write_fn(local_duty, actuator_window_ms);
    }
}

void sdio_control_set_actuator_window_ms(int window_ms)
{
    if (window_ms > 0) {
        actuator_window_ms = window_ms;
    }
}