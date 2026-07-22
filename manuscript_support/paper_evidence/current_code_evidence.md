# Current SDIO Firmware Code Evidence

Generated: 2026-07-10

Repository: `<SDIO_REPO_ROOT>`

This report is source-based. "Code-confirmed" means the fact is directly visible in the current source. "Inferred" means the source strongly implies the behavior but it depends on library defaults, build invocation, or runtime environment.

## 1. Git State

| Fact | Source | Symbol | Evidence quote | Status |
|---|---|---|---|---|
| Current commit is `6ab00902567fe35e05fff0efe0fb61780ce3be9f`. | `git rev-parse HEAD` | Git commit | `6ab00902567fe35e05fff0efe0fb61780ce3be9f` | Code-confirmed |
| Worktree was dirty at capture time due to untracked audit, patch, experiment, and log artifacts. No tracked source modifications were reported by `git status --short` at capture time. | `git status --short` | Git status | `?? CODEX_CONTEXT_SDIO.md`, `?? CODEX_SDIO_ARCHITECTURE_AUDIT.md`, `?? experiments/...`, `?? logs/...` | Code-confirmed |

## 2. Supported Runtime Commands

| Command group | Source | Function | Evidence quote | Status |
|---|---|---|---|---|
| Basic debug commands: `SHOW_STATE_DEBUG`, `SHOW_CONTROL_QUEUE`, `RESET_CONTROL_QUEUE`, `SHOW_SENSING_DEBUG`. | `src/deployment/command_processor.c:18` | `sdio_command_process_basic_debug` | `strcmp(cmd, "SHOW_STATE_DEBUG")`, `strcmp(cmd, "SHOW_CONTROL_QUEUE")`, `strcmp(cmd, "RESET_CONTROL_QUEUE")`, `strcmp(cmd, "SHOW_SENSING_DEBUG")` | Code-confirmed |
| Runtime inspection commands: `SHOW_BINDINGS`, `LIST_MODELS`, `LIST_CONTROLLERS`, `SHOW_RUNTIME`. | `src/deployment/command_processor.c:54` | `sdio_command_process_runtime_inspection` | `strcmp(cmd, "SHOW_BINDINGS")`, `strcmp(cmd, "LIST_MODELS")`, `strcmp(cmd, "LIST_CONTROLLERS")`, `strcmp(cmd, "SHOW_RUNTIME")` | Code-confirmed |
| Control commands: `SET_CONTROL ON`, `SET_CONTROL OFF`, `SET_OPEN_LOOP ON`, `SET_OPEN_LOOP OFF`, `SET_DUTY <0..100>`, `SET_TARGET <0..150>`, `SET_CONTROLLER <name>`. | `src/deployment/command_processor.c:83` | `sdio_command_process_control` | `strcmp(cmd, "SET_CONTROL ON")`, `sscanf(cmd, "SET_DUTY %d"`, `strncmp(cmd, "SET_CONTROLLER ", 15)` | Code-confirmed |
| Package upload commands: `BEGIN_PACKAGE <name> <size> <checksum>`, `PACKAGE_CHUNK`, `PACKAGE_HEX_CHUNK`, `END_PACKAGE`, `ABORT_PACKAGE`, `SHOW_PACKAGE_UPLOAD`, `SHOW_UPLOADED_PACKAGE`, `SHOW_PACKAGE_BUFFER`. | `src/main.c:2477` | `sdio_config_callback` | `sscanf(cmd, "BEGIN_PACKAGE %31s %d %u"`, `sscanf(cmd, "PACKAGE_HEX_CHUNK %d %223s"`, `strcmp(cmd, "END_PACKAGE")` | Code-confirmed |
| Uploaded runtime diagnostic commands: `SHOW_RUNTIME_MIN`, `SHOW_STATE_MIN`, `CHECK_UPLOADED_RUNTIME`, `TEST_UPLOADED_PID_CALL`, `LOAD_UPLOADED_PID_RUNTIME`, `UNLOAD_UPLOADED_PID_RUNTIME`. | `src/main.c:2539` | `sdio_config_callback` | `strcmp(cmd, "SHOW_RUNTIME_MIN")`, `strcmp(cmd, "CHECK_UPLOADED_RUNTIME")`, `strcmp(cmd, "LOAD_UPLOADED_PID_RUNTIME")` | Code-confirmed |
| Endpoint and communication commands: `LIST_ENDPOINTS`, `SHOW_ENDPOINT`, `LOAD_ENDPOINT_PROFILE`, `ENABLE_ENDPOINT`, `DISABLE_ENDPOINT`, `LIST_COMM_PROFILES`, `APPLY_COMM_PROFILE`, `SHOW_COMM_STATUS`, `SHOW_COMM_PROFILE`, `RESET_COMM_PROFILE`. | `src/main.c:2559`, `src/main.c:2860`, `src/main.c:2963` | `sdio_config_callback` | `strcmp(cmd, "LIST_ENDPOINTS")`, `strncmp(cmd, "APPLY_COMM_PROFILE ", 19)`, `strcmp(cmd, "SHOW_COMM_PROFILE")` | Code-confirmed |
| Controller package commands: `LIST_CONTROLLER_PACKAGES`, `LOAD_CONTROLLER_PACKAGE`, embedded WAMR diagnostics, package compare/alignment. | `src/main.c:2472`, `src/main.c:2588`, `src/main.c:2753` | `sdio_config_callback` | `strcmp(cmd, "LIST_CONTROLLER_PACKAGES")`, `strncmp(cmd, "LOAD_CONTROLLER_PACKAGE ", 24)`, `strcmp(cmd, "TEST_EMBEDDED_WAMR_LOAD")` | Code-confirmed |
| Model/profile commands: `SET_MODEL`, `RESET_PID`, `RESET_MODEL`, `RESET_MPC`, `RESET_ALL`, `LOAD_PROFILE SAFE`, `LOAD_PROFILE AGGRESSIVE`, `SET_PID_KP/KI/KD`, `SET_MODEL_A/B`, `SET_FILTER_ALPHA`, `SET_MPC_HORIZON`, `SET_MPC_LAMBDA`, `SET_NEIGHBOR_WEIGHT`. | `src/main.c:2610` | `sdio_config_callback` | `strncmp(cmd, "SET_MODEL ", 10)`, `strcmp(cmd, "RESET_ALL")`, `sscanf(cmd, "SET_MPC_HORIZON %d"` | Code-confirmed |
| Runtime model deployment commands: `REGISTER_MODEL`, `SHOW_UPLOADED_MODEL`, `ACTIVATE_MODEL`, `SHOW_MODEL_DEBUG`, `SHOW_MODEL_REGISTRY`, `SHOW_BINDING`, `BIND_CONTROLLER_MODEL`. | `src/main.c:2805` | `sdio_config_callback` | `sscanf(cmd, "REGISTER_MODEL %31s %f %f %f"`, `strncmp(cmd, "ACTIVATE_MODEL ", 15)`, `strncmp(cmd, "BIND_CONTROLLER_MODEL ", 22)` | Code-confirmed |
| MPC package commands: `TEST_MPC_PACKAGE_ABI`, `SHOW_MPC_PACKAGES`, `REGISTER_MPC_NATIVE_ABI`, `SET_MPC_PACKAGE`, `SHOW_ACTIVE_MPC_PACKAGE`, `SHOW_MPC_DEBUG`. | `src/main.c:2788`, `src/main.c:2876` | `sdio_config_callback` | `strcmp(cmd, "TEST_MPC_PACKAGE_ABI")`, `strncmp(cmd, "SET_MPC_PACKAGE ", 16)` | Code-confirmed |
| Persistence and performance commands: `SHOW_PERSIST_STATE`, `SAVE_RUNTIME_STATE`, `LOAD_RUNTIME_STATE`, `SAVE_FLASH_STATE`, `LOAD_FLASH_STATE`, `SAVE_UPLOADED_PACKAGE_FLASH`, `LOAD_UPLOADED_PACKAGE_FLASH`, `SHOW_PERF_STATS`, `RESET_PERF_STATS`, `SHOW_RECONFIG_STATS`. | `src/main.c:2902` | `sdio_config_callback` | `strcmp(cmd, "SAVE_FLASH_STATE")`, `strcmp(cmd, "LOAD_FLASH_STATE")`, `strcmp(cmd, "SHOW_RECONFIG_STATS")` | Code-confirmed |
| Unknown commands return an error event. | `src/main.c:2976` | `sdio_config_callback` | `publish_event("ERR UNKNOWN_COMMAND")` | Code-confirmed |

