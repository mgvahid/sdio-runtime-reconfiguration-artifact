# SDIO Article Results Package

## Working article story

SDIO is a runtime-configurable embedded control infrastructure for software-defined input/output nodes. On a Zephyr + micro-ROS STM32 platform, the system supports safe runtime switching of controller behavior, uploaded WASM controller execution, runtime first-order model management, MPC model binding, communication-profile switching, host-side policy bundle orchestration, and two-node prediction exchange.

The central article claim is not that SDIO supports arbitrary controllers, arbitrary models, or formally certified hard real-time behavior. The validated claim is more precise:

> SDIO enables runtime software-defined control, model, and communication reconfiguration on constrained MCU nodes within explicit, validated embedded boundaries.

---

## Experiment status

| Experiment | Status | Main validated capability |
|---|---:|---|
| E1 Safe Baseline | PASS | Safe non-actuating baseline and COMMAND_SAFE profile |
| E2 Runtime Controller Upgrade | PASS | Runtime uploaded WASM controller deployment and activation |
| E3 Controller Portfolio | PASS | Multiple ABI-compatible uploaded controllers |
| E4 Runtime Model Update and MPC Binding | PASS | Runtime first-order model registration, activation, and MPC binding |
| E5 Policy Bundle Switching | PASS | Host-side scenario bundles combining controller/profile/model actions |
| E6 Distributed Prediction | PASS | Two-node prediction exchange and DMPC-style runtime integration |
| E7 Overhead and Determinism | PASS | Runtime diagnostics and overhead characterization |

---

## Validated article claims

| Claim ID | Claim | Evidence | Wording strength |
|---|---|---|---|
| C1 | SDIO supports runtime configuration of embedded control nodes. | E1–E7 | Strong |
| C2 | SDIO starts and can remain in a non-actuating safe state. | E1 | Strong |
| C3 | SDIO can safely stop actuation after runtime changes. | E1, E2, E4, E5, E6, E7 | Strong |
| C4 | SDIO supports runtime controller switching. | E2, E3, E5, E7 | Strong |
| C5 | SDIO supports uploaded WASM controller execution. | E2, E3, E5, E7 | Strong |
| C6 | SDIO supports a bounded portfolio of ABI-compatible uploaded controllers. | E3 | Strong |
| C7 | SDIO supports runtime first-order model registration and activation. | E4 | Strong |
| C8 | SDIO supports MPC-oriented runtime controller-model binding. | E4, E5, E6, E7 | Strong |
| C9 | SDIO supports communication-profile switching. | E1, E5, E6, E7 | Strong |
| C10 | SDIO supports two-node prediction exchange. | E6 | Strong |
| C11 | SDIO supports host-side policy-driven runtime bundle switching. | E5 | Strong |
| C12 | SDIO provides runtime diagnostic overhead measurements. | E7 | Strong |
| C13 | SDIO runtime feasibility is demonstrated on STM32 + Zephyr + micro-ROS. | E1–E7 | Strong |

---

## Claims we must avoid

| Avoided claim | Correct wording |
|---|---|
| SDIO supports arbitrary uploaded controllers. | SDIO supports uploaded controllers compatible with the current ABI. |
| SDIO supports arbitrary plant models. | SDIO currently supports runtime first-order linear model parameters. |
| Uploaded controllers use runtime model parameters. | Uploaded controllers currently receive speed, target, and previous duty only. |
| SDIO implements optimal distributed MPC. | SDIO validates DMPC-style prediction exchange and neighbor-state integration. |
| E7 proves hard real-time guarantees. | E7 provides runtime diagnostic overhead evidence under the tested setup. |
| Safe baseline resets all runtime metadata. | Safe baseline disables actuation and applies COMMAND_SAFE, but does not necessarily reset all metadata. |
| Uploaded controller persistence after reset is validated. | Uploaded WASM packages are RAM-loaded in the validated workflow. |
| Communication behavior is arbitrary. | Communication behavior is selected from predefined runtime profiles. |

---

## Main result narrative

1. E1 establishes safety-first runtime configuration.
2. E2 shows that a controller can be uploaded and activated without firmware rebuild/reflash.
3. E3 generalizes E2 from one uploaded controller to a bounded portfolio of ABI-compatible controllers.
4. E4 adds runtime model management and MPC binding.
5. E5 combines controller/model/profile changes into policy-selected runtime bundles.
6. E6 extends the architecture to two-node prediction exchange under the DMPC profile.
7. E7 characterizes diagnostic overhead and runtime feasibility across safe, native MPC, uploaded WASM, and DMPC-profile operation.

