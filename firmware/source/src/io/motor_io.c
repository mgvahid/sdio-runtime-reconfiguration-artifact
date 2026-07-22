#include <zephyr.h>
#include <drivers/gpio.h>
#include <sdio/motor_io.h>

#define ENC1_NODE DT_ALIAS(sw0)
#define MOTOR_A_1A_NODE DT_ALIAS(motor_a_1a)
#define MOTOR_A_1B_NODE DT_ALIAS(motor_a_1b)

static const struct gpio_dt_spec enc1 =
    GPIO_DT_SPEC_GET(ENC1_NODE, gpios);

static const struct gpio_dt_spec motor_a_1a =
    GPIO_DT_SPEC_GET(MOTOR_A_1A_NODE, gpios);

static const struct gpio_dt_spec motor_a_1b =
    GPIO_DT_SPEC_GET(MOTOR_A_1B_NODE, gpios);

static struct gpio_callback enc1_cb;
static volatile int32_t enc_count = 0;

static int clamp_local(int v, int min_v, int max_v)
{
    if (v < min_v) return min_v;
    if (v > max_v) return max_v;
    return v;
}

static void enc1_callback(const struct device *dev,
                          struct gpio_callback *cb,
                          uint32_t pins)
{
    ARG_UNUSED(dev);
    ARG_UNUSED(cb);
    ARG_UNUSED(pins);

    enc_count++;
}

static void motor_forward_on(void)
{
    gpio_pin_set(motor_a_1a.port, motor_a_1a.pin, 1);
    gpio_pin_set(motor_a_1b.port, motor_a_1b.pin, 0);
}

void sdio_motor_io_stop(void)
{
    gpio_pin_set(motor_a_1a.port, motor_a_1a.pin, 0);
    gpio_pin_set(motor_a_1b.port, motor_a_1b.pin, 0);
}

void sdio_motor_io_apply_pwm(int duty_percent, int window_ms)
{
    duty_percent = clamp_local(duty_percent, 0, 100);

    int on_ms = (window_ms * duty_percent) / 100;
    int off_ms = window_ms - on_ms;

    if (on_ms > 0) {
        motor_forward_on();
        k_sleep(K_MSEC(on_ms));
    }

    if (off_ms > 0) {
        sdio_motor_io_stop();
        k_sleep(K_MSEC(off_ms));
    }
}

int32_t sdio_motor_io_get_encoder_count(void)
{
    return enc_count;
}

int sdio_motor_io_init(void)
{
    if (!device_is_ready(enc1.port) ||
        !device_is_ready(motor_a_1a.port) ||
        !device_is_ready(motor_a_1b.port)) {
        printk("GPIO device not ready\n");
        return -1;
    }

    gpio_pin_configure(enc1.port, enc1.pin, GPIO_INPUT);
    gpio_pin_configure(motor_a_1a.port, motor_a_1a.pin, GPIO_OUTPUT_INACTIVE);
    gpio_pin_configure(motor_a_1b.port, motor_a_1b.pin, GPIO_OUTPUT_INACTIVE);

    gpio_pin_interrupt_configure(enc1.port, enc1.pin, GPIO_INT_EDGE_RISING);

    gpio_init_callback(&enc1_cb, enc1_callback, BIT(enc1.pin));
    gpio_add_callback(enc1.port, &enc1_cb);

    sdio_motor_io_stop();

    return 0;
}