## 3. Controller Modes and Numeric IDs

| Fact | Source | Symbol | Evidence quote | Status |
|---|---|---|---|---|
| PID mode numeric ID is `0`. | `include/sdio/config.h:46` | `CONTROLLER_MODE_PID` | `#define CONTROLLER_MODE_PID 0` | Code-confirmed |
| MPC mode numeric ID is `1`. | `include/sdio/config.h:47` | `CONTROLLER_MODE_MPC` | `#define CONTROLLER_MODE_MPC 1` | Code-confirmed |
| Embedded WASM PID mode numeric ID is `2`. | `include/sdio/config.h:48` | `CONTROLLER_MODE_WASM_PID` | `#define CONTROLLER_MODE_WASM_PID 2` | Code-confirmed |
| Uploaded WASM PID mode numeric ID is `3`. | `include/sdio/config.h:49` | `CONTROLLER_MODE_UPLOADED_PID` | `#define CONTROLLER_MODE_UPLOADED_PID 3` | Code-confirmed |
| Runtime controller registry exposes PID, MPC, WASM_PID, and UPLOADED_PID. | `src/main.c:713` | `controller_registry` | `{"PID", CONTROLLER_MODE_PID...}`, `{"UPLOADED_PID", CONTROLLER_MODE_UPLOADED_PID...}` | Code-confirmed |
| Default active controller is MPC. | `src/main.c:144`, `src/main.c:762` | `controller_mode`, `active_controller` | `static int controller_mode = 1`, `static ControllerInterface *active_controller = &mpc_controller` | Code-confirmed |
| Controller package registry includes native PID/MPC and unavailable embedded WASM PID. | `src/main.c:728` | `controller_package_registry` | `{"PID_NATIVE"... 1}`, `{"MPC_NATIVE"... 1}`, `{"WASM_PID_V1"... 0}` | Code-confirmed |

