# SDIO Article Blueprint v1

## Working title

SDIO: Runtime Software-Defined Control, Model, and Communication Reconfiguration on micro-ROS Embedded Nodes

## Central article claim

SDIO is a safety-aware runtime reconfiguration infrastructure for embedded control nodes, enabling controller, model, communication, and distributed prediction behavior to be modified at runtime on STM32 + Zephyr + micro-ROS, without firmware rebuild/reflash, within explicitly validated embedded boundaries.

## What the article is about

This article is not mainly about obtaining the best motor-control performance.

It is about demonstrating an embedded infrastructure that separates runtime control behavior from firmware rebuild/reflash cycles. SDIO makes an MCU node software-defined at the control, model, communication, and distributed-prediction levels while preserving safe non-actuating states and explicit runtime boundaries.

## Main contributions

1. A software-defined embedded control-node architecture integrating Zephyr, micro-ROS, WAMR, controller registries, model registries, communication profiles, and safety states.

2. A runtime control/model reconfiguration workflow supporting native controller switching, ABI-compatible uploaded WASM controllers, first-order runtime model registration, and MPC-oriented model binding without firmware rebuild/reflash.

3. A policy and distributed-operation layer supporting host-side runtime bundle orchestration and two-node prediction exchange for DMPC-style neighbor-state integration.

4. A hardware validation campaign on STM32 Nucleo nodes covering safe baseline behavior, uploaded controller execution, controller portfolio support, runtime model binding, policy switching, two-node prediction exchange, and runtime overhead diagnostics.

## Final paper narrative

The paper should follow this logic:

1. Embedded control firmware is usually static.
2. Static firmware limits rapid controller/model/communication updates.
3. SDIO introduces a runtime software-defined layer above sensing/actuation.
4. The architecture keeps safety as the default condition.
5. Runtime controller upgrade is validated.
6. Runtime model update and MPC binding are validated.
7. Controller/model/profile changes are composed into policy bundles.
8. Two-node prediction exchange validates distributed runtime context.
9. Timing diagnostics show feasibility on the embedded target.
10. The paper closes by emphasizing validated boundaries and future extension.

## What we must not claim

- Not arbitrary uploaded controllers.
- Not arbitrary plant models.
- Not formal hard real-time certification.
- Not optimized distributed MPC.
- Not uploaded-controller access to runtime model parameters.
- Not automatic autonomous policy selection.
- Not persistent uploaded WASM package storage after reset in the validated workflow.

## Correct boundary wording

- Uploaded controllers are supported when compatible with the current ABI:
  controller_update(speed,target,prev_duty)->duty.

- Runtime model deployment is currently validated for first-order linear models.

- Controller-model binding is currently validated for the native MPC path.

- DMPC validation means prediction exchange and neighbor-state integration, not optimized distributed MPC performance.

- E7 provides runtime diagnostic timing observations, not formal schedulability certification.

