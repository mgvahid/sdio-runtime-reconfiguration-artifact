#include <stdlib.h>
#include <string.h>

#include <sdio/command_processor.h>
#include <sdio/event_publisher.h>
#include <sdio/state.h>
#include <sdio/control.h>
#include <sdio/sensing.h>
#include <sdio/config.h>
#include <sdio/runtime_inspection.h>

extern int find_controller_mode_by_name(const char *name, int *mode);
extern const char *uploaded_package_name;
extern const char *active_controller_package_name;
extern int sdio_is_wasm_pid_ready(void);
extern int sdio_is_uploaded_pid_runtime_valid(void);

int sdio_command_process_basic_debug(const char *cmd)
{
    if (cmd == NULL) {
        return 0;
    }

    if (strcmp(cmd, "SHOW_STATE_DEBUG") == 0) {
        char buffer[256];
        sdio_state_format_debug(buffer, sizeof(buffer));
        publish_event(buffer);
        return 1;
    }

    if (strcmp(cmd, "SHOW_CONTROL_QUEUE") == 0) {
        char buffer[128];
        sdio_get_control_queue_status(buffer, sizeof(buffer));
        publish_event(buffer);
        return 1;
    }

    if (strcmp(cmd, "RESET_CONTROL_QUEUE") == 0) {
        sdio_reset_control_queue_stats();
        publish_event("OK RESET_CONTROL_QUEUE");
        return 1;
    }

    if (strcmp(cmd, "SHOW_SENSING_DEBUG") == 0) {
        char buffer[128];
        sdio_sensing_format_debug(buffer, sizeof(buffer));
        publish_event(buffer);
        return 1;
    }

    return 0;
}

int sdio_command_process_runtime_inspection(const char *cmd)
{
    if (cmd == NULL) {
        return 0;
    }

    if (strcmp(cmd, "SHOW_BINDINGS") == 0) {
        publish_bindings();
        return 1;
    }

    if (strcmp(cmd, "LIST_MODELS") == 0) {
        publish_model_list();
        return 1;
    }

    if (strcmp(cmd, "LIST_CONTROLLERS") == 0) {
        publish_controller_list();
        return 1;
    }

    if (strcmp(cmd, "SHOW_RUNTIME") == 0) {
        publish_runtime_status();
        return 1;
    }  

    return 0;
}

int sdio_command_process_control(const char *cmd)
{
    int value = 0;

    if (cmd == NULL) {
        return 0;
    }

    if (strcmp(cmd, "SET_CONTROL ON") == 0) {
        sdio_send_control_command(SDIO_CONTROL_CMD_SET_ENABLE, 1);
        publish_event("OK SET_CONTROL ON");
        return 1;
    }

    if (strcmp(cmd, "SET_CONTROL OFF") == 0) {
        sdio_send_control_command(SDIO_CONTROL_CMD_SET_ENABLE, 0);
        publish_event("OK SET_CONTROL OFF");
        return 1;
    }

    if (strcmp(cmd, "SET_OPEN_LOOP ON") == 0) {
        sdio_send_control_command(SDIO_CONTROL_CMD_SET_OPEN_LOOP, 1);
        publish_event("OK SET_OPEN_LOOP ON");
        return 1;
    }

    if (strcmp(cmd, "SET_OPEN_LOOP OFF") == 0) {
        sdio_send_control_command(SDIO_CONTROL_CMD_SET_OPEN_LOOP, 0);
        publish_event("OK SET_OPEN_LOOP OFF");
        return 1;
    }

    if (sscanf(cmd, "SET_DUTY %d", &value) == 1) {
        if (value >= 0 && value <= 100) {
            sdio_send_control_command(SDIO_CONTROL_CMD_SET_DUTY, value);
            publish_event("OK SET_DUTY");
        } else {
            publish_event("ERR DUTY_OUT_OF_RANGE");
        }
        return 1;
    }

    if (sscanf(cmd, "SET_TARGET %d", &value) == 1) {
        if (value >= 0 && value <= 150) {
            sdio_send_control_command(SDIO_CONTROL_CMD_SET_TARGET, value);
            publish_event("OK SET_TARGET");
        } else {
            publish_event("ERR TARGET_OUT_OF_RANGE");
        }
        return 1;
    }

    if (strncmp(cmd, "SET_CONTROLLER ", 15) == 0) {
        const char *name = cmd + 15;
        int mode = -1;

        if (find_controller_mode_by_name(name, &mode)) {

            if (mode == CONTROLLER_MODE_WASM_PID &&
                !sdio_is_wasm_pid_ready()) {
                publish_event("ERR WASM_PID_NOT_READY");
                return 1;
            }

            if (mode == CONTROLLER_MODE_UPLOADED_PID) {
                publish_event("DBG SET_CONTROLLER_UPLOADED_REQUEST");

                if (!sdio_is_uploaded_pid_runtime_valid()) {
                    publish_event("ERR UPLOADED_PID_RUNTIME_INVALID");
                    return 1;
                }

                publish_event("DBG SET_CONTROLLER_UPLOADED_VALID");
            }

            sdio_send_control_command(SDIO_CONTROL_CMD_SET_CONTROLLER, mode);

            if (mode == CONTROLLER_MODE_PID) {
                active_controller_package_name = "PID_NATIVE";
            }
            else if (mode == CONTROLLER_MODE_MPC) {
                active_controller_package_name = "MPC_NATIVE";
            }
            else if (mode == CONTROLLER_MODE_WASM_PID) {
                active_controller_package_name = "WASM_PID_V1";
            }
            else if (mode == CONTROLLER_MODE_UPLOADED_PID) {
                active_controller_package_name = uploaded_package_name;
            }

            publish_event("OK SET_CONTROLLER");
        } else {
            publish_event("ERR UNKNOWN_CONTROLLER");
        }

        return 1;
    }

    return 0;
}

extern void publish_model_debug(void);
extern void show_model_registry(void);
extern void show_controller_model_binding(void);
extern void publish_communication_profiles(void);
extern void show_communication_status(void);
extern void show_mpc_package_registry(void);
extern void show_active_mpc_package(void);

int sdio_command_process_model_profile_inspection(const char *cmd)
{
    if (cmd == NULL) {
        return 0;
    }

    if (strcmp(cmd, "SHOW_MODEL_DEBUG") == 0) {
        publish_model_debug();
        return 1;
    }

    if (strcmp(cmd, "SHOW_MODEL_REGISTRY") == 0) {
        show_model_registry();
        return 1;
    }

    if (strcmp(cmd, "SHOW_BINDING") == 0) {
        show_controller_model_binding();
        return 1;
    }

    if (strcmp(cmd, "LIST_COMM_PROFILES") == 0) {
        publish_communication_profiles();
        return 1;
    }

    if (strcmp(cmd, "SHOW_COMM_STATUS") == 0) {
        show_communication_status();
        return 1;
    }

    if (strcmp(cmd, "SHOW_MPC_PACKAGES") == 0) {
        show_mpc_package_registry();
        return 1;
    }

    if (strcmp(cmd, "SHOW_ACTIVE_MPC_PACKAGE") == 0) {
        show_active_mpc_package();
        return 1;
    }

    return 0;
}
