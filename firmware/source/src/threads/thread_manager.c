#include <zephyr.h>

#include <sdio/config.h>
#include <sdio/control.h>
#include <sdio/control_thread.h>
#include <sdio/communication_thread.h>
#include <sdio/thread_manager.h>

K_THREAD_STACK_DEFINE(control_thread_stack, CONTROL_THREAD_STACK_SIZE);
static struct k_thread control_thread_data;
static k_tid_t control_thread_id;

K_THREAD_STACK_DEFINE(comm_thread_stack, COMM_THREAD_STACK_SIZE);
static struct k_thread comm_thread_data;
static k_tid_t comm_thread_id;

void sdio_threads_start(void)
{
    control_thread_id = k_thread_create(
        &control_thread_data,
        control_thread_stack,
        K_THREAD_STACK_SIZEOF(control_thread_stack),
        sdio_control_thread_fn,
        NULL,
        NULL,
        NULL,
        CONTROL_THREAD_PRIORITY,
        0,
        K_NO_WAIT
    );

    k_thread_name_set(control_thread_id, "control_thread");

    comm_thread_id = k_thread_create(
        &comm_thread_data,
        comm_thread_stack,
        K_THREAD_STACK_SIZEOF(comm_thread_stack),
        sdio_communication_thread_fn,
        NULL,
        NULL,
        NULL,
        COMM_THREAD_PRIORITY,
        0,
        K_NO_WAIT
    );

    k_thread_name_set(comm_thread_id, "comm_thread");
}
