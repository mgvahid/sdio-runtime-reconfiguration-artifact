#!/usr/bin/env bash
set -euo pipefail

EXP_DIR="experiments/article_E5_policy_bundles"
POLICY="$EXP_DIR/scripts/sdio_policy_manager.py"

scenarios=(
  safe_baseline
  mpc_model_A
  uploaded_smooth
  uploaded_deadband
  uploaded_stiction
)

echo "=== E5 Policy-driven Bundle Switching ==="

for s in "${scenarios[@]}"; do
  echo
  echo "=== Running policy scenario: $s ==="
  python3 "$POLICY" \
    --scenario "$s" \
    --log "$EXP_DIR/logs/${s}_commands_sent.log"

  sleep 3
done

ros2 topic pub /sdio/mcu41/config_cmd std_msgs/msg/String "{data: 'SET_CONTROL OFF'}" --times 3
sleep 1
ros2 topic pub /sdio/mcu41/config_cmd std_msgs/msg/String "{data: 'APPLY_COMM_PROFILE COMMAND_SAFE'}" --times 1
sleep 1
ros2 topic pub /sdio/mcu41/config_cmd std_msgs/msg/String "{data: 'SHOW_COMM_STATUS'}" --times 1
sleep 1
ros2 topic pub /sdio/mcu41/config_cmd std_msgs/msg/String "{data: 'SHOW_RUNTIME'}" --times 1
sleep 1
ros2 topic pub /sdio/mcu41/config_cmd std_msgs/msg/String "{data: 'SHOW_STATE_DEBUG'}" --times 1

echo "=== E5 complete ==="
