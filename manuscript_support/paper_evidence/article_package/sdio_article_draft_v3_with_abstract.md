# SDIO: Runtime Software-Defined Control, Model, and Communication Reconfiguration on micro-ROS Embedded Nodes

## Abstract

Embedded control nodes commonly require firmware modification, rebuilding, and reflashing when controller logic, plant-model assumptions, or communication behavior must be changed after deployment. This workflow limits rapid experimentation, digital-twin synchronization, and distributed-control development on constrained microcontroller platforms. This article presents SDIO, a runtime software-defined input/output infrastructure for embedded control nodes implemented on STM32 Nucleo hardware using Zephyr RTOS, micro-ROS communication, and WebAssembly Micro Runtime execution. SDIO keeps a fixed safety-aware firmware skeleton on the microcontroller while exposing runtime mechanisms for controller selection, uploaded WebAssembly controller execution, first-order model registration, MPC-oriented model binding, communication-profile switching, host-side policy-bundle orchestration, and two-node prediction exchange. The infrastructure was validated through seven hardware experiments covering safe non-actuating operation, runtime uploaded-controller deployment, a portfolio of ABI-compatible uploaded controllers, runtime model update and MPC binding, policy-driven bundle switching, distributed prediction exchange, and runtime diagnostic overhead characterization. The results show that SDIO enables runtime software-defined control, model, communication, and distributed-prediction reconfiguration without firmware rebuild or reflash within explicit embedded boundaries. These boundaries include a constrained uploaded-controller ABI, first-order runtime models, native-MPC model binding, diagnostic timing observations rather than formal hard real-time proof, and distributed prediction exchange rather than optimized distributed MPC.

## Keywords

Software-defined control; micro-ROS; Zephyr RTOS; WebAssembly; WAMR; runtime reconfiguration; embedded control; distributed prediction; model predictive control; IIoT.

---

# 1. Introduction

Embedded control nodes used in industrial automation, robotics, and IIoT applications are commonly deployed as firmware images in which sensing, actuation, controller logic, model assumptions, and communication behavior are tightly coupled. This design is robust and efficient, but it makes post-deployment adaptation difficult. Updating the controller, changing a plant model, modifying communication behavior, or testing a distributed-control configuration often requires modifying source code, rebuilding the firmware, and reflashing the microcontroller.

This firmware-centric workflow is limiting for systems that must support rapid experimentation, digital-twin synchronization, distributed control, and field-level adaptation. In such systems, it is useful to treat the embedded node not only as a fixed actuator or sensor endpoint, but as a runtime-configurable input/output element whose behavior can be changed through validated software-defined interfaces.

This article introduces SDIO, a software-defined input/output infrastructure for runtime-reconfigurable embedded control nodes. SDIO is implemented on STM32 Nucleo microcontroller nodes using Zephyr RTOS, micro-ROS communication, and a WebAssembly Micro Runtime execution path for uploaded controllers. The core idea is to keep a fixed, safety-aware firmware skeleton on the microcontroller while exposing runtime mechanisms for controller selection, uploaded controller execution, runtime model management, communication-profile switching, policy-bundle orchestration, and two-node prediction exchange.

The central claim of this work is deliberately bounded. SDIO does not claim arbitrary controller execution, arbitrary model deployment, optimized distributed MPC, or formal hard real-time certification. Instead, the contribution is a validated embedded infrastructure that enables runtime software-defined control, model, communication, and distributed-prediction reconfiguration within explicit embedded boundaries.

The proposed architecture was validated through seven experiments on STM32-based SDIO nodes. The experiments cover safe non-actuating operation, runtime uploaded-controller deployment, a portfolio of ABI-compatible uploaded controllers, runtime first-order model registration and MPC binding, policy-driven bundle switching, two-node prediction exchange, and runtime diagnostic overhead characterization.

The contributions of this article are:

1. A software-defined embedded control-node architecture integrating Zephyr, micro-ROS, WAMR, controller registries, model registries, communication profiles, and safety states.

2. A runtime control/model reconfiguration workflow supporting native controller switching, ABI-compatible uploaded WebAssembly controllers, first-order runtime model registration, and MPC-oriented model binding without firmware rebuild or reflash.

3. A policy and distributed-operation layer supporting host-side runtime bundle orchestration and two-node prediction exchange for DMPC-style neighbor-state integration.

