# SDIO Article Asset Index

## Core blueprint files

- article_results_package.md
- article_outline.md
- article_blueprint_v1.md
- final_section_logic.md
- claim_to_section_map.md
- figure_table_spec_v1.md
- article_tables_v1.md
- figure_specs_v1.md

## Evidence ledger

- paper_evidence/article_claim_evidence_log.md
- paper_evidence/experiment_index.md

## Validated experiment folders

| Experiment | Folder | Status |
|---|---|---|
| E1 Safe Baseline | experiments/article_E1_safe_baseline/ | PASS |
| E2 Runtime Controller Upgrade | experiments/article_E2_controller_upgrade/ | PASS |
| E3 Controller Portfolio | experiments/article_E3_controller_portfolio/ | PASS |
| E4 Runtime Model Update and MPC Binding | experiments/article_E4_model_update_binding/ | PASS |
| E5 Policy Bundle Switching | experiments/article_E5_policy_bundles/ | PASS |
| E6 Distributed Prediction | experiments/article_E6_distributed_prediction/ | PASS |
| E7 Overhead and Determinism | experiments/article_E7_overhead_determinism/ | PASS |

## Article figures

| Figure | Source | SVG | PDF | Purpose |
|---|---|---|---|---|
| Fig. 1 SDIO System Concept | fig1_sdio_system_concept.dot | fig1_sdio_system_concept.svg | fig1_sdio_system_concept.pdf | Overall system concept |
| Fig. 2 MCU Firmware Architecture | fig2_mcu_firmware_architecture.dot | fig2_mcu_firmware_architecture.svg | fig2_mcu_firmware_architecture.pdf | Internal firmware structure |
| Fig. 3 Uploaded Controller Workflow | fig3_uploaded_controller_workflow.dot | fig3_uploaded_controller_workflow.svg | fig3_uploaded_controller_workflow.pdf | Runtime WASM controller deployment |
| Fig. 4 Runtime Model and MPC Binding | fig4_model_mpc_binding_workflow.dot | fig4_model_mpc_binding_workflow.svg | fig4_model_mpc_binding_workflow.pdf | Runtime model registration and binding |
| Fig. 5 Policy Bundle Switching | fig5_policy_bundle_switching.dot | fig5_policy_bundle_switching.svg | fig5_policy_bundle_switching.pdf | Scenario-level policy orchestration |
| Fig. 6 Two-node Prediction Exchange | fig6_two_node_prediction_exchange.dot | fig6_two_node_prediction_exchange.svg | fig6_two_node_prediction_exchange.pdf | DMPC-style prediction exchange |
| Fig. 7 Runtime Diagnostic Timing Summary | create_fig7_timing_summary.py | fig7_runtime_diagnostic_timing_summary.svg | fig7_runtime_diagnostic_timing_summary.pdf | Timing/overhead diagnostics |

## Figure captions

- figures/figure_captions_v1.md

## Article tables

- article_tables_v1.md

## Important article boundaries

- Uploaded controllers must be ABI-compatible with controller_update(speed,target,prev_duty)->duty.
- Runtime models are first-order linear speed models.
- MPC binding is validated for the native MPC path.
- DMPC result validates prediction exchange and neighbor-state integration, not optimized distributed MPC.
- Timing results are diagnostic observations, not formal hard real-time proof.
- Uploaded WASM package persistence after reset is not validated in the current workflow.
