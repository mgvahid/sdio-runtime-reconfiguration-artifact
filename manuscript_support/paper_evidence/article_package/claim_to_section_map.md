# Claim-to-Section Map

| Claim | Where introduced | Where proven | Evidence |
|---|---|---|---|
| Runtime configurable embedded node | Introduction / Architecture | Results | E1–E7 |
| Safe non-actuating baseline | Architecture safety subsection | Results E1 | E1 |
| Safe stop after runtime changes | Architecture / Workflows | Results E1/E2/E4/E5/E6/E7 | E1, E2, E4, E5, E6, E7 |
| Runtime controller switching | Architecture controller registry | Results E2/E3/E5/E7 | E2, E3, E5, E7 |
| Uploaded WASM controller execution | Uploaded WASM runtime subsection | Results E2/E3/E5/E7 | E2, E3, E5, E7 |
| Controller portfolio | Uploaded controller workflow | Results E3 | E3 |
| Runtime model update | Runtime model registry subsection | Results E4 | E4 |
| MPC model binding | MPC binding subsection | Results E4/E5/E6/E7 | E4, E5, E6, E7 |
| Communication profile switching | Communication profile subsection | Results E1/E5/E6/E7 | E1, E5, E6, E7 |
| Policy bundle switching | Policy workflow subsection | Results E5 | E5 |
| Two-node prediction exchange | Distributed prediction workflow | Results E6 | E6 |
| Runtime overhead diagnostics | Experimental setup / diagnostics | Results E7 | E7 |
| Embedded feasibility | Introduction / Discussion | Results summary | E1–E7 |

## Boundary claims

| Boundary | Where to state |
|---|---|
| Uploaded controllers must match current ABI | Architecture, Discussion, Limitations |
| Runtime models are first-order linear | Architecture, Results E4, Limitations |
| MPC binding is MPC-oriented | Architecture, Results E4, Limitations |
| DMPC is prediction exchange, not optimized distributed MPC | Results E6, Discussion |
| E7 is diagnostic timing, not hard real-time proof | Results E7, Discussion |