4. A hardware validation campaign on STM32 Nucleo nodes covering safe baseline behavior, uploaded controller execution, controller portfolio support, runtime model binding, policy switching, two-node prediction exchange, and runtime overhead diagnostics.

The remainder of the article is organized as follows. Section 2 will later position the work with respect to related research. Section 3 presents the SDIO architecture. Section 4 describes the runtime reconfiguration workflows. Section 5 summarizes the experimental setup. Section 6 presents the validation results. Section 7 discusses the implications and limitations of the infrastructure, and Section 8 concludes the article.


---

# 2. Background and Related Work

This section is intentionally deferred until after the first technical draft. It will later position SDIO with respect to ROS 2 and micro-ROS for embedded systems, runtime reconfiguration in embedded and industrial control, WebAssembly and WAMR on constrained devices, MPC and distributed MPC, and digital-twin-oriented runtime synchronization.

No final literature claims are made in this version of the draft.

---

# 3. SDIO Architecture

## 3.1 System Overview

SDIO is designed as a runtime-configurable embedded control infrastructure. The host side runs ROS 2 tools, experiment scripts, and policy logic. The microcontroller side runs a Zephyr-based firmware image that exposes runtime configuration through micro-ROS topics. The firmware image remains fixed during the experiments, while runtime commands configure the selected controller, uploaded controller package, plant model, communication profile, and distributed-prediction behavior.

The high-level system consists of a ROS 2 host, a micro-ROS Agent, one or more STM32 Nucleo SDIO nodes, and a motor/encoder plant. The host sends runtime commands to the SDIO node through the configuration-command topic. The node returns status through event messages and, depending on the selected communication profile, may also publish telemetry and prediction messages.



![Fig. 1 — SDIO System Concept](figures/fig1_sdio_system_concept.svg)

**Fig. 1 — SDIO System Concept.** SDIO system concept. Runtime commands from the ROS 2 host configure controller, model, communication, and distributed prediction behavior on a Zephyr/micro-ROS STM32 node without firmware rebuild or reflash. The node keeps a fixed safe firmware skeleton while exposing runtime-selectable controller, model, communication-profile, and uploaded-WASM layers.


The SDIO node contains a fixed safety-aware runtime skeleton. This skeleton includes sensing, actuator output, command parsing, controller selection, runtime model handling, uploaded WebAssembly controller support, communication-profile management, and safety gating. Runtime flexibility is therefore introduced above a stable embedded base rather than by changing the firmware image for every controller or model update.

## 3.2 MCU Firmware Architecture

The MCU firmware separates sensing, runtime state, controller execution, model management, communication, and safety behavior. The sensing path reads encoder information and updates measured and filtered speed values. These values are stored in the runtime context together with target speed, duty command, selected controller mode, active model information, neighbor prediction data, and communication-profile state.



![Fig. 2 — SDIO MCU Firmware Architecture](figures/fig2_mcu_firmware_architecture.svg)

**Fig. 2 — SDIO MCU Firmware Architecture.** SDIO MCU firmware architecture. The firmware separates sensing, runtime context, controller selection, model management, uploaded WASM execution, communication services, and safety gating. The actuator output is guarded by a safety gate, so disabling control forces the duty command to zero independently of the selected runtime controller.


The control service selects the active controller from the controller registry. The validated controller modes include native PID, native MPC, and uploaded WebAssembly control through the UPLOADED_PID mode. Native controllers are compiled into the firmware, while uploaded controllers are transferred at runtime, validated, loaded by WAMR, and invoked through a fixed ABI.

The safety gate is placed between the controller output and the actuator. If control is disabled, the output duty is forced to zero independently of the selected controller. This design allows runtime configuration and inspection to occur while the actuator remains in a non-actuating state.


## 3.3 Controller Registry

The controller registry provides a runtime abstraction over the available control modes. In the validated firmware, the main modes are PID, MPC, and UPLOADED_PID. Runtime commands can request a controller change, and the control service applies the requested mode if the target controller is available and valid.

Native PID and native MPC are compiled into the firmware. The uploaded-controller path is available only after a valid WebAssembly package has been uploaded, loaded, and checked by the runtime. This prevents switching to an uploaded controller when the uploaded runtime is not ready.

The registry therefore separates controller selection from firmware deployment. A new controller behavior can be tested through the uploaded-controller path without modifying the fixed firmware skeleton, provided that the uploaded controller satisfies the validated ABI.