## 4. Uploaded WASM Controller ABI

| Fact | Source | Symbol | Evidence quote | Status |
|---|---|---|---|---|
| Uploaded controller export name is `controller_update`. | `src/main.c:1528` | `load_uploaded_pid_as_runtime_package` | `wasm_runtime_lookup_function(uploaded_wasm_inst, "controller_update")` | Code-confirmed |
| Uploaded runtime controller call uses three integer arguments. | `src/main.c:629` | `uploaded_pid_controller_update` | `uint32_t argv[3]`, `wasm_runtime_call_wasm(..., 3, argv)` | Code-confirmed |
| Uploaded runtime argument order is measured speed, target speed, previous duty. | `src/main.c:625` | `uploaded_pid_controller_update` | `argv[0] = speed_i`, `argv[1] = target_i`, `argv[2] = prev_duty_i` | Code-confirmed |
| Uploaded runtime return value is read from `argv[0]` and clamped to duty range 0..100. | `src/main.c:647` | `uploaded_pid_controller_update` | `int new_duty = (int)argv[0]`, `clamp_int(new_duty, 0, 100)` | Code-confirmed |
| Uploaded package bytes are loaded from the RAM upload buffer, not flash. | `src/main.c:1490` | `load_uploaded_pid_as_runtime_package` | `wasm_runtime_load((uint8_t *)package_upload_buffer, uploaded_package_size, ...)` | Code-confirmed |
| Uploaded runtime instance uses a 4 KB WASM stack, 4 KB WASM heap, and an exec_env stack of `CONFIG_APP_STACK_SIZE`. | `src/main.c:1506`, `src/main.c:1537` | `load_uploaded_pid_as_runtime_package` | `wasm_runtime_instantiate(..., 4 * 1024, 4 * 1024, ...)`, `wasm_runtime_create_exec_env(..., CONFIG_APP_STACK_SIZE)` | Code-confirmed |
| `SET_CONTROLLER UPLOADED_PID` is rejected unless uploaded runtime pointers are valid. | `src/deployment/command_processor.c:147` | `sdio_command_process_control` | `if (!sdio_is_uploaded_pid_runtime_valid()) { publish_event("ERR UPLOADED_PID_RUNTIME_INVALID"); return 1; }` | Code-confirmed |
| Uploaded test command still uses a six-argument diagnostic ABI, which differs from the runtime uploaded controller ABI. | `src/main.c:1417` | `test_uploaded_pid_call` | `uint32_t argv[6]`, `wasm_runtime_call_wasm(..., 6, argv)` | Code-confirmed limitation |

## 5. Runtime Model Structure and Supported Model Commands

| Fact | Source | Symbol | Evidence quote | Status |
|---|---|---|---|---|
| Plant model is first-order with coefficients `a` and `b`. | `include/sdio/plant_model.h:4` | `DynamicPlantModel` | `float a; float b;` | Code-confirmed |
| Runtime model registry entries store name, model coefficients, filter alpha, and availability flag. | `include/sdio/model_registry.h:9` | `RuntimeModelEntry` | `char name[32]; DynamicPlantModel model; float filter_alpha; int available;` | Code-confirmed |
| Runtime model registry capacity is 4 entries. | `include/sdio/model_registry.h:7` | `MAX_RUNTIME_MODELS` | `#define MAX_RUNTIME_MODELS 4` | Code-confirmed |
| Runtime model registration adds or replaces by name. | `src/deployment/model_registry.c:32` | `sdio_model_registry_add_or_replace` | `RuntimeModelEntry *existing = sdio_model_registry_find(name)` | Code-confirmed |
| Runtime model registration command accepts name, `a`, `b`, and filter alpha. | `src/main.c:2805` | `sdio_config_callback` | `REGISTER_MODEL %31s %f %f %f` | Code-confirmed |
| Activating a runtime model applies coefficients, filter alpha, active model name, and binds it to MPC. | `src/deployment/model_activation.c:21` | `activate_uploaded_model` | `dynamic_model.a = entry->model.a`, `speed_filter_alpha = entry->filter_alpha`, `bind_controller_model("MPC", entry->name)` | Code-confirmed |
| Built-in model list includes `DEFAULT` and `BOARD2`. | `src/main.c:228` | `model_registry` | `{"DEFAULT"...}`, `{"BOARD2"...}` | Code-confirmed |

