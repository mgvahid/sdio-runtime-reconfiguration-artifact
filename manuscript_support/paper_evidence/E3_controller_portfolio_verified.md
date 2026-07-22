# E3 Controller Portfolio Verified Result

Status: PASS

Experiment folder:
- experiments/article_E3_controller_portfolio/

Validated:
- Six ABI-compatible uploaded WASM controllers compiled, uploaded, loaded, activated, executed, and safely stopped.

Controllers:
- smooth_duty
- deadband
- stiction_aware
- rule_based
- lookup_table
- gain_scheduled

Key result:
- All controllers reached MODE=3 / CTRL=UPLOADED_PID with READY=1 VALID=1.
- All controllers produced valid duty output during CONTROL=1.
- Final state returned to CONTROL=0 and DUTY=0.
- Final communication profile returned to COMMAND_SAFE.
- No ERR/WARN lines were observed.

Important note:
- WASM artifacts must be built with constrained linear memory, initial=1 page and max=1 page, to fit the current embedded WAMR runtime envelope.
