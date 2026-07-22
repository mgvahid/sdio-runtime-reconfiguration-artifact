# SDIO Article Status Report v3

## Main draft

Current main draft:

- paper_evidence/article_package/sdio_article_draft_v3_with_abstract.md

Status:

- Sections 1–8 complete.
- Abstract included.
- Figure references inserted.
- Table blocks inserted.
- Related Work intentionally deferred.
- No remaining Insert Fig / Insert Table placeholders.

## Completed article assets

### Drafts

- sdio_article_draft_v0.md
- sdio_article_draft_v1_with_assets.md
- sdio_article_draft_v2_table_order_fixed.md
- sdio_article_draft_v3_with_abstract.md

### Blueprint and planning files

- article_results_package.md
- article_outline.md
- article_blueprint_v1.md
- final_section_logic.md
- claim_to_section_map.md
- figure_table_spec_v1.md
- article_asset_index.md
- sdio_article_draft_skeleton_v1.md

### Tables

- article_tables_v1.md

Inserted into v3:

- Table 1 — Communication Profiles
- Table 2 — SDIO Runtime Reconfiguration Primitives
- Table 3 — Validation Campaign Summary
- Table 4 — Uploaded Controller Portfolio
- Table 5 — Runtime Model and MPC Binding Results
- Table 6 — Distributed Prediction Evidence
- Table 7 — E7 Runtime Diagnostic Observations
- Table 8 — Validated Boundaries and Limitations

### Figures

Figure files are located in:

- paper_evidence/article_package/figures/

Inserted into v3:

- Fig. 1 — SDIO System Concept
- Fig. 2 — SDIO MCU Firmware Architecture
- Fig. 3 — Runtime Uploaded Controller Workflow
- Fig. 4 — Runtime Model Registration and MPC Binding Workflow
- Fig. 5 — Policy Bundle Switching
- Fig. 6 — Two-node Prediction Exchange
- Fig. 7 — Runtime Diagnostic Timing Summary

### Evidence

Validated experiments:

- E1 Safe Baseline — PASS
- E2 Runtime Controller Upgrade — PASS
- E3 Controller Portfolio — PASS
- E4 Runtime Model Update and MPC Binding — PASS
- E5 Policy Bundle Switching — PASS
- E6 Distributed Prediction — PASS
- E7 Overhead and Determinism — PASS

## Current known limitations

The article must continue to avoid the following overclaims:

- No arbitrary-controller claim.
- No arbitrary-model claim.
- No optimized distributed MPC claim.
- No formal hard real-time certification claim.
- No uploaded-controller access to model parameters or neighbor prediction.
- No uploaded WASM persistence-after-reset claim.
- No autonomous policy-decision claim.

## Remaining work

Before export:

- Polish transitions and remove repetition.
- Decide whether to keep Related Work deferred or write it later.
- Check table numbering and figure numbering once more.
- Check Markdown rendering.
- Optionally convert to DOCX or PDF.

Before submission:

- Complete Related Work with citations.
- Convert to target journal/conference template.
- Add references and citation formatting.
- Replace Markdown image links with publication-ready figure placement.
- Final technical proofreading.