## 6. Controller-Model Binding Implementation

| Fact | Source | Symbol | Evidence quote | Status |
|---|---|---|---|---|
| Binding data structure stores controller name, model name, and active flag. | `src/deployment/model_binding.c:10` | `ControllerModelBinding` | `char controller_name[32]; char model_name[32]; int active;` | Code-confirmed |
| Default binding is MPC to DEFAULT. | `src/deployment/model_binding.c:17` | `mpc_model_binding` | `.controller_name = "MPC"`, `.model_name = "DEFAULT"` | Code-confirmed |
| Binding currently accepts only MPC as controller. | `src/deployment/model_binding.c:47` | `bind_controller_model` | `if (strcmp(controller_name, "MPC") != 0) { publish_event("ERR UNKNOWN_BIND_CONTROLLER"); return; }` | Code-confirmed limitation |
| Binding refuses unknown runtime model names except DEFAULT. | `src/deployment/model_binding.c:57` | `bind_controller_model` | `strcmp(model_name, "DEFAULT") != 0 && sdio_model_registry_find(model_name) == NULL` | Code-confirmed |
| MPC controller applies the bound model when selected. | `src/main.c:854` | `select_controller` | `if (active_controller == &mpc_controller) ... apply_model_profile(&selected_model)` | Code-confirmed |

## 7. Communication Profiles and QoS Policy

| Fact | Source | Symbol | Evidence quote | Status |
|---|---|---|---|---|
| Communication profile includes telemetry, event, prediction, and DMPC enable flags. | `src/deployment/communication_profile.c:10` | `CommunicationProfileEntry` | `int telemetry_enabled; int event_enabled; int prediction_enabled; int dmpc_enabled;` | Code-confirmed |
| Profiles are COMMAND_SAFE, NORMAL, SILENT, DEBUG, and DMPC. | `src/deployment/communication_profile.c:18` | `communication_profiles` | `{"COMMAND_SAFE", 0, 1, 0, 0}`, `{"DMPC", 1, 1, 1, 1}` | Code-confirmed |
| Default active communication profile is COMMAND_SAFE. | `src/deployment/communication_profile.c:29` | `active_communication_profile` | `static const char *active_communication_profile = "COMMAND_SAFE"` | Code-confirmed |
| Applying a profile gates telemetry, prediction, and event endpoints and updates Runtime Context DMPC state. | `src/deployment/communication_profile.c:81` | `apply_communication_profile` | `set_endpoint_enabled_silent(...)`, `sdio_runtime_context_set_dmpc_enabled(profile->dmpc_enabled)` | Code-confirmed |
| Config command endpoint is marked critical and cannot be disabled through endpoint command. | `src/deployment/communication_profile.c:49`, `src/deployment/communication_profile.c:154` | `endpoint_registry`, `set_endpoint_enabled` | `{"SUB", SDIO_CONFIG_TOPIC, 1, 1}`, `publish_event("ERR CANNOT_DISABLE_CRITICAL_ENDPOINT")` | Code-confirmed |
| Telemetry publisher QoS is best-effort, keep-last, depth 1. | `src/app/app_init.c:95` | `telemetry_pub_options` | `qos.reliability = RMW_QOS_POLICY_RELIABILITY_BEST_EFFORT`, `qos.depth = 1` | Code-confirmed |
| Event and prediction publishers are best-effort. | `src/app/app_init.c:116`, `src/app/app_init.c:125` | `sdio_app_ros_init` | `rclc_publisher_init_best_effort(event_publisher...)`, `rclc_publisher_init_best_effort(prediction_publisher...)` | Code-confirmed |
| Config subscription uses rclc default QoS, while neighbor prediction subscription is best-effort. | `src/app/app_init.c:132`, `src/app/app_init.c:147` | `sdio_app_ros_init` | `rclc_subscription_init_default(config_subscriber...)`, `rclc_subscription_init_best_effort(neighbor_prediction_subscriber...)` | Code-confirmed for call sites; inferred for exact default QoS |
| Optional telemetry and prediction publish paths use nonblocking ROS publish mutex acquisition and may drop when busy. | `src/communication/communication_service.c:88`, `src/communication/communication_service.c:163` | `sdio_communication_service_publish_telemetry`, `sdio_communication_service_step` | `k_mutex_lock(svc_ros_publish_mutex, K_NO_WAIT) != 0) { return; }` | Code-confirmed |
| Event publishing is gated by endpoint state, but uses direct `rcl_publish` without the communication mutex. | `src/ros/event_publisher.c:32` | `publish_event` | `if (... !endpoint_enabled_fn(SDIO_EVENT_TOPIC)) return;`, `rcl_publish(event_pub, &event_msg, NULL)` | Code-confirmed |