## 3.4 Uploaded WebAssembly Controller Runtime

The uploaded-controller mechanism allows a controller package to be transferred to the MCU at runtime. The host sends package metadata, chunked package bytes, and an end-of-package command. The node checks the received size and checksum, stores the validated package in RAM, loads it through WAMR, and checks for the expected exported function.

The current uploaded-controller ABI is:

```c
int controller_update(int speed, int target, int prev_duty);
```

The function returns a duty command that is clamped by the firmware before actuation. This ABI is intentionally constrained. It validates runtime uploaded-controller execution, but it does not provide arbitrary state access, direct runtime model access, or neighbor-prediction access to the uploaded controller.

This design gives SDIO a controlled runtime extensibility mechanism. Uploaded controller behavior can be changed without firmware rebuild or reflash, while the firmware still controls validation, controller selection, duty clamping, and safe stop behavior.

## 3.5 Runtime Model Registry and MPC Binding

SDIO includes a runtime model registry for first-order linear speed models of the form v(k+1) = a v(k) + b u(k).

A model entry contains a name, coefficients, and filter parameter information. Runtime commands can register and activate model entries. The native MPC path can then be bound to a selected runtime model.

This mechanism supports runtime model update and MPC-oriented model binding without firmware rebuild or reflash. The validated model interface is intentionally limited to first-order linear models. Higher-order, nonlinear, neural, or arbitrary model deployment is outside the current validated boundary.

The model registry and MPC binding layer are important because they separate controller logic from the plant model used by the controller. This enables the host to update the model used by the native MPC path after identification or calibration, while keeping the same firmware image on the embedded node.

## 3.6 Communication Profiles

Communication behavior is controlled through predefined runtime profiles. The validated profiles are COMMAND_SAFE, NORMAL, and DMPC.



## Table 1 — Communication Profiles

| Profile | Telemetry | Event | Prediction | DMPC flag | Main purpose |
|---|---|---|---|---|---|
| COMMAND_SAFE | OFF | ON | OFF | 0 | Safe command/status mode without telemetry/prediction load |
| NORMAL | ON | ON | OFF | 0 | Single-node runtime operation with telemetry |
| DMPC | ON | ON | ON | 1 | Distributed prediction exchange and DMPC-style context |

---


COMMAND_SAFE disables telemetry and prediction while keeping event/status communication available. NORMAL enables telemetry for single-node runtime operation. DMPC enables telemetry, prediction publication, and the DMPC runtime flag used for distributed prediction exchange.

These profiles allow the host to switch communication behavior at runtime without changing firmware. The profile mechanism is not an arbitrary runtime topic or QoS generator; it selects from predefined validated profiles. This boundary is important because it keeps the embedded communication behavior predictable while still allowing runtime adaptation between safe, normal, and distributed modes.

## 3.7 Safety Behavior

Safety behavior is central to SDIO. The firmware supports runtime configuration while the actuator remains disabled. The control-enable state is separate from controller selection, model activation, package upload, and communication-profile changes. Therefore, a controller or model can be configured before motor actuation begins.

When control is disabled, the actuator duty is forced to zero. This behavior was repeatedly used in the validation campaign after controller switching, model binding, policy-bundle execution, distributed prediction operation, and overhead measurement. The safety design ensures that runtime flexibility does not require uncontrolled actuator behavior during configuration.

The safety behavior is also used as a rollback mechanism. After each runtime scenario, the host can issue a stop command and inspect the node state to confirm that CONTROL=0 and DUTY=0. In the validated experiments, this safe-stop behavior was used consistently as the final state of each runtime operation.


---

# 4. Runtime Reconfiguration Workflows

## 4.1 Runtime Command Interface

SDIO exposes runtime behavior through a micro-ROS command topic. Commands are encoded as string messages and interpreted by the embedded node. The same interface is used for safety commands, controller switching, package upload, runtime model management, communication-profile selection, policy execution, diagnostics, and distributed-prediction configuration.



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


The event topic provides status replies and runtime diagnostics. Depending on the active communication profile, the node may also publish telemetry and prediction streams. This command/event structure allows the host to configure the embedded node at runtime while keeping the firmware image fixed.

## 4.2 Uploaded Controller Workflow

The uploaded-controller workflow begins with a package declaration containing the package name, size, and checksum. The host then sends the WebAssembly binary as hexadecimal chunks. After all chunks have been received, the node validates the uploaded package and marks it as available.



