# SDIO Article Tables v1

## Table 1 — Validation Campaign Summary

| Experiment | Purpose | Main validated capability | Result |
|---|---|---|---|
| E1 | Safe baseline | Non-actuating startup/configuration state and COMMAND_SAFE profile | PASS |
| E2 | Runtime controller upgrade | Uploaded WASM controller deployment and activation | PASS |
| E3 | Controller portfolio | Multiple ABI-compatible uploaded controllers | PASS |
| E4 | Runtime model update and MPC binding | First-order model registration, activation, and MPC binding | PASS |
| E5 | Policy bundle switching | Host-side scenario bundles for controller/model/profile orchestration | PASS |
| E6 | Distributed prediction | Two-node prediction exchange and DMPC-style neighbor-state integration | PASS |
| E7 | Overhead and diagnostics | Runtime timing/reconfiguration diagnostics across operating modes | PASS |

---

## Table 2 — SDIO Runtime Reconfiguration Primitives

| Runtime primitive | Example command(s) | Subsystem | Validated in | Boundary |
|---|---|---|---|---|
| Control enable/disable | SET_CONTROL ON/OFF | Safety / actuator gate | E1–E7 | Stop forces non-actuating state |
| Controller switching | SET_CONTROLLER PID/MPC/UPLOADED_PID | Controller registry | E2, E3, E5, E7 | Only registered controller modes |
| WASM package upload | BEGIN_PACKAGE, PACKAGE_HEX_CHUNK, END_PACKAGE | Package manager | E2, E3, E5, E7 | RAM-loaded validated workflow |
| Uploaded controller activation | LOAD_UPLOADED_PID_RUNTIME, SET_CONTROLLER UPLOADED_PID | WAMR runtime | E2, E3, E5, E7 | Current ABI only |
| Runtime model registration | REGISTER_MODEL | Model registry | E4, E5, E6 | First-order linear model |
| Runtime model activation | ACTIVATE_MODEL | Model registry | E4, E5, E6 | First-order linear model |
| MPC model binding | BIND_CONTROLLER_MODEL MPC <model> | MPC binding layer | E4, E5, E6, E7 | MPC-oriented binding |
| Communication profile switching | APPLY_COMM_PROFILE | Communication layer | E1, E5, E6, E7 | Predefined profiles |
| Policy bundle execution | Host-side policy sequence | Runtime orchestration | E5 | Declared scenario bundles |
| Distributed prediction | Prediction topics + DMPC profile | Multi-node runtime context | E6 | Prediction exchange, not optimized DMPC |

---

## Table 3 — Uploaded Controller Portfolio

| Controller | Behavior type | Validated in | Result |
|---|---|---|---|
| smooth_duty | Smooth duty adjustment | E3, E5, E7 | Uploaded, loaded, activated, executed |
| deadband | Error deadband behavior | E3, E5 | Uploaded, loaded, activated, executed |
| stiction_aware | Startup/stiction-aware duty behavior | E3, E5 | Uploaded, loaded, activated, executed |
| rule_based | Threshold/rule-based behavior | E3 | Uploaded, loaded, activated, executed |
| lookup_table | Target-bin lookup behavior | E3 | Uploaded, loaded, activated, executed |
| gain_scheduled | Target-dependent gain behavior | E3 | Uploaded, loaded, activated, executed |

---

## Table 4 — Runtime Model and MPC Binding Results

| Model | Coefficients | Used in | Binding target | Result |
|---|---|---|---|---|
| E4_MODEL_A | a=0.895, b=0.093, alpha=0.200 | E4 | MPC | Registered, activated, bound |
| E4_MODEL_B | a=0.910, b=0.027, alpha=0.200 | E4 | MPC | Registered, activated, bound |
| E5_MODEL_A | a=0.895, b=0.093, alpha=0.200 | E5 | MPC | Registered, activated, bound |
| E6_M41 | a=0.895, b=0.093, alpha=0.200 | E6/E7 | MPC on MCU41 | Active model for native MPC |
| E6_M42 | a=0.895, b=0.093, alpha=0.200 | E6 | MPC on MCU42 | Active model for native MPC |

---

## Table 5 — Communication Profiles

| Profile | Telemetry | Event | Prediction | DMPC flag | Main purpose |
|---|---|---|---|---|---|
| COMMAND_SAFE | OFF | ON | OFF | 0 | Safe command/status mode without telemetry/prediction load |
| NORMAL | ON | ON | OFF | 0 | Single-node runtime operation with telemetry |
| DMPC | ON | ON | ON | 1 | Distributed prediction exchange and DMPC-style context |

---

## Table 6 — Distributed Prediction Evidence

| Evidence item | MCU41 | MCU42 | Interpretation |
|---|---|---|---|
| Topics visible | yes | yes | Both nodes online |
| DMPC profile active | yes | yes | Prediction and DMPC runtime enabled |
| Prediction samples | 7286 | 7380 | Both nodes published prediction streams |
| Neighbor target received | N_TARGET=60 | N_TARGET=70 | Cross-node runtime context updated |
| Control-on MPC samples | 5 | 5 | Both nodes ran native MPC |
| Final safe state | CONTROL=0, DUTY=0 | CONTROL=0, DUTY=0 | Both nodes stopped safely |
| ERR/WARN | none | none | No critical runtime errors observed |

---

## Table 7 — E7 Runtime Diagnostic Observations

| Phase / mode | Representative observation | Interpretation |
|---|---|---|
| Safe idle | Control-thread average around 10 ms | Baseline periodic service remains active |
| Normal MPC on | PERF_CTRL approx. 1.88 ms | Native MPC control-path diagnostic timing |
| Normal MPC package path | PERF_PKG approx. 1.87 ms | Native MPC package execution timing |
| Uploaded smooth_duty | PERF_CTRL approx. 40 us | Simple uploaded WASM controller is lightweight |
| DMPC profile MPC on | PERF_CTRL approx. 1.93 ms | MPC remains feasible with DMPC profile enabled |
| Profile reconfiguration | approx. 12.5–13.8 us | Runtime profile switching diagnostic latency |
| Final safe shutdown | CONTROL=0, DUTY=0, COMMAND_SAFE | Safe return after overhead campaign |

---

## Table 8 — Validated Boundaries and Limitations

| Topic | Validated capability | Boundary / limitation | Future extension |
|---|---|---|---|
| Uploaded controllers | ABI-compatible WASM controllers | Current ABI: speed, target, previous duty | Richer state/model/neighbor-aware ABI |
| Runtime models | First-order linear models | No arbitrary nonlinear/high-order model upload | Higher-order and nonlinear model registry |
| MPC binding | MPC-oriented model binding | Not validated for every controller type | General controller-model binding interface |
| Distributed prediction | Two-node prediction exchange | Not optimized distributed MPC | Full distributed MPC optimization |
| Timing | Runtime diagnostic observations | Not formal hard real-time proof | Schedulability/timing certification |
| Persistence | Runtime RAM-loaded uploaded package workflow | Uploaded WASM persistence not validated | Persistent package storage and restore |
| Policy manager | Declared scenario bundles | Not autonomous decision-making | Condition-triggered policies |
| Communication profiles | Predefined runtime profiles | Not arbitrary runtime QoS/topic generation | Dynamic profile synthesis |

