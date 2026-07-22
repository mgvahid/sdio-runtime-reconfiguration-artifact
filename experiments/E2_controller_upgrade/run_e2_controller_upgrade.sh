#!/usr/bin/env bash
set -euo pipefail

CMD_TOPIC="/sdio/mcu41/config_cmd"
EXP_DIR="experiments/article_E2_controller_upgrade"
WASM_FILE="$EXP_DIR/article_e2_uploaded_controller.wasm"

send_cmd() {
  local cmd="$1"
  echo "[$(date --iso-8601=seconds)] SEND: $cmd" | tee -a "$EXP_DIR/commands_sent.log"
  ros2 topic pub "$CMD_TOPIC" std_msgs/msg/String "{data: '$cmd'}" --times 1 \
    | tee -a "$EXP_DIR/command_pub_stdout.log"
  sleep 1.2
}

echo "=== E2 Runtime Controller Upgrade ==="
echo "Experiment directory: $EXP_DIR"
echo "WASM file: $WASM_FILE"

# Safe initial state
send_cmd "SET_CONTROL OFF"
send_cmd "APPLY_COMM_PROFILE COMMAND_SAFE"
send_cmd "SHOW_RUNTIME_MIN"
send_cmd "SHOW_STATE_DEBUG"
send_cmd "SHOW_COMM_STATUS"

# Enable telemetry for baseline and uploaded run
send_cmd "APPLY_COMM_PROFILE NORMAL"
send_cmd "SHOW_COMM_STATUS"

# Native baseline run
send_cmd "SET_CONTROLLER PID"
send_cmd "SET_TARGET 70"
send_cmd "SHOW_RUNTIME_MIN"
send_cmd "SHOW_STATE_DEBUG"

echo "=== Native baseline motor run: 5 seconds ==="
send_cmd "SET_CONTROL ON"
for i in 1 2 3 4 5; do
  send_cmd "SHOW_STATE_DEBUG"
  sleep 0.5
done
send_cmd "SET_CONTROL OFF"
send_cmd "SHOW_RUNTIME_MIN"
send_cmd "SHOW_STATE_DEBUG"

# Upload WASM package
echo "=== Uploading WASM controller ==="
python3 "$EXP_DIR/upload_wasm_package.py" \
  --topic "$CMD_TOPIC" \
  --wasm "$WASM_FILE" \
  --name "ARTICLE_E2_SMOOTH" \
  --chunk-bytes 48 \
  --delay 0.12

sleep 2
send_cmd "SHOW_PACKAGE_UPLOAD"
send_cmd "SHOW_UPLOADED_PACKAGE"

# Load uploaded runtime and switch controller
echo "=== Loading uploaded runtime ==="
send_cmd "UNLOAD_UPLOADED_PID_RUNTIME"
send_cmd "LOAD_UPLOADED_PID_RUNTIME"
send_cmd "CHECK_UPLOADED_RUNTIME"
send_cmd "SHOW_RUNTIME_MIN"

echo "=== Switching to uploaded controller ==="
send_cmd "SET_CONTROLLER UPLOADED_PID"
send_cmd "SHOW_RUNTIME_MIN"
send_cmd "SHOW_STATE_DEBUG"

# Uploaded controller motor run
echo "=== Uploaded controller motor run: 5 seconds ==="
send_cmd "SET_TARGET 70"
send_cmd "SET_CONTROL ON"
for i in 1 2 3 4 5; do
  send_cmd "SHOW_STATE_DEBUG"
  sleep 0.5
done
send_cmd "SET_CONTROL OFF"
send_cmd "SHOW_RUNTIME_MIN"
send_cmd "SHOW_STATE_DEBUG"

# Return to safe communication profile
send_cmd "APPLY_COMM_PROFILE COMMAND_SAFE"
send_cmd "SHOW_COMM_STATUS"
send_cmd "SHOW_STATE_DEBUG"

echo "=== E2 complete ==="
