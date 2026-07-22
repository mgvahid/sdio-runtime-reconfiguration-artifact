# Final Section Logic

## 1. Introduction

Purpose:
- Explain why embedded control nodes need runtime reconfiguration.
- Introduce SDIO as a software-defined input/output node architecture.
- State the gap: middleware exists, but integrated runtime controller/model/profile reconfiguration on constrained MCUs is not usually validated end-to-end.
- Present contributions.

Must include:
- IIoT / distributed control / digital twin motivation.
- Problem of rebuild/reflash cycles.
- Safety-first runtime design.
- Summary of E1–E7 validation.

## 2. Background and Related Work

Purpose:
- Position SDIO relative to ROS 2/micro-ROS, embedded runtime reconfiguration, WASM/WAMR, MPC/DMPC, and digital twins.

Important:
- This section needs literature search later.
- Do not write final claims before checking references.

## 3. SDIO Architecture

Purpose:
- Describe the system, not experiments.

Subsections:
- System overview.
- Node runtime layers.
- Sensing and actuation path.
- Controller registry.
- Uploaded WASM controller runtime.
- Runtime model registry.
- MPC model binding.
- Communication profiles.
- Safety and stop behavior.

Main figures:
- Fig. 1 SDIO concept.
- Fig. 2 MCU firmware architecture.

## 4. Runtime Reconfiguration Workflows

Purpose:
- Explain how runtime changes happen.

Subsections:
- Command interface.
- Controller switching.
- WASM upload/load/activation.
- Runtime model registration and activation.
- MPC binding.
- Policy-bundle orchestration.
- Two-node prediction exchange.

Main figures:
- Fig. 3 uploaded controller workflow.
- Fig. 4 model binding workflow.
- Fig. 5 policy-bundle workflow.

## 5. Experimental Setup

Purpose:
- Describe hardware, software, firmware, communication topics, logging, and safety procedure.

Must include:
- STM32 Nucleo nodes.
- Zephyr.
- micro-ROS.
- ROS 2 host.
- WAMR.
- Motor/encoder setup.
- Topics and commands.
- Experiment campaign E1–E7.

## 6. Results

Purpose:
- Present evidence, not implementation detail.

Subsections:
- E1 safe baseline.
- E2 runtime controller upgrade.
- E3 controller portfolio.
- E4 runtime model update and MPC binding.
- E5 policy bundle switching.
- E6 two-node prediction exchange.
- E7 overhead diagnostics.

Main tables:
- Runtime capability validation table.
- Uploaded controller portfolio table.
- Runtime model table.
- Distributed prediction table.
- E7 overhead table.

## 7. Discussion

Purpose:
- Interpret what SDIO enables and what remains limited.

Must include:
- Runtime flexibility vs embedded constraints.
- Safety-first architecture.
- Why WASM helps.
- Why runtime model/profile management matters.
- DMPC-style capability.
- Threats to validity.
- Limitations.

## 8. Conclusion and Future Work

Purpose:
- Summarize SDIO and validation campaign.
- State future work.

Future work:
- richer uploaded-controller ABI
- higher-order/nonlinear runtime models
- persistent package storage
- optimized distributed MPC
- formal timing/schedulability analysis
- digital-twin synchronization loop
