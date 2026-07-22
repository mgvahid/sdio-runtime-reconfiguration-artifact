#include <string.h>

#include <sdio/control_status.h>

static SdioControlStatus control_status;

void sdio_control_status_update(
    const SdioControlStatus *status
)
{
    if (status == 0) {
        return;
    }

    control_status = *status;
}

void sdio_control_status_copy_to(
    SdioControlStatus *dst
)
{
    if (dst == 0) {
        return;
    }

    *dst = control_status;
}
