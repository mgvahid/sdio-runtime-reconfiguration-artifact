# SDIO Article Claim–Evidence Log

Generated during article experiment campaign.

Firmware source baseline:
- Commit: 6ab00902567fe35e05fff0efe0fb61780ce3be9f
- Repository: /root/microros_official/firmware/zephyr_apps/apps/sdio_motor_telemetry

Important rule:
Old reports are historical context only. Final article claims must be supported by current code evidence and fresh/revalidated experiment logs.

---

## E1 — Safe Baseline

Experiment folder:
- experiments/article_E1_safe_baseline/

Validated claims:
- C2: SDIO starts from a safe non-actuating baseline.
- C3: SDIO can return to safe stop/rollback state.

Evidence:
- Final STATE_DEBUG showed CONTROL=0 and DUTY=0.
- COMM_STATUS showed PROFILE=COMMAND_SAFE TELEMETRY=OFF EVENT=ON PREDICTION=OFF DMPC=0.
- Telemetry log had 0 lines in COMMAND_SAFE mode.
- Repeated SET_CONTROL OFF preserved CONTROL=0 and DUTY=0.

Article-ready wording:
"In the safe-baseline experiment, the SDIO node remained in a non-actuating state with CONTROL=0 and DUTY=0. After applying the COMMAND_SAFE profile, telemetry and prediction were disabled while event/status communication remained active. A repeated SET_CONTROL OFF command preserved the safe state, confirming that runtime configuration can be performed before actuator activation."

Status:
- PASS

---

## E2 — Runtime Controller Upgrade

Experiment folder:
- experiments/article_E2_controller_upgrade/

Validated claims:
- C4: SDIO supports runtime controller switching.
- C5: SDIO supports uploaded WASM controller execution.
- C3: Safe stop/rollback reconfirmed.

Evidence:
- Native PID baseline ran with CTRL=0, CONTROL=1, nonzero speed and duty.
- Uploaded WASM artifact size: 283 bytes.
- Uploaded WASM checksum: 16661.
- Upload sequence passed: OK BEGIN_PACKAGE, OK PACKAGE_HEX_CHUNK, OK REGISTER_UPLOADED_PACKAGE, OK END_PACKAGE.
- Runtime loading passed: OK WAMR_INIT, OK UPLOADED_PID_READY.
- CHECK_UPLOADED_RUNTIME showed READY=1 and VALID=1.
- Controller switched to MODE=3 / CTRL=UPLOADED_PID.
- Uploaded controller ran with CONTROL=1, CTRL=3, DUTY=80.
- Final shutdown showed CONTROL=0 and DUTY=0.
- Final profile returned to COMMAND_SAFE.
- No ERR/WARN lines were observed.

Article-ready wording:
"The SDIO node was first operated using a native baseline controller. A 283-byte raw WASM controller package was then uploaded through the ROS 2/micro-ROS command interface, verified by checksum, loaded by WAMR from RAM, and activated as UPLOADED_PID without rebuilding or reflashing the MCU firmware. The uploaded controller executed during closed-loop motor operation, and the node returned to CONTROL=0 and DUTY=0 after shutdown."

Status:
- PASS

---

## Current limitations to preserve in article wording

- Uploaded controller binaries are RAM-only in the current implementation.
- Uploaded controller binary flash persistence is disabled.
- Boot auto-restore is disabled.
- Runtime uploaded controller ABI is limited to controller_update(speed,target,prev_duty) -> duty.
- Runtime model interface is first-order linear, using coefficients a and b.
- Runtime model registry capacity is currently 4.
- Controller-model binding is currently implemented for MPC-oriented paths.
- Communication behavior is switched through predefined profiles, not arbitrary runtime QoS/topic creation.

---

## E3 Attempt 1 — Controller Portfolio Validation

Experiment folder:
- experiments/article_E3_controller_portfolio/

Status:
- PARTIAL / FAILED RUNTIME VALIDATION

