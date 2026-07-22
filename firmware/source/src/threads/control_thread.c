#include <zephyr.h>

#include <sdio/config.h>
#include <sdio/control.h>
#include <sdio/control_thread.h>

void sdio_control_thread_fn(void *p1, void *p2, void *p3)
{
    ARG_UNUSED(p1);
    ARG_UNUSED(p2);
    ARG_UNUSED(p3);

    while (1) {
        sdio_control_service_step();
        k_sleep(K_MSEC(PWM_WINDOW_MS));
    }
}
