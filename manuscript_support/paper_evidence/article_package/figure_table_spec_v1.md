# SDIO Figure and Table Specification v1

## Purpose

This file defines the paper-ready figures and tables before drafting the article. The article should be written around these figures/tables, not around chronological reports.

---

# Tables

## Table 1 — Validation Campaign Summary

Purpose:
Show that E1–E7 form a complete validation campaign.

Columns:
- Experiment
- Purpose
- Main validated capability
- Result
- Main evidence artifact

Rows:
- E1 Safe Baseline
- E2 Runtime Controller Upgrade
- E3 Controller Portfolio
- E4 Runtime Model Update and MPC Binding
- E5 Policy Bundle Switching
- E6 Distributed Prediction
- E7 Overhead and Determinism

Used in:
- Experimental Setup
- Results overview

---

## Table 2 — SDIO Runtime Reconfiguration Primitives

Purpose:
Show what SDIO can reconfigure at runtime.

Columns:
- Runtime primitive
- Example commands
- Affected subsystem
- Validated in
- Boundary

Rows:
- Control enable/disable
- Controller switching
- WASM package upload
- Uploaded controller activation
- Runtime model registration
- Runtime model activation
- MPC model binding
- Communication profile switching
- Policy bundle execution
- Distributed prediction exchange

Used in:
- Architecture
- Runtime Reconfiguration Workflow

---

## Table 3 — Uploaded Controller Portfolio

Purpose:
Show E3 controller diversity under one ABI.

Columns:
- Controller
- Behavior type
- WASM size
- ABI
- Validated experiment
- Result

Rows:
- smooth_duty
- deadband
- stiction_aware
- rule_based
- lookup_table
- gain_scheduled

Boundary:
Do not imply arbitrary controller support. Say bounded ABI-compatible portfolio.

Used in:
- Results E3
- Discussion

---

## Table 4 — Runtime Model and MPC Binding Results

Purpose:
Show runtime model registration/activation/binding.

Columns:
- Model
- Coefficients
- Node
- Used in experiment
- Binding target
- Result

Rows:
- E4_MODEL_A
- E4_MODEL_B
- E5_MODEL_A
- E6_M41
- E6_M42

Boundary:
Runtime models are first-order linear speed models.

Used in:
- Results E4
- Results E5/E6
- Discussion

---

## Table 5 — Communication Profiles

Purpose:
Show policy-level communication switching.

Columns:
- Profile
- Telemetry
- Event
- Prediction
- DMPC flag
- Used in
- Purpose

Rows:
- COMMAND_SAFE
- NORMAL
- DMPC

Used in:
- Architecture
- Results E1/E5/E6/E7

---

## Table 6 — Distributed Prediction Evidence

Purpose:
Show two-node E6 evidence clearly.

Columns:
- Evidence item
- MCU41
- MCU42
- Interpretation

Rows:
- Topics visible
- DMPC profile active
- Prediction samples
- Neighbor target received
- Native MPC control-on samples
- Final safe state
- Error/warning lines

Used in:
- Results E6

---

## Table 7 — E7 Runtime Diagnostic Observations

Purpose:
Summarize overhead/timing diagnostics.

Columns:
- Phase / mode
- Controller/profile
- Key diagnostic
- Representative value
- Interpretation

Rows:
- Safe idle
- Normal MPC off
- Normal MPC on
- Uploaded smooth WASM on
- DMPC profile MPC on
- Communication profile reconfiguration
- Control thread period

Boundary:
Diagnostic observations only, not hard real-time certification.

Used in:
- Results E7
- Discussion

---

## Table 8 — Validated Boundaries and Limitations

Purpose:
Prevent overclaiming.

Columns:
- Topic
- Validated capability
- Boundary / limitation
- Future extension

Rows:
- Uploaded controllers
- Runtime models
- MPC binding
- DMPC
- Timing
- Persistence
- Policy manager
- Communication profiles

Used in:
- Discussion
- Conclusion

---

# Figures

## Figure 1 — SDIO System Concept

Purpose:
Introduce the whole system at a high level.

Must show:
- Host PC / ROS 2
- micro-ROS Agent
- STM32 Nucleo SDIO node
- Zephyr RTOS
- SDIO runtime layer
- Controller registry
- Runtime model registry
- Communication profiles
- WAMR uploaded controller runtime
- Motor/encoder plant
- Optional second node

Message:
SDIO separates runtime behavior from firmware rebuild/reflash.

Used in:
- Introduction
- Architecture

---

## Figure 2 — MCU Firmware Architecture

Purpose:
Show internal node architecture.

Must show:
- Sensing path
- Control service thread
- Communication service
- Runtime context
- Controller registry
- Native PID
- Native MPC
- Uploaded WASM controller
- Model registry
- MPC binding
- Safety gate / actuator output
- ROS topics

Message:
Runtime reconfiguration is integrated into the embedded control loop while preserving a safety gate.

Used in:
- Architecture

---

## Figure 3 — Uploaded Controller Workflow

Purpose:
Explain E2/E3 controller deployment.

Must show sequence:
1. BEGIN_PACKAGE
2. PACKAGE_HEX_CHUNK
3. END_PACKAGE
4. Checksum/package validation
5. WAMR load
6. Runtime validation
7. SET_CONTROLLER UPLOADED_PID
8. SET_CONTROL ON
9. SET_CONTROL OFF

Message:
A controller can be uploaded and activated without firmware rebuild/reflash, within ABI limits.

Used in:
- Runtime Workflow
- Results E2/E3

---

## Figure 4 — Runtime Model and MPC Binding Workflow

Purpose:
Explain E4.

Must show sequence:
1. REGISTER_MODEL
2. ACTIVATE_MODEL
3. BIND_CONTROLLER_MODEL MPC <model>
4. SHOW_MODEL_DEBUG
5. SET_CONTROLLER MPC
6. SET_CONTROL ON
7. Safe stop

Message:
Runtime model parameters can be registered and bound to native MPC.

Used in:
- Runtime Workflow
- Results E4

---

## Figure 5 — Policy Bundle Switching

Purpose:
Explain E5.

Must show:
- Policy manager on host
- Scenario bundles:
  - safe_baseline
  - mpc_model_A
  - uploaded_smooth
  - uploaded_deadband
  - uploaded_stiction
- Each bundle maps to:
  - controller
  - model/profile
  - target
  - safety stop

Message:
SDIO supports scenario-level runtime orchestration.

Used in:
- Runtime Workflow
- Results E5

---

## Figure 6 — Two-node Prediction Exchange

Purpose:
Explain E6.

Must show:
- MCU41 publishes /sdio/mcu41/prediction
- MCU42 subscribes and updates neighbor context
- MCU42 publishes /sdio/mcu42/prediction
- MCU41 subscribes and updates neighbor context
- Both use DMPC profile
- Both return to COMMAND_SAFE

Message:
DMPC profile enables two-node prediction exchange and neighbor-state integration.

Used in:
- Results E6

---

## Figure 7 — Runtime Diagnostic Timing Summary

Purpose:
Visualize E7.

Must show:
- Native MPC NORMAL control time
- Uploaded smooth WASM control time
- Native MPC DMPC control time
- Communication profile reconfiguration latency
- Control-thread average period

Message:
SDIO runtime features are feasible under measured diagnostic overhead, but not a formal hard real-time proof.

Used in:
- Results E7
- Discussion