## 8. Safety Behavior for Boot, SET_CONTROL OFF, and Restore

| Fact | Source | Symbol | Evidence quote | Status |
|---|---|---|---|---|
| Control starts disabled by global state. | `src/main.c:120` | `control_enabled` | `static volatile int control_enabled = 0` | Code-confirmed |
| Runtime Context initializes with duty 0, target 0, and DMPC disabled. | `src/main.c:3257` | `sdio_runtime_context_init` | `0.0f, 0.0f, 0, 0, initial_neighbor_prediction, neighbor_penalty_weight, 0` | Code-confirmed |
| Boot auto-restore from flash is disabled. | `src/main.c:3270` | `main` | `//load_runtime_state_flash();`, `/*load_uploaded_package_flash();  */` | Code-confirmed |
| `SET_CONTROL OFF` is queued through the control command queue. | `src/deployment/command_processor.c:97` | `sdio_command_process_control` | `sdio_send_control_command(SDIO_CONTROL_CMD_SET_ENABLE, 0)` | Code-confirmed |
| Handling control disable forces duty 0 and disables open-loop request. | `src/main.c:2993` | `sdio_handle_control_command` | `if (!control_enabled) { duty = 0; open_loop_enabled = 0; requested_open_loop_duty = 0; sdio_state_set_duty(0); }` | Code-confirmed |
| Control step returns before calling controller update when control is OFF. | `src/main.c:3078` | `sdio_control_step` | `if (!local_control_enabled) { duty = 0; ... return; }` | Code-confirmed |
| Actuator writer receives 0 duty when control is disabled. | `src/control/control.c:89` | `sdio_apply_actuator_output` | `if (!local_control_enabled) { actuator_write_fn(0, actuator_window_ms); return; }` | Code-confirmed |
| Runtime restore forces safe actuator state before and after applying saved metadata. | `src/main.c:1974`, `src/main.c:2120`, `src/main.c:2237` | `force_persisted_restore_safe_control_off`, `load_runtime_state` | `control_enabled = 0; duty = 0; open_loop_enabled = 0`, `force_persisted_restore_safe_control_off()` | Code-confirmed |
| Restore only reselects PID or MPC controllers and warns for uploaded/unknown controller modes. | `src/main.c:2216` | `load_runtime_state` | `if (controller_mode == CONTROLLER_MODE_PID || ... CONTROLLER_MODE_MPC)`, `publish_event("WARN RESTORE_SKIP_CONTROLLER")` | Code-confirmed |

## 9. WAMR Heap Size, Upload Buffer Size, and Memory Limits

