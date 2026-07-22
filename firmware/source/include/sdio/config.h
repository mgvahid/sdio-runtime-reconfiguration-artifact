#ifndef SDIO_CONFIG_H
#define SDIO_CONFIG_H

#ifndef SDIO_NODE_ID
#define SDIO_NODE_ID "mcu41"
#endif

#ifndef SDIO_CLIENT_KEY
#define SDIO_CLIENT_KEY 0xA041
#endif

#ifndef SDIO_NODE_NAME
#define SDIO_NODE_NAME "sdio_mcu41_node"
#endif

#ifndef SDIO_TELEMETRY_TOPIC
#define SDIO_TELEMETRY_TOPIC "/sdio/mcu41/telemetry"
#endif

#ifndef SDIO_EVENT_TOPIC
#define SDIO_EVENT_TOPIC "/sdio/mcu41/event"
#endif

#ifndef SDIO_CONFIG_TOPIC
#define SDIO_CONFIG_TOPIC "/sdio/mcu41/config_cmd"
#endif

#ifndef SDIO_PREDICTION_TOPIC
#define SDIO_PREDICTION_TOPIC "/sdio/mcu41/prediction"
#endif

#ifndef SDIO_NEIGHBOR_ID
#define SDIO_NEIGHBOR_ID "mcu42"
#endif

#ifndef SDIO_NEIGHBOR_PREDICTION_TOPIC
#define SDIO_NEIGHBOR_PREDICTION_TOPIC "/sdio/mcu42/prediction"
#endif

#define SDIO_CONTROL_PERIOD_MS    10
#define SDIO_PWM_WINDOW_MS        10
#define PWM_WINDOW_MS SDIO_PWM_WINDOW_MS

#define SDIO_PREDICTION_HORIZON   5

#define CONTROLLER_MODE_PID 0
#define CONTROLLER_MODE_MPC 1
#define CONTROLLER_MODE_WASM_PID 2
#define CONTROLLER_MODE_UPLOADED_PID 3

#define DMPC_PRED_HORIZON 4

#define CONTROL_THREAD_STACK_SIZE 4096
#define CONTROL_THREAD_PRIORITY   5

#define COMM_THREAD_STACK_SIZE    1024
#define COMM_THREAD_PRIORITY      7

#endif