---

## Main contribution candidates

1. A software-defined embedded control architecture for MCU-based IIoT nodes using Zephyr, micro-ROS, and WAMR.
2. A runtime controller deployment path using uploaded WASM packages and a constrained controller ABI.
3. A runtime first-order model-management and MPC-binding mechanism.
4. A communication-profile abstraction that switches telemetry, event, prediction, and DMPC behavior at runtime.
5. A host-side policy manager for composing controller, model, profile, target, and safety commands into runtime bundles.
6. A two-node prediction-exchange validation demonstrating DMPC-style runtime context integration.
7. An experimental validation campaign on STM32 hardware with safety, runtime switching, distributed prediction, and overhead diagnostics.

---

## Result tables to include in article

### Table 1 — Runtime capability validation

| Capability | Experiment | Result |
|---|---|---|
| Safe non-actuating baseline | E1 | PASS |
| Runtime uploaded controller | E2 | PASS |
| Uploaded controller portfolio | E3 | PASS |
| Runtime model update | E4 | PASS |
| MPC model binding | E4 | PASS |
| Policy bundle switching | E5 | PASS |
| Two-node prediction exchange | E6 | PASS |
| Runtime diagnostics | E7 | PASS |

### Table 2 — Uploaded controller portfolio

| Controller | Experiment | Result |
|---|---|---|
| smooth_duty | E3/E5/E7 | Uploaded, loaded, activated, executed |
| deadband | E3/E5 | Uploaded, loaded, activated, executed |
| stiction_aware | E3/E5 | Uploaded, loaded, activated, executed |
| rule_based | E3 | Uploaded, loaded, activated, executed |
| lookup_table | E3 | Uploaded, loaded, activated, executed |
| gain_scheduled | E3 | Uploaded, loaded, activated, executed |

### Table 3 — Runtime models

| Model | Coefficients | Used in | Result |
|---|---|---|---|
| E4_MODEL_A | a=0.895, b=0.093, alpha=0.200 | E4 | Registered, activated, bound to MPC |
| E4_MODEL_B | a=0.910, b=0.027, alpha=0.200 | E4 | Registered, activated, bound to MPC |
| E5_MODEL_A | a=0.895, b=0.093, alpha=0.200 | E5 | Registered, activated, bound to MPC |
| E6_M41 | a=0.895, b=0.093, alpha=0.200 | E6/E7 | Active MPC model on MCU41 |
| E6_M42 | a=0.895, b=0.093, alpha=0.200 | E6 | Active MPC model on MCU42 |

### Table 4 — E7 overhead observations

| Mode | Representative observation |
|---|---|
| Native MPC, NORMAL | PERF_CTRL approximately 1.88 ms |
| Native MPC package path, NORMAL | PERF_PKG approximately 1.87 ms |
| Uploaded smooth_duty | PERF_CTRL approximately 40 us |
| Native MPC, DMPC profile | PERF_CTRL approximately 1.93 ms |
| Communication profile reconfiguration | approximately 12.5–13.8 us |
| Control thread | average period around 10–11.5 ms with occasional larger maxima |

---

## Figure plan

| Figure | Purpose |
|---|---|
| Fig. 1 — SDIO concept diagram | Show host, ROS 2, micro-ROS, STM32 node, WAMR, controller/model/profile runtime layers |
| Fig. 2 — MCU firmware architecture | Show sensing, control service, comm service, runtime registry, uploaded WASM runtime, model registry |
| Fig. 3 — Runtime reconfiguration flow | Show command sequence for upload, verify, load, switch, run, stop |
| Fig. 4 — Policy bundle switching | Show E5 scenarios as controller/model/profile bundles |
| Fig. 5 — Two-node prediction exchange | Show MCU41/MCU42 prediction topics and neighbor context |
| Fig. 6 — Timing/overhead summary | Show E7 diagnostic timing comparison |

---

## Article limitations section

The current validation supports runtime software-defined behavior within explicit boundaries. The uploaded controller interface is intentionally constrained to the current ABI, controller_update(speed,target,prev_duty)->duty. Runtime model deployment is limited to first-order linear speed models, and controller-model binding is currently validated for the native MPC path. Uploaded WASM packages are loaded in RAM in the validated workflow. The DMPC experiment validates prediction exchange and neighbor-state integration, not optimized distributed MPC performance. The overhead experiment provides diagnostic timing observations under the tested setup, not formal hard real-time certification.

