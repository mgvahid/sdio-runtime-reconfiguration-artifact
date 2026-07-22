#!/usr/bin/env bash
set -eo pipefail

set +u
source /opt/ros/humble/setup.bash
source /root/microros_official/install/setup.bash 2>/dev/null || true
set -u

EXP_DIR="experiments/article_E6_distributed_prediction"

mkdir -p "$EXP_DIR/logs"

rm -f "$EXP_DIR"/logs/*.log \
      "$EXP_DIR"/topics_before.txt \
      "$EXP_DIR"/topics_after.txt \
      "$EXP_DIR"/git_state.txt \
      "$EXP_DIR"/result_summary.md

PIDS=()

cleanup() {
  echo
  echo "=== Cleanup: forcing safe stop on both nodes ==="

  set +e
  ros2 topic pub /sdio/mcu41/config_cmd std_msgs/msg/String "{data: 'SET_CONTROL OFF'}" --times 3 >/dev/null 2>&1
  ros2 topic pub /sdio/mcu42/config_cmd std_msgs/msg/String "{data: 'SET_CONTROL OFF'}" --times 3 >/dev/null 2>&1
  sleep 1
  ros2 topic pub /sdio/mcu41/config_cmd std_msgs/msg/String "{data: 'APPLY_COMM_PROFILE COMMAND_SAFE'}" --times 1 >/dev/null 2>&1
  ros2 topic pub /sdio/mcu42/config_cmd std_msgs/msg/String "{data: 'APPLY_COMM_PROFILE COMMAND_SAFE'}" --times 1 >/dev/null 2>&1
  sleep 1

  for pid in "${PIDS[@]:-}"; do
    kill "$pid" 2>/dev/null || true
  done

  sleep 1
}
trap cleanup EXIT

{
  echo "Date: $(date --iso-8601=seconds)"
  echo "PWD: $(pwd)"
  echo
  echo "Git commit:"
  git rev-parse HEAD || true
  echo
  echo "Git status:"
  git status --short || true
  echo
  echo "E6 purpose:"
  echo "Two-node distributed prediction / DMPC communication-profile validation."
} | tee "$EXP_DIR/git_state.txt"

ros2 topic list -t | sort | tee "$EXP_DIR/topics_before.txt"

echo
echo "Checking required two-node topics..."
REQUIRED_TOPICS=(
  "/sdio/mcu41/config_cmd"
  "/sdio/mcu41/event"
  "/sdio/mcu41/prediction"
  "/sdio/mcu42/config_cmd"
  "/sdio/mcu42/event"
  "/sdio/mcu42/prediction"
)

for t in "${REQUIRED_TOPICS[@]}"; do
  if ! ros2 topic list | grep -qx "$t"; then
    echo "ERROR: missing required topic: $t"
    echo "Both nodes must be online before E6."
    exit 1
  fi
done

echo "All required topics found."

start_logger() {
  local topic="$1"
  local output="$2"

  stdbuf -oL ros2 topic echo "$topic" \
    --qos-reliability best_effort \
    --field data > "$output" 2>&1 &

  PIDS+=("$!")
  echo "Logger started: $topic -> $output PID=${PIDS[-1]}"
}

start_logger "/sdio/mcu41/event" "$EXP_DIR/logs/mcu41_event.log"
start_logger "/sdio/mcu42/event" "$EXP_DIR/logs/mcu42_event.log"
start_logger "/sdio/mcu41/telemetry" "$EXP_DIR/logs/mcu41_telemetry.log"
start_logger "/sdio/mcu42/telemetry" "$EXP_DIR/logs/mcu42_telemetry.log"
start_logger "/sdio/mcu41/prediction" "$EXP_DIR/logs/mcu41_prediction.log"
start_logger "/sdio/mcu42/prediction" "$EXP_DIR/logs/mcu42_prediction.log"

sleep 5

./"$EXP_DIR/run_e6_distributed_prediction.sh"

sleep 5

ros2 topic list -t | sort | tee "$EXP_DIR/topics_after.txt"

echo "=== E6 run finished ==="
