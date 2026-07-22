#!/usr/bin/env bash
set -euo pipefail

CMD_TOPIC="/sdio/mcu41/config_cmd"

send_cmd() {
  local cmd="$1"
  echo "[$(date --iso-8601=seconds)] SEND: $cmd" | tee -a commands_sent.log
  ros2 topic pub "$CMD_TOPIC" std_msgs/msg/String "{data: '$cmd'}" --times 1 \
    | tee -a command_pub_stdout.log
  sleep 1.2
}

send_cmd "SET_CONTROL OFF"
send_cmd "APPLY_COMM_PROFILE COMMAND_SAFE"
send_cmd "SHOW_RUNTIME_MIN"
send_cmd "SHOW_RUNTIME"
send_cmd "SHOW_STATE_DEBUG"
send_cmd "SHOW_COMM_STATUS"
send_cmd "SHOW_PERSIST_STATE"
send_cmd "SET_CONTROL OFF"
send_cmd "SHOW_STATE_DEBUG"
send_cmd "SHOW_COMM_STATUS"