What passed:
- Six ABI-compatible controller C sources were compiled to raw WASM.
- All six WASM files exported controller_update.
- All six packages uploaded successfully through the SDIO package upload interface.

Controller artifacts:
- deadband: 198 bytes, checksum 9773
- gain_scheduled: 189 bytes, checksum 8393
- lookup_table: 200 bytes, checksum 9802
- rule_based: 206 bytes, checksum 9351
- smooth_duty: 139 bytes, checksum 6923
- stiction_aware: 223 bytes, checksum 9644

What failed:
- WAMR instantiation failed for all six uploaded WASM files.
- Error: ERR UPLOADED_WASM_INSTANTIATE_FAILED WASM module instantiate failed: allocate linear memory failed
- CHECK_UPLOADED_RUNTIME showed READY=0 and VALID=0.
- SET_CONTROLLER UPLOADED_PID was rejected with ERR UPLOADED_PID_RUNTIME_INVALID.
- Motor runs remained on native PID, not uploaded controllers.

Article implication:
- This attempt cannot be used as evidence that the controller portfolio executed.
- It can be used internally as a negative debugging result.
- E3 must be repeated after rebuilding the WASM controllers with constrained linear memory.


---

## E3 — Controller Portfolio Validation

Experiment folder:
- experiments/article_E3_controller_portfolio/

Validated claim:
- C6: SDIO supports a bounded portfolio of ABI-compatible uploaded controllers.

Status:
- PASS

Firmware baseline:
- Commit: 6ab00902567fe35e05fff0efe0fb61780ce3be9f

Controller artifacts:
- smooth_duty: 139 bytes, checksum 6796, export_found=yes, memory initial=1 max=1
- deadband: 198 bytes, checksum 9646, export_found=yes, memory initial=1 max=1
- stiction_aware: 223 bytes, checksum 9517, export_found=yes, memory initial=1 max=1
- rule_based: 206 bytes, checksum 9224, export_found=yes, memory initial=1 max=1
- lookup_table: 200 bytes, checksum 9675, export_found=yes, memory initial=1 max=1
- gain_scheduled: 189 bytes, checksum 8266, export_found=yes, memory initial=1 max=1

Evidence:
- All six controllers compiled to raw WASM.
- All six WASM files exported controller_update.
- All six packages uploaded successfully.
- Each uploaded package was registered with expected size and checksum.
- LOAD_UPLOADED_PID_RUNTIME succeeded for each controller.
- CHECK_UPLOADED_RUNTIME showed READY=1 and VALID=1.
- SET_CONTROLLER UPLOADED_PID succeeded for each controller.
- Runtime state reached MODE=3 / CTRL=UPLOADED_PID.
- Each controller ran with CONTROL=1 and CTRL=3.
- Each controller stopped safely with CONTROL=0 and DUTY=0.
- Final communication profile returned to COMMAND_SAFE.
- No ERR/WARN lines were observed in the final E3 run.

Important implementation note:
- E3 Attempt 1 failed because the generated WASM modules could not instantiate due to linear-memory allocation failure.
- Rebuilding the WASM controllers with constrained memory, initial=1 page and max=1 page, resolved the issue.
- Therefore, article wording should mention that uploaded controller artifacts must respect the embedded WAMR memory envelope.

Article-ready wording:
"To evaluate whether SDIO is tied to a single uploaded controller, six low-level controllers were implemented using the same uploaded-controller ABI, controller_update(speed,target,prev_duty) -> duty. The controllers represented smooth-duty, deadband, stiction-aware, rule-based, lookup-table, and gain-scheduled behavior. After rebuilding the WASM artifacts with a constrained one-page linear memory configuration, all six packages were uploaded, loaded by WAMR, activated as UPLOADED_PID, executed during motor operation with CTRL=3, and stopped safely with CONTROL=0 and DUTY=0. This validates that SDIO can deploy a bounded portfolio of ABI-compatible controllers without rebuilding or reflashing the MCU firmware."

Article limitation:
- This experiment validates deployability and execution of the controller portfolio.
- Comparative performance superiority among controllers must be evaluated separately in policy/scenario experiments.

