#ifndef SDIO_CONTROL_STATUS_H
#define SDIO_CONTROL_STATUS_H

typedef struct
{
    int controller_mode;

    int pid_kp;
    int pid_ki;
    int pid_kd;

    int mpc_horizon;
    int control_effort_lambda_scaled;

    int mpc_best_cost;
    int mpc_best_predicted_speed;

    int mpc_last_tracking_cost;
    int mpc_last_effort_cost;
    int mpc_last_neighbor_cost;

} SdioControlStatus;

void sdio_control_status_update(
    const SdioControlStatus *status
);

void sdio_control_status_copy_to(
    SdioControlStatus *dst
);

#endif
