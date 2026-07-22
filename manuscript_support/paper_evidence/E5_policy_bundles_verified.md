# E5 Policy-driven Bundle Switching Verified Result

Status: PASS

Experiment folder:
- experiments/article_E5_policy_bundles/

Validated:
- Host-side policy manager applied multiple runtime SDIO bundles.
- Safe baseline policy reached CONTROL=0, DUTY=0, COMMAND_SAFE.
- Native MPC policy registered/activated E5_MODEL_A and bound it to MPC.
- Native MPC policy ran with CTRL=1 and CONTROL=1.
- Uploaded-controller policies loaded smooth_duty, deadband, and stiction_aware WASM controllers.
- Uploaded-controller policies reached MODE=3 / CTRL=UPLOADED_PID.
- Uploaded-controller policies ran with CONTROL=1 and CTRL=3.
- Final shutdown returned to CONTROL=0, DUTY=0, COMMAND_SAFE.
- No ERR/WARN lines were observed.

Important limitations:
- Uploaded controllers use controller_update(speed,target,prev_duty)->duty.
- Uploaded controllers do not directly consume runtime model parameters.
- The policy manager applies declared scenarios; it is not autonomous situation detection.
- Safe baseline disables actuation and communication outputs but does not necessarily reset all runtime metadata.