| Fact | Source | Symbol | Evidence quote | Status |
|---|---|---|---|---|
| WAMR build is interpreter enabled and AOT disabled. | `CMakeLists.txt:82` | WAMR CMake options | `set(WAMR_BUILD_INTERP 1)`, `set(WAMR_BUILD_AOT 0)` | Code-confirmed |
| WAMR build global heap pool is 131072 bytes. | `CMakeLists.txt:88` | `WAMR_BUILD_GLOBAL_HEAP_SIZE` | `set(WAMR_BUILD_GLOBAL_HEAP_SIZE 131072)` | Code-confirmed |
| WAMR runtime module uses a 128 KB static global heap buffer. | `src/wasm/wasm_runtime.c:12` | `WAMR_HEAP_SIZE` | `#define WAMR_HEAP_SIZE  (128 * 1024)`, `static char global_heap_buf[WAMR_HEAP_SIZE]` | Code-confirmed |
| Zephyr heap pool is 262144 bytes in `prj.conf`. | `prj.conf:7` | `CONFIG_HEAP_MEM_POOL_SIZE` | `CONFIG_HEAP_MEM_POOL_SIZE=262144` | Code-confirmed |
| Main stack is 8192 bytes in `prj.conf`; serial config overrides main stack to 25000. | `prj.conf:6`, `serial.conf:1` | `CONFIG_MAIN_STACK_SIZE` | `CONFIG_MAIN_STACK_SIZE=8192`, `CONFIG_MAIN_STACK_SIZE=25000` | Code-confirmed for configs; inferred which applies from build invocation |
| Application defines uploaded exec_env stack constant as 8192. | `src/main.c:147` | `CONFIG_APP_STACK_SIZE` | `#define CONFIG_APP_STACK_SIZE       8192` | Code-confirmed |
| Package upload RAM buffer is 8192 bytes and 64-byte aligned. | `src/main.c:159` | `PACKAGE_UPLOAD_BUFFER_SIZE`, `package_upload_buffer` | `#define PACKAGE_UPLOAD_BUFFER_SIZE 8192`, `__attribute__((aligned(64)))` | Code-confirmed |
| Hex chunk decoder accepts at most 64 decoded bytes per command. | `src/main.c:1770` | `receive_package_hex_chunk` | `uint8_t decoded[64]` | Code-confirmed |
| Control thread stack is 4096 bytes, communication thread stack is 1024 bytes. | `include/sdio/config.h:53` | `CONTROL_THREAD_STACK_SIZE`, `COMM_THREAD_STACK_SIZE` | `#define CONTROL_THREAD_STACK_SIZE 4096`, `#define COMM_THREAD_STACK_SIZE    1024` | Code-confirmed |

## 10. Persistence Behavior

| Fact | Source | Symbol | Evidence quote | Status |
|---|---|---|---|---|
| Flash storage partition is named `storage`, starts at board flash offset `0x00080000`, and has size `0x00080000`. | `boards/nucleo_f746zg.overlay:58` | `storage_partition` | `label = "storage"; reg = <0x00080000 0x00080000>;` | Code-confirmed |
| Runtime flash record starts at offset 0 inside the storage partition and erases 16 KB. | `src/main.c:380` | `SDIO_RUNTIME_FLASH_OFFSET`, `SDIO_RUNTIME_FLASH_ERASE_SIZE` | `#define SDIO_RUNTIME_FLASH_OFFSET 0`, `#define SDIO_RUNTIME_FLASH_ERASE_SIZE (16 * 1024)` | Code-confirmed |
| Persistent state is metadata-only: controller, package names, model coefficients/registry metadata, binding, comm profile, DMPC, target, MPC parameters, active MPC package. | `src/main.c:354` | `SdioPersistentState` | `char active_controller[32]`, `RuntimeModelEntry models[MAX_RUNTIME_MODELS]`, `char active_comm_profile[32]`, `int dmpc_enabled` | Code-confirmed |
| Flash record includes magic, version, state size, checksum, and state payload. | `src/main.c:385` | `FlashPersistentState` | `uint32_t magic; uint32_t version; uint32_t state_size; uint32_t checksum; SdioPersistentState state;` | Code-confirmed |
| Checksum is FNV-like 32-bit over `FlashPersistentState.state` only. | `src/main.c:1961`, `src/main.c:2250` | `persistence_checksum32`, `save_runtime_state_flash` | `checksum ^= bytes[i]; checksum *= 16777619u`, `persistence_checksum32(&flash_state.state, sizeof(flash_state.state))` | Code-confirmed |
| Flash load validates magic, version, state size, checksum, and model count before applying. | `src/main.c:2298` | `load_runtime_state_flash` | `ERR FLASH_MAGIC`, `ERR FLASH_VERSION`, `ERR FLASH_STATE_SIZE`, `ERR FLASH_CHECKSUM`, `ERR FLASH_MODEL_COUNT` | Code-confirmed |
| Uploaded package flash persistence is disabled. | `src/main.c:2293`, `src/main.c:2355` | `save_uploaded_package_flash`, `load_uploaded_package_flash` | `publish_event("ERR PACKAGE_FLASH_DISABLED_M72")` | Code-confirmed |
| Boot restore is manual only because load calls are commented out in `main`. | `src/main.c:3270` | `main` | `//load_runtime_state_flash();`, `/*load_uploaded_package_flash();  */` | Code-confirmed |

## 11. RTOS Threads, Services, and Module Responsibilities

