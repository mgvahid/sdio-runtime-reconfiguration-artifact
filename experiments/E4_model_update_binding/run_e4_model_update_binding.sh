#!/usr/bin/env bash
set -euo pipefail

EXP_DIR="experiments/article_E4_model_update_binding"
CMD_TOPIC="/sdio/mcu41/config_cmd"

send_cmd() {
  local cmd="$1"
  echo "[$(date --iso-8601=seconds)] SEND: $cmd" | tee -a "$EXP_DIR/logs/commands_sent.log"
  ros2 topic pub "$CMD_TOPIC" std_msgs/msg/String "{data: '$cmd'}" --times 1 \
    | tee -a "$EXP_DIR/logs/command_pub_stdout.log"
  sleep 1.2
}

run_model_test() {
  local model_name="$1"
  local a="$2"
  local b="$3"
  local alpha="$4"

  echo
  echo "=== Testing model: $model_name a=$a b=$b alpha=$alpha ===" | tee -a "$EXP_DIR/logs/commands_sent.log"

  send_cmd "SET_CONTROL OFF"
  send_cmd "SET_CONTROLLER MPC"
  send_cmd "REGISTER_MODEL $model_name $a $b $alpha"
  send_cmd "ACTIVATE_MODEL $model_name"
  send_cmd "BIND_CONTROLLER_MODEL MPC $model_name"

  send_cmd "SHOW_MODEL_REGISTRY"
  send_cmd "SHOW_MODEL_DEBUG"
  send_cmd "SHOW_BINDING"
  send_cmd "SHOW_BINDINGS"
  send_cmd "SHOW_RUNTIME"
  send_cmd "SHOW_MPC_DEBUG"
  send_cmd "SHOW_STATE_DEBUG"

  send_cmd "SET_TARGET 70"
  send_cmd "SET_CONTROL ON"

  echo "=== MPC motor run with $model_name: 6 seconds ===" | tee -a "$EXP_DIR/logs/commands_sent.log"

  for i in 1 2 3 4 5 6; do
    send_cmd "SHOW_STATE_DEBUG"
    send_cmd "SHOW_MPC_DEBUG"
    sleep 0.4
  done

  send_cmd "SET_CONTROL OFF"
  send_cmd "SHOW_RUNTIME"
  send_cmd "SHOW_MODEL_DEBUG"
  send_cmd "SHOW_BINDING"
  send_cmd "SHOW_STATE_DEBUG"
}

echo "=== E4 Runtime Model Update and MPC Binding ==="

send_cmd "SET_CONTROL OFF"
send_cmd "APPLY_COMM_PROFILE COMMAND_SAFE"
send_cmd "SHOW_STATE_DEBUG"
send_cmd "SHOW_COMM_STATUS"

send_cmd "APPLY_COMM_PROFILE NORMAL"
send_cmd "SHOW_COMM_STATUS"

run_model_test "E4_MODEL_A" "0.895" "0.093" "0.200"

sleep 3

run_model_test "E4_MODEL_B" "0.910" "0.027" "0.200"

send_cmd "SET_CONTROL OFF"
send_cmd "APPLY_COMM_PROFILE COMMAND_SAFE"
send_cmd "SHOW_COMM_STATUS"
send_cmd "SHOW_RUNTIME"
send_cmd "SHOW_STATE_DEBUG"

echo "=== E4 complete ==="