![Fig. 3 — Runtime Uploaded Controller Workflow](figures/fig3_uploaded_controller_workflow.svg)

**Fig. 3 — Runtime Uploaded Controller Workflow.** Runtime uploaded-controller workflow. An ABI-compatible WASM controller package is transferred through the micro-ROS command interface, validated by size and checksum, loaded into WAMR, checked for a valid controller_update export, selected as UPLOADED_PID, executed during control operation, and safely stopped by disabling control.


The host then requests WAMR loading and runtime validation. If the uploaded module is instantiated correctly and the expected controller_update export is found, the uploaded runtime becomes valid. The host can then switch the active controller to UPLOADED_PID and enable control. At shutdown, SET_CONTROL OFF returns the node to a non-actuating state.

This workflow validates runtime controller deployment without firmware rebuild or reflash, but only for controllers that match the current uploaded-controller ABI.

## 4.3 Runtime Model and MPC Binding Workflow

The runtime model workflow begins with model registration. The host sends a model name and first-order coefficients. The model can then be activated and bound to the native MPC controller.



![Fig. 4 — Runtime Model Registration and MPC Binding Workflow](figures/fig4_model_mpc_binding_workflow.svg)

**Fig. 4 — Runtime Model Registration and MPC Binding Workflow.** Runtime model-management and MPC-binding workflow. First-order model parameters are registered and activated at runtime, then bound to the native MPC path. The workflow enables model updates without firmware rebuild or reflash, while remaining limited to the validated first-order model interface and MPC-oriented binding path.


After binding, the MPC path uses the selected runtime model. The host can inspect the active model and binding state before enabling control. The workflow enables runtime model changes without firmware rebuild or reflash, while remaining limited to the validated first-order model interface and native MPC binding path.

## 4.4 Policy Bundle Switching Workflow

The policy-bundle workflow composes lower-level runtime commands into scenario-level actions. A host-side policy manager applies declared bundles that may include controller selection, model activation, uploaded package loading, communication-profile selection, target setting, runtime inspection, control enable, and safe stop.



![Fig. 5 — Policy Bundle Switching](figures/fig5_policy_bundle_switching.svg)

**Fig. 5 — Policy Bundle Switching.** Policy-bundle switching. The host-side policy manager applies declared scenario bundles that combine controller selection, model or uploaded-package configuration, communication profile selection, target setting, runtime inspection, and safe rollback. The validated bundles include a safe baseline, native MPC with a runtime model, and three uploaded-controller scenarios.


The validated bundles include a safe baseline, native MPC with a runtime model, and uploaded-controller scenarios using smooth-duty, deadband, and stiction-aware controllers. This validates scenario-level runtime orchestration. The current policy manager applies declared scenarios; it is not an autonomous decision-making layer.

## 4.5 Distributed Prediction Workflow

The distributed-prediction workflow uses the DMPC communication profile. In this profile, each node publishes prediction messages and subscribes to the prediction stream of the other node. Received prediction messages update the runtime neighbor context.



![Fig. 6 — Two-node Prediction Exchange](figures/fig6_two_node_prediction_exchange.svg)

**Fig. 6 — Two-node Prediction Exchange.** Two-node prediction exchange under the DMPC profile. MCU41 and MCU42 both enable prediction publication and update their runtime neighbor context from the other node's prediction stream. The experiment validates prediction exchange and DMPC-style neighbor-state integration, not optimized distributed MPC performance.


The two-node validation used MCU41 and MCU42 with different targets. Each node published prediction messages and observed the target of the other node through the neighbor context. This validates prediction exchange and DMPC-style neighbor-state integration, but not optimized distributed MPC performance.


---

# 5. Experimental Setup

## 5.1 Hardware Platform

The validation was performed on STM32 Nucleo-based SDIO nodes connected to motor/encoder hardware. The experiments used a primary node, MCU41, and the distributed-prediction experiment used two nodes, MCU41 and MCU42. The motor/encoder plant provided a physical closed-loop control target for validating runtime controller execution, model binding, communication behavior, and safe actuation shutdown.

The hardware setup was intentionally modest. The objective was not to demonstrate high-performance motor control, but to validate whether runtime controller, model, communication, and distributed-prediction reconfiguration can be performed on constrained MCU-class hardware while preserving safe actuator behavior.

