#include <zephyr.h>

#include <sdio/communication_thread.h>

void sdio_communication_thread_fn(void *p1, void *p2, void *p3)
{
    ARG_UNUSED(p1);
    ARG_UNUSED(p2);
    ARG_UNUSED(p3);

    while (1)
    {
        sdio_communication_service_step();
        k_sleep(K_MSEC(50));
    }
}