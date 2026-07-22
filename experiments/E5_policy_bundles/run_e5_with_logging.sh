#!/usr/bin/env bash
set -eo pipefail

set +u
source /opt/ros/humble/setup.bash
source /root/microros_official/install/setup.bash 2>/dev/null || true
set -u

EXP_DIR="experiments/article_E5_policy_bundles"

mkdir -p "$EXP_DIR/logs"

rm -f "$EXP_DIR"/logs/*.log \
      "$EXP_DIR"/topics_before.txt \
      "$EXP_DIR"/topics_after.txt \
      "$EXP_DIR"/git_state.txt \
      "$EXP_DIR"/result_summary.md

EVENT_PID=""
TELEM_PID=""
PRED_PID=""

cleanup() {
  echo
  echo "=== Cleanup: forcing safe stop ==="
  set +e
  ros2 topic pub /sdio/mcu41/config_cmd std_msgs/msg/String "{data: 'SET_CONTROL OFF'}" --times 3 >/dev/null 2>&1
  sleep 1
  ros2 topic pub /sdio/mcu41/config_cmd std_msgs/msg/String "{data: 'APPLY_COMM_PROFILE COMMAND_SAFE'}" --times 1 >/dev/null 2>&1
  sleep 1

  if [ -n "${EVENT_PID:-}" ]; then kill "$EVENT_PID" 2>/dev/null || true; fi
  if [ -n "${TELEM_PID:-}" ]; then kill "$TELEM_PID" 2>/dev/null || true; fi
  if [ -n "${PRED_PID:-}" ]; then kill "$PRED_PID" 2>/dev/null || true; fi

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
  echo "E5 policy scenarios:"
  echo "- safe_baseline"
  echo "- mpc_model_A"
  echo "- uploaded_smooth"
  echo "- uploaded_deadband"
  echo "- uploaded_stiction"
  echo
  echo "E5 controller artifacts:"
  ls -lh "$EXP_DIR/controllers" || true
} | tee "$EXP_DIR/git_state.txt"

ros2 topic list -t | tee "$EXP_DIR/topics_before.txt"

stdbuf -oL ros2 topic echo /sdio/mcu41/event \
  --qos-reliability best_effort \
  --field data > "$EXP_DIR/logs/mcu41_event.log" 2>&1 &
EVENT_PID=$!

stdbuf -oL ros2 topic echo /sdio/mcu41/telemetry \
  --qos-reliability best_effort \
  --field data > "$EXP_DIR/logs/mcu41_telemetry.log" 2>&1 &
TELEM_PID=$!

stdbuf -oL ros2 topic echo /sdio/mcu41/prediction \
  --qos-reliability best_effort \
  --field data > "$EXP_DIR/logs/mcu41_prediction.log" 2>&1 &
PRED_PID=$!

echo "Loggers started:"
echo "EVENT_PID=$EVENT_PID"
echo "TELEM_PID=$TELEM_PID"
echo "PRED_PID=$PRED_PID"

sleep 4

./"$EXP_DIR/run_e5_policy_bundles.sh"

sleep 4

ros2 topic list -t | tee "$EXP_DIR/topics_after.txt"

echo "=== E5 run finished ==="
