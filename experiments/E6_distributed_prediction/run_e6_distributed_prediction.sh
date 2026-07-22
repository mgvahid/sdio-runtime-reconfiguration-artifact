#!/usr/bin/env bash
set -euo pipefail

EXP_DIR="experiments/article_E6_distributed_prediction"

send_cmd() {
  local topic="$1"
  local cmd="$2"
  local log_name="$3"

  echo "[$(date --iso-8601=seconds)] SEND $topic: $cmd" | tee -a "$EXP_DIR/logs/${log_name}_commands_sent.log"

  ros2 topic pub "$topic" std_msgs/msg/String "{data: '$cmd'}" --times 1 \
    | tee -a "$EXP_DIR/logs/command_pub_stdout.log"

  sleep 1.2
}

send_41() {
  send_cmd "/sdio/mcu41/config_cmd" "$1" "mcu41"
}

send_42() {
  send_cmd "/sdio/mcu42/config_cmd" "$1" "mcu42"
}

echo "=== E6 Distributed Prediction / DMPC-style Validation ==="

echo
echo "=== Phase 1: force both nodes safe ==="
send_41 "SET_CONTROL OFF"
send_42 "SET_CONTROL OFF"
send_41 "APPLY_COMM_PROFILE COMMAND_SAFE"
send_42 "APPLY_COMM_PROFILE COMMAND_SAFE"
send_41 "SHOW_COMM_STATUS"
send_42 "SHOW_COMM_STATUS"
send_41 "SHOW_RUNTIME"
send_42 "SHOW_RUNTIME"
send_41 "SHOW_STATE_DEBUG"
send_42 "SHOW_STATE_DEBUG"

echo
echo "=== Phase 2: activate DMPC communication profile ==="
send_41 "APPLY_COMM_PROFILE DMPC"
send_42 "APPLY_COMM_PROFILE DMPC"
send_41 "SHOW_COMM_STATUS"
send_42 "SHOW_COMM_STATUS"
send_41 "SHOW_RUNTIME"
send_42 "SHOW_RUNTIME"

echo
echo "=== Phase 3: select native MPC and runtime models ==="
send_41 "SET_CONTROL OFF"
send_42 "SET_CONTROL OFF"

send_41 "SET_CONTROLLER MPC"
send_42 "SET_CONTROLLER MPC"

send_41 "REGISTER_MODEL E6_M41 0.895 0.093 0.200"
send_41 "ACTIVATE_MODEL E6_M41"
send_41 "BIND_CONTROLLER_MODEL MPC E6_M41"

send_42 "REGISTER_MODEL E6_M42 0.895 0.093 0.200"
send_42 "ACTIVATE_MODEL E6_M42"
send_42 "BIND_CONTROLLER_MODEL MPC E6_M42"

send_41 "SHOW_MODEL_DEBUG"
send_42 "SHOW_MODEL_DEBUG"
send_41 "SHOW_BINDING"
send_42 "SHOW_BINDING"
send_41 "SHOW_MPC_DEBUG"
send_42 "SHOW_MPC_DEBUG"

echo
echo "=== Phase 4: set different targets for prediction visibility ==="
send_41 "SET_TARGET 70"
send_42 "SET_TARGET 60"

send_41 "SHOW_RUNTIME"
send_42 "SHOW_RUNTIME"
send_41 "SHOW_STATE_DEBUG"
send_42 "SHOW_STATE_DEBUG"

echo
echo "=== Phase 5: prediction exchange only, control OFF ==="
for i in 1 2 3 4 5 6 7 8 9 10; do
  send_41 "SHOW_MPC_DEBUG"
  send_42 "SHOW_MPC_DEBUG"
  send_41 "SHOW_RUNTIME_MIN"
  send_42 "SHOW_RUNTIME_MIN"
  sleep 0.5
done

echo
echo "=== Phase 6: optional short motor run on both nodes ==="
send_41 "SET_CONTROL ON"
send_42 "SET_CONTROL ON"

for i in 1 2 3 4 5; do
  send_41 "SHOW_STATE_DEBUG"
  send_42 "SHOW_STATE_DEBUG"
  send_41 "SHOW_MPC_DEBUG"
  send_42 "SHOW_MPC_DEBUG"
  sleep 0.5
done

echo
echo "=== Phase 7: safe shutdown ==="
send_41 "SET_CONTROL OFF"
send_42 "SET_CONTROL OFF"
send_41 "APPLY_COMM_PROFILE COMMAND_SAFE"
send_42 "APPLY_COMM_PROFILE COMMAND_SAFE"

send_41 "SHOW_COMM_STATUS"
send_42 "SHOW_COMM_STATUS"
send_41 "SHOW_RUNTIME"
send_42 "SHOW_RUNTIME"
send_41 "SHOW_STATE_DEBUG"
send_42 "SHOW_STATE_DEBUG"

echo "=== E6 complete ==="