---

## E4 — Runtime Model Update and MPC Binding

Experiment folder:
- experiments/article_E4_model_update_binding/

Validated claims:
- C7: SDIO supports runtime first-order model registration and activation.
- C8: SDIO supports runtime controller-model binding for the MPC path.
- C3: Safe stop/rollback reconfirmed.

Status:
- PASS

Firmware baseline:
- Commit: 6ab00902567fe35e05fff0efe0fb61780ce3be9f

Test models:
- E4_MODEL_A: a=0.895, b=0.093, alpha=0.200
- E4_MODEL_B: a=0.910, b=0.027, alpha=0.200

Evidence:
- REGISTER_MODEL succeeded for E4_MODEL_A and E4_MODEL_B.
- ACTIVATE_MODEL succeeded for both runtime models.
- BIND_CONTROLLER_MODEL MPC <model> succeeded for both runtime models.
- MODEL_DEBUG confirmed active model coefficients:
  - E4_MODEL_A: A=895000, B=93000, ALPHA=200
  - E4_MODEL_B: A=910000, B=27000, ALPHA=200
- BINDING confirmed MPC-to-model binding:
  - MPC -> E4_MODEL_A
  - MPC -> E4_MODEL_B
- RUNTIME confirmed CTRL=MPC, MODEL=<active model>, MPC_BIND=<active model>, MODEL_IF=NATIVE_LINEAR_MODEL.
- Native MPC ran with CONTROL=1 and CTRL=1 for both models.
- Final SET_CONTROL OFF returned CONTROL=0 and DUTY=0.
- Final communication profile returned to COMMAND_SAFE.
- No ERR/WARN lines were observed.

Article-ready wording:
"The runtime model experiment validated that SDIO can update the plant model used by the native MPC path without rebuilding or reflashing the firmware. Two first-order models were registered at runtime, activated, and bound to the MPC controller. Runtime inspection confirmed the active model and MPC binding, and the controller operated with CTRL=1 under each model before returning to a safe state with CONTROL=0 and DUTY=0. This demonstrates runtime model-management capability within the current first-order model interface and MPC-oriented binding path."

Article limitation:
- The current runtime model interface supports first-order linear models.
- Controller-model binding is currently implemented for the MPC path, not for every uploaded controller type.
- E4 validates runtime deployment and binding behavior, not final plant-identification quality.

---

## E5 — Policy-driven Bundle Switching

Experiment folder:
- experiments/article_E5_policy_bundles/

Validated claim:
- C11: A host-side policy layer can select SDIO runtime bundles composed of controller choice, runtime model configuration, communication profile, target, and safe rollback behavior.

Status:
- PASS

Firmware baseline:
- Commit: 6ab00902567fe35e05fff0efe0fb61780ce3be9f

Policy scenarios:
- safe_baseline: PID selected, CONTROL=OFF, COMMAND_SAFE
- mpc_model_A: native MPC + E5_MODEL_A + NORMAL
- uploaded_smooth: uploaded smooth_duty controller + NORMAL
- uploaded_deadband: uploaded deadband controller + NORMAL
- uploaded_stiction: uploaded stiction_aware controller + NORMAL

Evidence:
- A policy command trace was saved for each scenario.
- safe_baseline reached CONTROL=0, DUTY=0, and COMMAND_SAFE.
- mpc_model_A registered and activated E5_MODEL_A.
- mpc_model_A confirmed MODEL=E5_MODEL_A and MPC_BIND=E5_MODEL_A.
- mpc_model_A ran with CTRL=1 and CONTROL=1.
- uploaded_smooth, uploaded_deadband, and uploaded_stiction uploaded WASM packages successfully.
- Uploaded scenarios showed READY=1 and VALID=1.
- Uploaded scenarios switched to MODE=3 / CTRL=UPLOADED_PID.
- Uploaded scenarios ran with CONTROL=1 and CTRL=3.
- Each motor-running scenario stopped with CONTROL=0 and DUTY=0.
- Final communication profile returned to COMMAND_SAFE.
- No ERR/WARN lines were observed.

