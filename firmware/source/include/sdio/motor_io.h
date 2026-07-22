#ifndef SDIO_MOTOR_IO_H
#define SDIO_MOTOR_IO_H

#include <stdint.h>

int sdio_motor_io_init(void);
int32_t sdio_motor_io_get_encoder_count(void);
void sdio_motor_io_apply_pwm(int duty_percent, int window_ms);
void sdio_motor_io_stop(void);

#endif