| Fact | Source | Symbol | Evidence quote | Status |
|---|---|---|---|---|
| Main thread owns micro-ROS executor spinning. | `src/main.c:3285`, `src/app/app_init.c:192` | `main`, `sdio_app_spin_once` | `while (1) { sdio_app_spin_once(); }`, `rclc_executor_spin_some(&app_executor, RCL_MS_TO_NS(100))` | Code-confirmed |
| rclc executor has timer, neighbor prediction subscription, and config subscription handles. | `src/app/app_init.c:161` | `sdio_app_ros_init` | `rclc_executor_init(..., 3, ...)`, `rclc_executor_add_timer`, `rclc_executor_add_subscription` | Code-confirmed |
| Control service runs in a dedicated thread at `PWM_WINDOW_MS`. | `src/threads/control_thread.c:7` | `sdio_control_thread_fn` | `sdio_control_service_step(); k_sleep(K_MSEC(PWM_WINDOW_MS));` | Code-confirmed |
| Communication service runs in a dedicated thread every 50 ms. | `src/threads/communication_thread.c:5` | `sdio_communication_thread_fn` | `sdio_communication_service_step(); k_sleep(K_MSEC(50));` | Code-confirmed |
| Thread manager creates `control_thread` at priority 5 and `comm_thread` at priority 7. | `src/threads/thread_manager.c:17`, `include/sdio/config.h:53` | `sdio_threads_start` | `CONTROL_THREAD_PRIORITY`, `COMM_THREAD_PRIORITY`, `k_thread_name_set(..., "control_thread")` | Code-confirmed |
| Control command queue is a Zephyr message queue of depth 8, nonblocking put/get. | `src/control/control.c:8` | `sdio_control_cmd_queue` | `K_MSGQ_DEFINE(..., 8, 4)`, `k_msgq_put(..., K_NO_WAIT)`, `k_msgq_get(..., K_NO_WAIT)` | Code-confirmed |
| Telemetry queue is depth 1 and nonblocking, so telemetry can be dropped. | `src/telemetry/telemetry_queue.c:5` | `telemetry_msgq` | `#define SDIO_TELEMETRY_QUEUE_DEPTH 1`, `k_msgq_put(..., K_NO_WAIT)` | Code-confirmed |
| Shared state is protected by `sdio_state_mutex`, with debug formatting using nonblocking lock. | `src/core/state.c:17`, `src/core/state.c:175` | `sdio_state_mutex`, `sdio_state_format_debug` | `K_MUTEX_DEFINE(sdio_state_mutex)`, `k_mutex_lock(&sdio_state_mutex, K_NO_WAIT)` | Code-confirmed |
| Runtime Context is a single static struct without a mutex wrapper. | `src/core/runtime_context.c:5` | `runtime_ctx` | `static SdioRuntimeContext runtime_ctx;`, setters write fields directly | Code-confirmed limitation |
| Sensing service computes measured and filtered speed, updates shared state and Runtime Context, and enqueues decimated telemetry. | `src/sensing/sensing.c:91` | `sdio_sensing_service_step` | `sdio_state_set_speed(...)`, `sdio_runtime_context_sync_from_values(...)`, `sdio_telemetry_queue_push(&telemetry_sample)` | Code-confirmed |
| Control service processes queued commands, runs control step, applies actuator output, and updates control status. | `src/main.c:3143` | `sdio_control_service_step` | `sdio_process_control_commands`, `sdio_control_step`, `sdio_apply_actuator_output`, `update_control_status` | Code-confirmed |

## 12. ROS 2 Topic Names and Message Formats

| Fact | Source | Symbol | Evidence quote | Status |
|---|---|---|---|---|
| Default MCU41 topics are `/sdio/mcu41/telemetry`, `/sdio/mcu41/event`, `/sdio/mcu41/config_cmd`, `/sdio/mcu41/prediction`; neighbor prediction is `/sdio/mcu42/prediction`. | `include/sdio/config.h:16` | Topic macros | `#define SDIO_TELEMETRY_TOPIC "/sdio/mcu41/telemetry"`, `#define SDIO_NEIGHBOR_PREDICTION_TOPIC "/sdio/mcu42/prediction"` | Code-confirmed |
| MCU42 build variant swaps node/topic names and neighbor topic. | `CMakeLists.txt:35` | `SDIO_NODE_VARIANT` | `if(SDIO_NODE_VARIANT STREQUAL "mcu42") ... SDIO_NEIGHBOR_PREDICTION_TOPIC="/sdio/mcu41/prediction"` | Code-confirmed |
| All ROS publishers/subscribers in `sdio_app_ros_init` use `std_msgs/msg/String`. | `src/app/app_init.c:106` | `sdio_app_ros_init` | `ROSIDL_GET_MSG_TYPE_SUPPORT(std_msgs, msg, String)` | Code-confirmed |
| Config command message payload is a command string in `msg->data.data`. | `src/main.c:2448` | `sdio_config_callback` | `const char *cmd = msg->data.data` | Code-confirmed |
| Telemetry message is CSV with 26 numeric fields. | `src/telemetry/telemetry.c:44` | `sdio_format_telemetry_csv` | `"%u,%u,%d,%ld,%ld,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d"` | Code-confirmed |
| Prediction message format is `PRED node=<id> h0=<int> h1=<int> h2=<int> h3=<int> duty=<int> target=<int>`. | `src/telemetry/telemetry.c:77` | `sdio_format_prediction_msg` | `"PRED node=%s h0=%d h1=%d h2=%d h3=%d duty=%d target=%d"` | Code-confirmed |
| Neighbor prediction callback parses the same prediction message format and writes Runtime Context neighbor prediction. | `src/main.c:868` | `neighbor_prediction_callback` | `sscanf(... "PRED node=%*s h0=%d h1=%d h2=%d h3=%d duty=%d target=%d"`, `sdio_runtime_context_set_neighbor_prediction(parsed_prediction)` | Code-confirmed |
| micro-ROS client key defaults to `0xA041` for MCU41. | `include/sdio/config.h:8`, `src/app/app_init.c:75` | `SDIO_CLIENT_KEY`, `sdio_app_ros_init` | `#define SDIO_CLIENT_KEY 0xA041`, `rmw_uros_options_set_client_key(SDIO_CLIENT_KEY, ...)` | Code-confirmed |