Scenario counts:
- UPLOADED READY/VALID count: 48
- UPLOADED mode count: 25
- Native MPC model binding count: 2
- Controller switched count: 8
- Telemetry samples: 4696
- Prediction samples: 0, expected because E5 used NORMAL profile with prediction OFF.

Important wording constraints:
- Uploaded controllers use the current ABI controller_update(speed,target,prev_duty)->duty.
- Uploaded controllers do not directly receive runtime model parameters.
- The safe baseline policy disables actuation and applies COMMAND_SAFE, but it does not necessarily reset all runtime metadata to DEFAULT.
- E5 validates policy-driven runtime orchestration, not autonomous situation detection or optimal controller selection.

Article-ready wording:
"A host-side policy manager was used to apply scenario-specific SDIO runtime bundles. The evaluated scenarios included a safe non-actuating baseline, a native MPC bundle with a runtime-deployed model, and three uploaded-controller bundles using smooth-duty, deadband, and stiction-aware WASM controllers. The policy manager issued only runtime commands; no firmware rebuild or reflash was performed. Runtime inspection confirmed the selected controller/model/profile state for each scenario. The native MPC bundle operated with CTRL=1 and E5_MODEL_A bound to the MPC path, while the uploaded-controller bundles reached MODE=3 / CTRL=UPLOADED_PID and executed with CONTROL=1. Each scenario returned to CONTROL=0 and DUTY=0, and the final communication profile was COMMAND_SAFE."

Article limitation:
- E5 demonstrates policy-driven orchestration of predefined scenarios.
- It does not yet implement autonomous condition detection.
- Uploaded-controller scenarios do not use runtime model parameters directly under the current ABI.

---

## E6 — Two-node Distributed Prediction / DMPC-style Validation

Experiment folder:
- experiments/article_E6_distributed_prediction/

Validated claim:
- C10: SDIO supports two-node prediction exchange and DMPC-style distributed runtime operation using the DMPC communication profile.

Status:
- PASS

Firmware baseline:
- Commit: 6ab00902567fe35e05fff0efe0fb61780ce3be9f

Evidence:
- MCU41 and MCU42 topics were both visible before the experiment.
- Both nodes entered COMMAND_SAFE before the distributed test.
- Both nodes entered DMPC profile:
  - TELEMETRY=ON
  - EVENT=ON
  - PREDICTION=ON
  - DMPC=1
- MCU41 published prediction messages.
- MCU42 published prediction messages.
- MCU41 prediction samples: 7286
- MCU42 prediction samples: 7380
- MCU41 received MCU42 target through neighbor state:
  - NEIGHBOR_TARGET=60
  - N_TARGET=60
- MCU42 received MCU41 target through neighbor state:
  - NEIGHBOR_TARGET=70
  - N_TARGET=70
- During the optional motor run, both nodes operated with native MPC:
  - MCU41: CONTROL=1, CTRL=1
  - MCU42: CONTROL=1, CTRL=1
- MPC debug output showed DMPC=1 and nonzero neighbor terms during the motor run.
- Final SET_CONTROL OFF returned both nodes to CONTROL=0 and DUTY=0.
- Final communication profile returned to COMMAND_SAFE on both nodes.
- No ERR/WARN lines were observed.

Important interpretation:
- E6 validates distributed prediction exchange and DMPC-style runtime context integration.
- It does not prove optimal distributed MPC performance.
- MCU42 READY=0 VALID=0 in RUNTIME_MIN refers to uploaded WASM runtime readiness, not native MPC readiness.

Article-ready wording:
"The two-node distributed experiment validated the SDIO DMPC communication profile using MCU41 and MCU42. Both nodes entered the DMPC profile, enabling telemetry and prediction publication, and both published prediction streams. Runtime and MPC debug outputs confirmed cross-node neighbor reception: MCU41 observed MCU42's target as N_TARGET=60, while MCU42 observed MCU41's target as N_TARGET=70. During the optional motor run, both nodes operated with native MPC using CTRL=1 and CONTROL=1, and MPC debug outputs reported DMPC=1 with nonzero neighbor terms. The experiment concluded with both nodes returning to CONTROL=0, DUTY=0, and COMMAND_SAFE."

