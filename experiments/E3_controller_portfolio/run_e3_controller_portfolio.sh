#!/usr/bin/env bash
set -euo pipefail

EXP_DIR="experiments/article_E3_controller_portfolio"
WASM_DIR="$EXP_DIR/controllers/wasm"

controllers=(
  smooth_duty
  deadband
  stiction_aware
  rule_based
  lookup_table
  gain_scheduled
)

echo "=== E3 Controller Portfolio Validation ==="

for c in "${controllers[@]}"; do
  wasm="$WASM_DIR/$c.wasm"
  if [ ! -f "$wasm" ]; then
    echo "ERROR: missing WASM file: $wasm"
    exit 1
  fi

  echo
  echo "=== Running controller: $c ==="

  python3 "$EXP_DIR/scripts/upload_and_run_controller.py" \
    --controller "$c" \
    --wasm "$wasm" \
    --target 70 \
    --run-seconds 5

  sleep 3
done

ros2 topic pub /sdio/mcu41/config_cmd std_msgs/msg/String "{data: 'SET_CONTROL OFF'}" --times 3
sleep 1
ros2 topic pub /sdio/mcu41/config_cmd std_msgs/msg/String "{data: 'APPLY_COMM_PROFILE COMMAND_SAFE'}" --times 1
sleep 1
ros2 topic pub /sdio/mcu41/config_cmd std_msgs/msg/String "{data: 'SHOW_COMM_STATUS'}" --times 1
sleep 1
ros2 topic pub /sdio/mcu41/config_cmd std_msgs/msg/String "{data: 'SHOW_STATE_DEBUG'}" --times 1

echo "=== E3 complete ==="