## 13. Current Limitations Visible From Code

| Limitation | Source | Symbol | Evidence quote | Status |
|---|---|---|---|---|
| Runtime command handling is split between `src/deployment/command_processor.c` and a large `sdio_config_callback` in `src/main.c`. | `src/main.c:2460`, `src/deployment/command_processor.c:18` | `sdio_config_callback`, command processor functions | `sdio_command_process_basic_debug`, then many direct `strcmp`/`strncmp` command handlers in `main.c` | Code-confirmed |
| `sdio_command_process_model_profile_inspection` exists but is not called by `sdio_config_callback`; equivalent commands are handled directly in `main.c`. | `src/deployment/command_processor.c:192`, `src/main.c:2460` | `sdio_command_process_model_profile_inspection` | Function exists, but callback calls only basic debug, runtime inspection, and control processors before direct handlers | Code-confirmed |
| Uploaded WASM package persistence is disabled, so uploaded controller binary must be RAM-uploaded again after reset. | `src/main.c:2293`, `src/main.c:3273` | `save_uploaded_package_flash`, `main` | `ERR PACKAGE_FLASH_DISABLED_M72`, `/*load_uploaded_package_flash();  */` | Code-confirmed |
| Boot does not automatically restore runtime configuration from flash. | `src/main.c:3270` | `main` | `//load_runtime_state_flash();` | Code-confirmed |
| Runtime uploaded WASM ABI and `TEST_UPLOADED_PID_CALL` diagnostic ABI differ. | `src/main.c:629`, `src/main.c:1417` | `uploaded_pid_controller_update`, `test_uploaded_pid_call` | Runtime uses `argv[3]`; test uses `argv[6]` | Code-confirmed |
| Event publisher is direct best-effort publish without a ROS publish mutex or return-code handling. | `src/ros/event_publisher.c:49` | `publish_event` | `rcl_publish(event_pub, &event_msg, NULL)` | Code-confirmed |
| Runtime Context has no mutex despite being updated from sensing, command, and neighbor prediction paths. | `src/core/runtime_context.c:5` | `runtime_ctx` | `static SdioRuntimeContext runtime_ctx;` with direct setters | Code-confirmed risk |
| Communication thread stack is only 1024 bytes, which may be tight with formatting and micro-ROS calls. | `include/sdio/config.h:56`, `src/threads/communication_thread.c:13` | `COMM_THREAD_STACK_SIZE`, `sdio_communication_thread_fn` | `#define COMM_THREAD_STACK_SIZE 1024`, `sdio_communication_service_step()` | Inferred risk |
| Config subscriber QoS is not explicitly set in source. | `src/app/app_init.c:132` | `sdio_app_ros_init` | `rclc_subscription_init_default(config_subscriber...)` | Code-confirmed call site; inferred exact QoS |
| Runtime Context is the current owner for DMPC and neighbor prediction, but some MPC package shim writes fields directly rather than through setters. | `src/main.c:504` | `mpc_package_update_native` | `ctx->neighbor_prediction[0] = neighbor_h0`, `ctx->dmpc_enabled = dmpc_on` | Code-confirmed |
| Flash persistence stores metadata only, not the active uploaded WASM binary or module state. | `src/main.c:354`, `src/main.c:2293` | `SdioPersistentState`, package flash functions | Persistent fields are names/metadata; package flash returns `ERR PACKAGE_FLASH_DISABLED_M72` | Code-confirmed |