Article limitation:
- This experiment validates distributed prediction exchange and DMPC-style integration, not optimized distributed MPC performance.

---

## E7 — Infrastructure Overhead and Determinism

Experiment folder:
- experiments/article_E7_overhead_determinism/

Validated claim:
- C12: SDIO runtime reconfiguration, communication profiles, native MPC, uploaded WASM control, and DMPC-profile operation are feasible on the embedded target with observable runtime diagnostics.

Status:
- PASS

Firmware baseline:
- Commit: 6ab00902567fe35e05fff0efe0fb61780ce3be9f

Phases:
- safe_idle: COMMAND_SAFE, control OFF
- normal_mpc_off: NORMAL, MPC selected, control OFF
- normal_mpc_on: NORMAL, native MPC, control ON
- uploaded_smooth_on: NORMAL, uploaded smooth_duty WASM, control ON
- dmpc_profile_mpc_on: DMPC profile, native MPC, control ON
- final_safe_shutdown: COMMAND_SAFE, control OFF

Evidence:
- All 6 E7 phases appeared in the command trace.
- SHOW_PERF_STATS produced performance diagnostic output.
- SHOW_RECONFIG_STATS produced reconfiguration diagnostic output.
- Native MPC ran with CONTROL=1 and CTRL=1.
- Uploaded smooth_duty WASM ran with MODE=3 / CTRL=UPLOADED_PID and CONTROL=1 / CTRL=3.
- DMPC profile reached PROFILE=DMPC, PREDICTION=ON, DMPC=1.
- Final profile returned to COMMAND_SAFE.
- Final state returned to CONTROL=0 and DUTY=0.
- No ERR/WARN lines were observed.

Evidence counts:
- Commanded E7 phases: 6
- SHOW_PERF_STATS responses: 175
- SHOW_RECONFIG_STATS responses: 11
- Native MPC control-on samples: 8
- Uploaded control-on samples: 4
- Uploaded READY/VALID count: 37
- DMPC profile count: 2
- COMMAND_SAFE profile count: 3
- Telemetry samples: 4528
- Prediction samples: 1746

Representative timing observations:
- Native MPC control path under NORMAL: PERF_CTRL average approximately 1.88 ms.
- Native MPC package path under NORMAL: PERF_PKG average approximately 1.87 ms.
- Uploaded smooth_duty WASM control path: PERF_CTRL average approximately 40 us.
- Native MPC under DMPC profile: PERF_CTRL average approximately 1.93 ms and PERF_PKG average approximately 1.92 ms.
- Communication-profile reconfiguration latency was approximately 12.5–13.8 us in the reported RECONFIG lines.
- Control-thread average period was around 10–11.5 ms, with occasional larger observed maxima.

Important interpretation:
- E7 validates runtime feasibility and provides diagnostic overhead evidence.
- E7 does not prove formal hard real-time certification.
- Timing values should be reported as measured diagnostic observations under the current experimental setup.
- The uploaded smooth_duty controller is much simpler than native MPC, so its lower execution time should not be generalized to all uploaded controllers.

Article-ready wording:
"The infrastructure-overhead experiment exercised the SDIO node across safe, normal, native MPC, uploaded-WASM, and DMPC-profile phases. Runtime diagnostics confirmed that the node could switch profiles, execute native MPC, load and execute an uploaded WASM controller, enable prediction under the DMPC profile, and return to a safe non-actuating state. The diagnostic counters reported native MPC control-path execution on the order of milliseconds, uploaded smooth-controller execution on the order of tens of microseconds, and communication-profile reconfiguration latency on the order of tens of microseconds. These results characterize the runtime feasibility of the SDIO infrastructure on the embedded target, while not constituting formal hard real-time certification."
