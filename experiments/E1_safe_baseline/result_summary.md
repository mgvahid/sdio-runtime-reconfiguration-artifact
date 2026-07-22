# E1 Safe Baseline Result Summary

Date: 2026-07-10T11:52:40+00:00
Experiment folder: experiments/article_E1_safe_baseline

## Purpose
Validate safe startup / safe rollback behavior on MCU41.

## Expected pass conditions
- CONTROL=0
- DUTY=0
- COMMAND_SAFE profile active or confirmed after APPLY_COMM_PROFILE COMMAND_SAFE
- Command path responsive
- No critical ERR lines

## Git state
```
Date: 2026-07-10T11:52:03+00:00
PWD: /root/microros_official/firmware/zephyr_apps/apps/sdio_motor_telemetry

Git commit:
6ab00902567fe35e05fff0efe0fb61780ce3be9f

Git status:
 M experiments/20260708_192311_m74_end_to_end_demo/mcu41_event.log
 M experiments/20260708_192311_m74_end_to_end_demo/mcu42_event.log
?? CODEX_CONTEXT_SDIO.md
?? CODEX_SDIO_ARCHITECTURE_AUDIT.md
?? before_codex_debug.patch
?? before_milestone67_dmpc_runtime_context.patch
?? before_milestone72_persistence.patch
?? before_milestone72_persistence_apply.patch
?? experiments/20260702_102105_f1_test/
?? experiments/20260702_142041_f5_test/
?? experiments/20260702_142736_f7_test/
?? experiments/20260702_143209_f7_test/
?? experiments/20260702_150301_g2_test/
?? experiments/20260702_150443_g2_test/
?? experiments/20260702_151127_g4_test/
?? experiments/20260702_152543_h2_pid_identification/
?? experiments/20260703_061542_h25_identification_test/
?? experiments/20260703_072756_h46_qos_test/
?? experiments/20260703_072955_h46_qos_test/
?? experiments/20260703_073547_h46_qos_test/
?? experiments/20260703_073959_h46_qos_test/
?? experiments/20260703_075558_h6_standard_identification/
?? experiments/20260703_095633_h65_pipeline_diag/
?? experiments/20260703_095949_h65_pipeline_diag/
?? experiments/20260703_111836_h65_pipeline_diag_short/
?? experiments/20260703_112527_h65_pipeline_diag_short2/
?? experiments/20260703_114123_h65_pipeline_diag_fixed/
?? experiments/20260703_131117_h653_best_effort_telemetry/
?? experiments/20260704_095658_h7_improved_identification/
?? experiments/20260704_161558_final_identification_h8/
?? experiments/20260704_171823_h9_open_loop_identification/
?? experiments/20260704_172458_h9_open_loop_identification_retry/
?? experiments/20260704_172642_h9_open_loop_identification_clean/
?? experiments/20260704_173959_h9_open_loop_identification_auto/
?? experiments/20260704_174701_h10_open_loop_final_identification/
?? experiments/20260704_200012_h11_runtime_model_validation/
?? experiments/20260704_203526_h12_mpc_closed_loop_validation/
?? experiments/20260708_102150_h13_two_node_dmpc_validation/
?? experiments/article_E1_safe_baseline/
?? logs/benchmarks/e1_20260630_144201.log
?? paper_evidence/
?? tools/experiments/__pycache__/
?? tools/experiments/experiments/
```

## Commands sent
```
[2026-07-10T11:52:11+00:00] SEND: SET_CONTROL OFF
[2026-07-10T11:52:14+00:00] SEND: APPLY_COMM_PROFILE COMMAND_SAFE
[2026-07-10T11:52:16+00:00] SEND: SHOW_RUNTIME_MIN
[2026-07-10T11:52:19+00:00] SEND: SHOW_RUNTIME
[2026-07-10T11:52:21+00:00] SEND: SHOW_STATE_DEBUG
[2026-07-10T11:52:24+00:00] SEND: SHOW_COMM_STATUS
[2026-07-10T11:52:26+00:00] SEND: SHOW_PERSIST_STATE
[2026-07-10T11:52:28+00:00] SEND: SET_CONTROL OFF
[2026-07-10T11:52:31+00:00] SEND: SHOW_STATE_DEBUG
[2026-07-10T11:52:33+00:00] SEND: SHOW_COMM_STATUS
```

## Key event lines
```
OK DIRECT_FLASH_BACKEND_SELECTED
OK REGISTER_MPC_NATIVE_ABI
OK SET_MPC_PACKAGE
OK CONTROLLER_SWITCHED
OK SET_CONTROL OFF
OK APPLY_COMM_PROFILE
RUNTIME_MIN MODE=0 CTRL=PID READY=0 VALID=0 ACTIVE=0 CONTROL=0 DUTY=0
RUNTIME CTRL=PID MODEL=DEFAULT MPC_BIND=DEFAULT PACKAGE=MPC_NATIVE TELEMETRY=OFF EVENT=ON UPLOADED_READY=NO NEIGHBOR_SPEED=0 NEIGHBOR_TARGET=0 DMPC=0 MODEL_IF=NATIVE_LINEAR_MODEL BIND_ACTIVE=1 MPC_PKG=MPC_NATIVE_ABI CONTROL_ENABLED=0
STATE_DEBUG MS=0 FS=2 TARGET=0 REQ_TARGET=0 DUTY=0 CONTROL=0 CTRL=0 REQ_CTRL=0
COMM_STATUS PROFILE=COMMAND_SAFE TELEMETRY=OFF EVENT=ON PREDICTION=OFF DMPC=0
PERSIST CTRL=PID MODE=0 MODEL=DEFAULT BIND=DEFAULT COMM=COMMAND_SAFE DMPC=0 TARGET=0 MPCPKG=MPC_NATIVE_ABI
OK SET_CONTROL OFF
STATE_DEBUG MS=0 FS=0 TARGET=0 REQ_TARGET=0 DUTY=0 CONTROL=0 CTRL=0 REQ_CTRL=0
COMM_STATUS PROFILE=COMMAND_SAFE TELEMETRY=OFF EVENT=ON PREDICTION=OFF DMPC=0
```

## Log line counts
```
  30 experiments/article_E1_safe_baseline/command_pub_stdout.log
  10 experiments/article_E1_safe_baseline/commands_sent.log
  28 experiments/article_E1_safe_baseline/mcu41_event.log
   0 experiments/article_E1_safe_baseline/mcu41_telemetry.log
  50 experiments/article_E1_safe_baseline/git_state.txt
   8 experiments/article_E1_safe_baseline/topics_after.txt
   8 experiments/article_E1_safe_baseline/topics_before.txt
 134 total
```
