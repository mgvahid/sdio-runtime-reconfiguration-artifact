# Figure Captions v1

## Fig. 1 — SDIO System Concept

SDIO system concept. Runtime commands from the ROS 2 host configure controller, model, communication, and distributed prediction behavior on a Zephyr/micro-ROS STM32 node without firmware rebuild or reflash. The node keeps a fixed safe firmware skeleton while exposing runtime-selectable controller, model, communication-profile, and uploaded-WASM layers.

## Fig. 2 — SDIO MCU Firmware Architecture

SDIO MCU firmware architecture. The firmware separates sensing, runtime context, controller selection, model management, uploaded WASM execution, communication services, and safety gating. The actuator output is guarded by a safety gate, so disabling control forces the duty command to zero independently of the selected runtime controller.

## Fig. 3 — Runtime Uploaded Controller Workflow

Runtime uploaded-controller workflow. An ABI-compatible WASM controller package is transferred through the micro-ROS command interface, validated by size and checksum, loaded into WAMR, checked for a valid controller_update export, selected as UPLOADED_PID, executed during control operation, and safely stopped by disabling control.

## Fig. 4 — Runtime Model Registration and MPC Binding Workflow

Runtime model-management and MPC-binding workflow. First-order model parameters are registered and activated at runtime, then bound to the native MPC path. The workflow enables model updates without firmware rebuild or reflash, while remaining limited to the validated first-order model interface and MPC-oriented binding path.

## Fig. 5 — Policy Bundle Switching

Policy-bundle switching. The host-side policy manager applies declared scenario bundles that combine controller selection, model or uploaded-package configuration, communication profile selection, target setting, runtime inspection, and safe rollback. The validated bundles include a safe baseline, native MPC with a runtime model, and three uploaded-controller scenarios.

## Fig. 6 — Two-node Prediction Exchange

Two-node prediction exchange under the DMPC profile. MCU41 and MCU42 both enable prediction publication and update their runtime neighbor context from the other node's prediction stream. The experiment validates prediction exchange and DMPC-style neighbor-state integration, not optimized distributed MPC performance.

## Fig. 7 — Runtime Diagnostic Timing Summary

Runtime diagnostic timing observations from E7. The chart compares representative firmware-reported timing values for communication-profile reconfiguration, uploaded smooth-controller execution, native MPC execution under NORMAL and DMPC profiles, and the control-thread period. Values are diagnostic observations under the tested setup and are not formal hard real-time guarantees.
