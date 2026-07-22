# SDIO Figure Specifications v1

## Fig. 1 — SDIO System Concept

Main blocks:
- Host PC
- ROS 2 runtime tools
- micro-ROS Agent
- STM32 SDIO node
- Zephyr RTOS
- SDIO runtime layer
- Motor/encoder plant
- Optional second SDIO node

Inside STM32 node:
- Controller registry
- Runtime model registry
- Communication profiles
- WAMR uploaded controller runtime
- Safety gate

Main arrows:
- Runtime commands from host to node
- Telemetry/events/prediction from node to host
- Control output to motor
- Encoder feedback to node
- Prediction exchange between nodes

Caption idea:
"SDIO system concept. Runtime commands from the ROS 2 host configure controller, model, communication, and distributed prediction behavior on a Zephyr/micro-ROS STM32 node without firmware rebuild/reflash."

---

## Fig. 2 — MCU Firmware Architecture

Main blocks:
- Encoder/sensing interface
- Sensing update
- Runtime context
- Controller registry
  - PID
  - MPC
  - Uploaded WASM
- Model registry
- MPC binding
- Safety gate
- PWM actuator output
- Communication service
- ROS topics
- WAMR runtime

Main message:
The MCU node has a fixed safe firmware skeleton and runtime-selectable behavior.

Caption idea:
"SDIO MCU firmware architecture. The firmware separates sensing, control, communication, model management, uploaded controller execution, and safety gating."

---

## Fig. 3 — Uploaded Controller Workflow

Sequence:
Host -> MCU:
1. BEGIN_PACKAGE
2. PACKAGE_HEX_CHUNK
3. END_PACKAGE
4. SHOW_UPLOADED_PACKAGE
5. LOAD_UPLOADED_PID_RUNTIME
6. CHECK_UPLOADED_RUNTIME
7. SET_CONTROLLER UPLOADED_PID
8. SET_CONTROL ON
9. SET_CONTROL OFF

MCU internal states:
- Package buffer
- Checksum validation
- WAMR load
- Runtime valid
- Controller switch
- Safe stop

Caption idea:
"Runtime uploaded-controller workflow. ABI-compatible WASM packages are uploaded, validated, loaded by WAMR, selected as UPLOADED_PID, executed, and safely stopped."

---

## Fig. 4 — Runtime Model and MPC Binding Workflow

Sequence:
1. REGISTER_MODEL name a b alpha
2. ACTIVATE_MODEL name
3. BIND_CONTROLLER_MODEL MPC name
4. SHOW_MODEL_DEBUG
5. SHOW_BINDING
6. SET_CONTROLLER MPC
7. SET_CONTROL ON
8. SET_CONTROL OFF

Main message:
Runtime model parameters can be installed and bound to MPC without reflashing.

Caption idea:
"Runtime model-management workflow. First-order model parameters are registered, activated, and bound to the native MPC path."

---

## Fig. 5 — Policy Bundle Switching

Show host-side policy manager with five scenarios:
- safe_baseline
- mpc_model_A
- uploaded_smooth
- uploaded_deadband
- uploaded_stiction

Each scenario maps to:
- controller
- model or uploaded package
- communication profile
- target
- safe stop

Caption idea:
"Policy-bundle switching. Scenario-level policies compose runtime commands for controller selection, model/profile configuration, target setting, and safety rollback."

---

## Fig. 6 — Two-node Prediction Exchange

Blocks:
- MCU41
- MCU42
- /sdio/mcu41/prediction
- /sdio/mcu42/prediction
- Neighbor context on each node
- Native MPC on each node
- DMPC profile on both nodes

Arrows:
- MCU41 prediction -> MCU42 neighbor context
- MCU42 prediction -> MCU41 neighbor context

Caption idea:
"Two-node prediction exchange under the DMPC profile. Each node publishes prediction messages and updates its neighbor context from the other node."

---

## Fig. 7 — Runtime Diagnostic Timing Summary

Recommended chart:
Bar chart with representative values:
- Uploaded smooth_duty PERF_CTRL ≈ 0.040 ms
- Native MPC NORMAL PERF_CTRL ≈ 1.88 ms
- Native MPC DMPC PERF_CTRL ≈ 1.93 ms
- Communication profile reconfiguration ≈ 0.013 ms
- Control-thread average period ≈ 10–11.5 ms

Important:
Use log-scale y-axis or separate panel/table because values differ strongly.

Caption idea:
"Runtime diagnostic timing observations from E7. Values are firmware-reported diagnostic measurements under the tested setup and are not formal hard real-time guarantees."

