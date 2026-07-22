#!/usr/bin/env bash
set -eo pipefail

set +u
source /opt/ros/humble/setup.bash
source /root/microros_official/install/setup.bash 2>/dev/null || true
set -u

EXP_DIR="experiments/article_E7_overhead_determinism"

mkdir -p "$EXP_DIR/logs"

rm -f "$EXP_DIR"/logs/*.log \
      "$EXP_DIR"/topics_before.txt \
      "$EXP_DIR"/topics_after.txt \
      "$EXP_DIR"/git_state.txt \
      "$EXP_DIR"/result_summary.md

PIDS=()

cleanup() {
  echo
  echo "=== Cleanup: forcing safe stop ==="
  set +e
  ros2 topic pub /sdio/mcu41/config_cmd std_msgs/msg/String "{data: 'SET_CONTROL OFF'}" --times 3 >/dev/null 2>&1
  sleep 1
  ros2 topic pub /sdio/mcu41/config_cmd std_msgs/msg/String "{data: 'APPLY_COMM_PROFILE COMMAND_SAFE'}" --times 1 >/dev/null 2>&1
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
  echo "E7 purpose:"
  echo "Infrastructure overhead/determinism evidence across COMMAND_SAFE, NORMAL, uploaded WASM, and DMPC profile phases."
  echo
  echo "E7 uploaded controller artifact:"
  ls -lh "$EXP_DIR/controllers/smooth_duty.wasm" || true
} | tee "$EXP_DIR/git_state.txt"

ros2 topic list -t | sort | tee "$EXP_DIR/topics_before.txt"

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
start_logger "/sdio/mcu41/telemetry" "$EXP_DIR/logs/mcu41_telemetry.log"
start_logger "/sdio/mcu41/prediction" "$EXP_DIR/logs/mcu41_prediction.log"

sleep 5

python3 "$EXP_DIR/scripts/run_e7_runner.py"

sleep 5

ros2 topic list -t | sort | tee "$EXP_DIR/topics_after.txt"

echo "=== E7 run finished ==="