## 5.2 Firmware and Software Stack

The embedded firmware was implemented with Zephyr RTOS and micro-ROS. The host side used ROS 2 tools and experiment scripts to send commands, collect event logs, record telemetry, and observe prediction streams. WAMR was used to instantiate and execute uploaded WebAssembly controllers on the MCU.

The same firmware baseline was used across the article validation campaign. Runtime changes were performed through the SDIO command interface rather than by rebuilding or reflashing the firmware for each experiment.

The validated runtime mechanisms included controller switching, uploaded WASM package transfer, uploaded controller activation, first-order runtime model registration, MPC model binding, communication-profile switching, policy-bundle execution, two-node prediction exchange, and diagnostic timing inspection.

## 5.3 Experiment Campaign



## Table 3 — Validation Campaign Summary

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


The validation campaign consisted of seven experiments. E1 validated the safe baseline. E2 validated runtime uploaded-controller deployment. E3 extended this to a portfolio of ABI-compatible uploaded controllers. E4 validated runtime model registration and MPC binding. E5 validated policy-bundle switching. E6 validated two-node prediction exchange under the DMPC profile. E7 measured runtime diagnostic overhead across safe, native MPC, uploaded-controller, and DMPC-profile operation.

The campaign was designed to build evidence incrementally. Safety was validated first, followed by uploaded controller execution, uploaded-controller generality under the ABI, runtime model management, policy orchestration, distributed prediction exchange, and finally runtime diagnostic overhead.

## 5.4 Logging and Safety Procedure

Each experiment collected command traces, event logs, and, when enabled by the active communication profile, telemetry and prediction logs. Runtime inspection commands were used to confirm controller mode, uploaded runtime validity, model state, communication profile, control-enable state, and duty output.

A safe-stop procedure was applied after each runtime operation. The host issued SET_CONTROL OFF, and the node was inspected to confirm that CONTROL=0 and DUTY=0. COMMAND_SAFE was used as the final communication profile for safe non-actuating operation.

This logging procedure allows the results to be interpreted as infrastructure validation evidence. The logs confirm runtime state transitions, command acceptance, controller execution mode, model/profile state, prediction exchange, diagnostic timing output, and final safe shutdown.


---

# 6. Results

The validation campaign evaluates SDIO as a runtime reconfiguration infrastructure rather than as a motor-control performance benchmark. Each experiment verifies a specific infrastructure capability and ends with an explicit safe-stop condition. The results are therefore interpreted in terms of runtime configurability, safe actuation control, uploaded-controller execution, model/profile management, distributed prediction exchange, and diagnostic overhead.

## 6.1 E1: Safe Baseline

E1 validated the safe non-actuating baseline. The node was placed in the COMMAND_SAFE profile with control disabled. Runtime inspection confirmed that the actuator remained disabled with CONTROL=0 and DUTY=0. The communication profile disabled telemetry and prediction while keeping event/status communication available.

This result establishes the safety-first baseline used by the rest of the campaign. Runtime configuration can be performed while the actuator remains non-actuating, and the host can inspect the node state before enabling control. E1 therefore validates the baseline condition for safe runtime reconfiguration.

Validated capability: safe non-actuating state and COMMAND_SAFE profile.

Result: PASS.

## 6.2 E2: Runtime Controller Upgrade

E2 validated runtime controller deployment through the uploaded WebAssembly path. The node was first operated with a native controller baseline. A WASM controller package was then uploaded through the micro-ROS command interface, checked by size and checksum, loaded by WAMR, validated as an uploaded runtime, and selected as UPLOADED_PID without rebuilding or reflashing the firmware.

Runtime inspection confirmed the uploaded-controller mode, and the motor was operated with the uploaded controller active. The experiment ended with SET_CONTROL OFF, after which the node returned to CONTROL=0 and DUTY=0.

This result validates the main SDIO controller-upgrade workflow. The important point is not that the uploaded controller is globally superior to the native controller, but that controller behavior can be replaced at runtime through a validated embedded interface.

Validated capability: runtime uploaded-controller deployment and activation.

Result: PASS.

## 6.3 E3: Uploaded Controller Portfolio

E3 evaluated whether the uploaded-controller mechanism was tied to a single controller artifact. Six ABI-compatible uploaded controllers were generated and tested: smooth_duty, deadband, stiction_aware, rule_based, lookup_table, and gain_scheduled.



