# Proposed Article Outline

## Title candidate

Software-Defined Input/Output for Runtime-Reconfigurable Embedded Control over Zephyr and micro-ROS

Alternative:
Runtime Software-Defined Control, Model, and Communication Reconfiguration on micro-ROS Embedded Nodes

---

## Abstract structure

1. Problem: embedded control nodes are usually rebuilt/reflashed to change controller, model, or communication behavior.
2. Gap: existing middleware enables communication, but not an integrated runtime control/model/profile reconfiguration workflow on constrained MCUs.
3. Proposed system: SDIO over Zephyr, micro-ROS, WAMR, runtime registries, profiles, and host-side policies.
4. Validation: STM32 Nucleo nodes, E1–E7.
5. Results: runtime uploaded WASM controllers, controller portfolio, runtime model binding, two-node prediction exchange, overhead diagnostics.
6. Boundary: constrained ABI, first-order models, diagnostic timing, not formal hard real-time proof.

---

## 1. Introduction

- Motivation: IIoT, distributed control, digital twins, runtime adaptation.
- Problem: embedded control firmware usually couples controller, model, communication behavior, and safety policy.
- Proposed idea: software-defined input/output node.
- Contributions.
- Paper organization.

---

## 2. Related Work

Subsections:
- ROS 2 and micro-ROS for embedded robotics/IIoT.
- Runtime reconfiguration in embedded/industrial control.
- WebAssembly/WAMR on constrained devices.
- MPC and distributed MPC in cyber-physical systems.
- Digital-twin-oriented runtime synchronization.

Need later web/literature search here.

---

## 3. SDIO Architecture

Subsections:
- System overview.
- Firmware threads and runtime services.
- Controller registry.
- Uploaded WASM controller runtime.
- Runtime model registry and MPC binding.
- Communication profiles.
- Safety behavior.

---

## 4. Runtime Reconfiguration Workflow

Subsections:
- Command interface.
- Controller upload and activation.
- Runtime model registration and binding.
- Policy bundle switching.
- Distributed prediction exchange.

---

## 5. Experimental Setup

Subsections:
- Hardware platform.
- Firmware/software stack.
- Motor/encoder setup.
- ROS 2/micro-ROS setup.
- Experiment campaign E1–E7.
- Safety and logging methodology.

---

## 6. Results

Subsections:
- E1 Safe baseline.
- E2 Runtime controller upgrade.
- E3 Uploaded controller portfolio.
- E4 Runtime model update and binding.
- E5 Policy-driven bundle switching.
- E6 Distributed prediction exchange.
- E7 Runtime overhead and diagnostics.

---

## 7. Discussion

Subsections:
- What SDIO enables.
- Runtime flexibility vs embedded constraints.
- Safety-first design.
- Why uploaded WASM is useful.
- Why model/profile runtime management matters.
- Limitations and threats to validity.

---

## 8. Conclusion and Future Work

- Summary of validated infrastructure.
- Future work:
  - richer ABI
  - higher-order/nonlinear models
  - persistent package management
  - optimized distributed MPC
  - stronger timing analysis
  - digital-twin synchronization loop