## Table 4 — Uploaded Controller Portfolio

| Controller | Behavior type | Validated in | Result |
|---|---|---|---|
| smooth_duty | Smooth duty adjustment | E3, E5, E7 | Uploaded, loaded, activated, executed |
| deadband | Error deadband behavior | E3, E5 | Uploaded, loaded, activated, executed |
| stiction_aware | Startup/stiction-aware duty behavior | E3, E5 | Uploaded, loaded, activated, executed |
| rule_based | Threshold/rule-based behavior | E3 | Uploaded, loaded, activated, executed |
| lookup_table | Target-bin lookup behavior | E3 | Uploaded, loaded, activated, executed |
| gain_scheduled | Target-dependent gain behavior | E3 | Uploaded, loaded, activated, executed |

---


All six controllers were uploaded, validated, loaded, selected as UPLOADED_PID, executed during motor operation, and stopped safely. This generalizes E2 from one uploaded controller to a bounded portfolio of controllers that share the same uploaded-controller ABI.

The result should be interpreted within the ABI boundary. E3 does not prove arbitrary controller support. It proves that multiple controllers compatible with controller_update(speed,target,prev_duty)->duty can be deployed and executed through the same runtime upload path.

Validated capability: bounded portfolio of ABI-compatible uploaded controllers.

Result: PASS.


## 6.4 E4: Runtime Model Update and MPC Binding

E4 validated runtime model registration, activation, and binding to the native MPC path. Two first-order model configurations were registered at runtime, activated, and bound to the MPC controller. Runtime inspection confirmed the active model name, model coefficients, and MPC binding state before control operation.



## Table 5 — Runtime Model and MPC Binding Results

| Model | Coefficients | Used in | Binding target | Result |
|---|---|---|---|---|
| E4_MODEL_A | a=0.895, b=0.093, alpha=0.200 | E4 | MPC | Registered, activated, bound |
| E4_MODEL_B | a=0.910, b=0.027, alpha=0.200 | E4 | MPC | Registered, activated, bound |
| E5_MODEL_A | a=0.895, b=0.093, alpha=0.200 | E5 | MPC | Registered, activated, bound |
| E6_M41 | a=0.895, b=0.093, alpha=0.200 | E6/E7 | MPC on MCU41 | Active model for native MPC |
| E6_M42 | a=0.895, b=0.093, alpha=0.200 | E6 | MPC on MCU42 | Active model for native MPC |

---


The node was then operated with the native MPC controller using the selected runtime model. After each model/binding configuration, the experiment ended with a safe stop, confirming CONTROL=0 and DUTY=0.

This result validates that SDIO can update the plant model used by the native MPC path without firmware rebuild or reflash. The claim is limited to the validated first-order linear model interface and MPC-oriented binding path.

Validated capability: runtime first-order model registration, activation, and MPC binding.

Result: PASS.

## 6.5 E5: Policy Bundle Switching

E5 validated host-side policy-bundle switching. Instead of issuing isolated commands manually, the host applied declared scenario bundles. The validated bundles included a safe baseline, a native MPC scenario with a runtime model, and three uploaded-controller scenarios using smooth-duty, deadband, and stiction-aware controllers.

Each bundle combined runtime actions such as controller selection, model activation or uploaded-package loading, communication-profile selection, target setting, runtime inspection, control enable, and safe stop.

This result demonstrates that SDIO runtime primitives can be composed into scenario-level policies. The current policy layer applies declared scenarios; it does not autonomously infer or optimize policies.

Validated capability: policy-driven runtime bundle orchestration.

Result: PASS.

## 6.6 E6: Two-node Distributed Prediction

E6 validated two-node prediction exchange under the DMPC communication profile. MCU41 and MCU42 were both placed in the DMPC profile, enabling telemetry, event, prediction publication, and the DMPC runtime flag. Both nodes used the native MPC path with runtime model bindings.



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


The experiment confirmed that both nodes published prediction streams and updated their runtime neighbor context using the other node's prediction messages. MCU41 observed MCU42's target through the neighbor context, and MCU42 observed MCU41's target through the corresponding neighbor context. Both nodes were operated with native MPC and then returned to CONTROL=0 and DUTY=0.

This result validates distributed prediction exchange and DMPC-style neighbor-state integration. It does not claim optimized distributed MPC performance.

Validated capability: two-node prediction exchange and neighbor-context update.

Result: PASS.

## 6.7 E7: Runtime Overhead and Diagnostics

E7 characterized runtime diagnostic overhead across safe, native MPC, uploaded-controller, and DMPC-profile operation. The experiment exercised six phases: safe idle, normal MPC with control disabled, normal MPC with control enabled, uploaded smooth-duty control, DMPC-profile MPC operation, and final safe shutdown.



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




![Fig. 7 — Runtime Diagnostic Timing Summary](figures/fig7_runtime_diagnostic_timing_summary.svg)

**Fig. 7 — Runtime Diagnostic Timing Summary.** Runtime diagnostic timing observations from E7. The chart compares representative firmware-reported timing values for communication-profile reconfiguration, uploaded smooth-controller execution, native MPC execution under NORMAL and DMPC profiles, and the control-thread period. Values are diagnostic observations under the tested setup and are not formal hard real-time guarantees.


Runtime diagnostics confirmed that SHOW_PERF_STATS and SHOW_RECONFIG_STATS produced timing and reconfiguration information. Native MPC operation produced control-path diagnostic timings on the order of milliseconds. The uploaded smooth-duty controller produced diagnostic control-path timing on the order of tens of microseconds. Communication-profile reconfiguration was reported on the order of tens of microseconds. The control service period was observed around the 10 ms range, with occasional larger maxima.

The experiment ended in COMMAND_SAFE with CONTROL=0 and DUTY=0, and no ERR/WARN lines were observed in the clean repeat. These timing values are diagnostic observations under the tested setup, not formal hard real-time guarantees.

Validated capability: runtime diagnostic overhead characterization and safe shutdown after mixed runtime modes.

Result: PASS.


---

# 7. Discussion

## 7.1 What SDIO Enables

The validation campaign shows that SDIO enables runtime reconfiguration at several layers of an embedded control node. Controller behavior can be changed through native controller switching or through uploaded ABI-compatible WebAssembly controllers. Model parameters can be registered and bound to the native MPC path. Communication behavior can be changed through predefined profiles. Scenario-level runtime behavior can be composed through host-side policy bundles. Distributed prediction exchange can be enabled through the DMPC profile.

The main value of SDIO is therefore architectural. It separates the fixed embedded firmware skeleton from runtime-selectable control, model, communication, and distributed-prediction behavior. This reduces dependence on firmware rebuild/reflash cycles during experimentation and provides a structured path for field-level adaptation.

## 7.2 Runtime Flexibility versus Embedded Boundaries

The SDIO design intentionally limits runtime flexibility to validated embedded interfaces. Uploaded controllers must match the current controller_update(speed,target,prev_duty)->duty ABI. Runtime model deployment is limited to first-order linear speed models. Communication behavior is selected from predefined profiles. MPC model binding is validated for the native MPC path.

These boundaries are not only limitations; they are part of the safety and predictability strategy. The firmware remains responsible for package validation, controller selection, duty clamping, profile selection, and safe stop behavior. Runtime flexibility is introduced without giving uploaded code unrestricted access to the embedded system.

## 7.3 Safety-first Runtime Design

The experiments repeatedly confirm that runtime configuration can be separated from actuator enablement. Controller upload, controller selection, model registration, model binding, communication-profile switching, policy-bundle execution, and distributed-prediction setup can all be performed while control is disabled.

The safety gate forces DUTY=0 when CONTROL=0. This property is essential for a runtime-reconfigurable embedded control system, because it allows the host to inspect and modify runtime state before enabling actuation. The same mechanism also provides a simple rollback path after each scenario.

## 7.4 Uploaded WebAssembly Controllers

The uploaded WebAssembly path provides a practical mechanism for changing controller behavior without reflashing the MCU. E2 validates the workflow with one uploaded controller, while E3 validates a portfolio of six ABI-compatible uploaded controllers. E5 and E7 further reuse the uploaded-controller path inside policy-bundle and overhead experiments.

However, the uploaded-controller mechanism should be interpreted carefully. The current ABI exposes speed, target, and previous duty to the uploaded function. It does not expose the full runtime context, runtime model parameters, communication state, or neighbor prediction data. Therefore, the current uploaded-controller mechanism is best understood as a bounded low-level control extension point rather than a general arbitrary controller platform.

## 7.5 Runtime Model and Communication Management

Runtime model management allows the host to update the first-order model used by the native MPC path. This is useful in workflows where a model is identified or calibrated outside the MCU and then deployed back to the embedded node. The model-registry and MPC-binding mechanism therefore provides a bridge between off-board model identification and embedded control execution.

Communication profiles provide a similar abstraction for runtime communication behavior. COMMAND_SAFE reduces communication load while preserving status/event communication. NORMAL supports single-node telemetry operation. DMPC enables prediction publication and distributed runtime context. This profile-based design avoids arbitrary runtime topic construction while still supporting useful operating modes.

## 7.6 Distributed Prediction and DMPC-style Integration

E6 demonstrates that two SDIO nodes can exchange prediction streams and update neighbor context at runtime. This is an important step toward distributed control and digital-twin-oriented synchronization because each node can observe runtime information from another embedded node.

The result should not be overstated. The experiment validates prediction exchange, neighbor-target reception, DMPC-profile activation, and native MPC operation with distributed context. It does not prove optimized distributed MPC performance or convergence properties. Those require a future control-design and optimization layer above the communication/runtime infrastructure validated here.

## 7.7 Timing and Overhead Interpretation

E7 provides firmware-reported diagnostic timing observations across safe operation, native MPC, uploaded WebAssembly control, and DMPC-profile operation. The diagnostic values show that the infrastructure can execute the tested runtime modes on the embedded target and return to safe shutdown afterward.

These timing results should be interpreted as feasibility and overhead characterization, not as formal hard real-time certification. A formal real-time claim would require a separate schedulability analysis, worst-case execution-time analysis, and controlled timing methodology. The current result is still useful because it shows the relative diagnostic cost of the validated runtime paths under the tested setup.

## 7.8 Limitations and Threats to Validity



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


The main limitations follow directly from the validated boundaries. Uploaded controllers are restricted to the current ABI. Runtime models are first-order linear speed models. MPC binding is validated for the native MPC path. DMPC validation covers prediction exchange and neighbor-state integration, not optimized distributed MPC. Timing observations are diagnostic measurements, not formal real-time guarantees. Uploaded WebAssembly package persistence after reset is not part of the validated workflow.

Threats to validity include the limited physical plant, the small number of MCU nodes, and the use of representative controller examples rather than a large controller benchmark suite. The experiments validate the SDIO infrastructure on the tested STM32/micro-ROS setup, but additional hardware platforms, longer-duration experiments, richer plants, and formal timing analysis are needed before making broader deployment claims.


---

# 8. Conclusion and Future Work

This article presented SDIO, a runtime software-defined input/output infrastructure for embedded control nodes. The system was implemented on STM32 Nucleo nodes using Zephyr RTOS, micro-ROS communication, and WAMR-based uploaded WebAssembly controller execution. The main objective was to separate a fixed safety-aware firmware skeleton from runtime-selectable control, model, communication, and distributed-prediction behavior.

The validation campaign demonstrated the main SDIO capabilities through seven experiments. The node was first validated in a safe non-actuating baseline. Runtime uploaded-controller deployment was then validated through the WebAssembly path, followed by a portfolio of ABI-compatible uploaded controllers. Runtime first-order model registration and MPC binding were validated, followed by host-side policy-bundle switching. A two-node experiment validated prediction exchange and DMPC-style neighbor-state integration. Finally, runtime diagnostics characterized the overhead of safe, native MPC, uploaded-controller, and DMPC-profile operation.

The results support the central claim that SDIO enables runtime software-defined control, model, communication, and distributed-prediction reconfiguration on constrained embedded nodes without firmware rebuild or reflash, within explicit validated boundaries. These boundaries are important: uploaded controllers must match the current ABI, runtime models are first-order linear speed models, MPC binding is validated for the native MPC path, DMPC validation covers prediction exchange rather than optimized distributed MPC, and timing results are diagnostic observations rather than formal hard real-time guarantees.

Future work will extend SDIO in several directions. The uploaded-controller ABI should be expanded to expose richer runtime state, model parameters, and neighbor information when safe to do so. Runtime model management should be extended beyond first-order linear models to support higher-order, nonlinear, or structured model classes. Uploaded package persistence and safe restore should be validated. The distributed-prediction layer should be extended toward optimized distributed MPC. Finally, formal timing analysis, schedulability analysis, and longer-duration multi-node experiments are needed before broader deployment claims can be made.

