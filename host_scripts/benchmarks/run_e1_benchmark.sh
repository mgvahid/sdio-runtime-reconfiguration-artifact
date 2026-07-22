#!/usr/bin/env bash
set -euo pipefail

NODE_TOPIC="/sdio/mcu41/config_cmd"
EVENT_TOPIC="/sdio/mcu41/event"

# Step 2: Logging directory + file
LOG_DIR="logs/benchmarks"
mkdir -p "$LOG_DIR"
LOG_FILE="$LOG_DIR/e1_$(date +%Y%m%d_%H%M%S).log"

send_cmd() {
  local cmd="$1"
  echo "[CMD] $cmd"
  ros2 topic pub --once "$NODE_TOPIC" std_msgs/msg/String "{data: '$cmd'}" >/dev/null
  sleep 0.5
}

echo "=== E1 Runtime Metrics Benchmark ==="

# Step 3: Replace echo instructions with logger setup
echo "Logging benchmark to:"
echo "$LOG_FILE"

ros2 topic echo "$EVENT_TOPIC" > "$LOG_FILE" &
LOGGER_PID=$!

sleep 2

echo "Running PID_NATIVE benchmark..."
send_cmd "SET_CONTROL OFF"
send_cmd "SET_CONTROLLER PID"
send_cmd "SET_TARGET 70"
send_cmd "SET_CONTROL ON"
send_cmd "RESET_PERF_STATS"
sleep 10
send_cmd "SHOW_PERF_STATS"
send_cmd "SET_CONTROL OFF"

echo
echo "Running MPC_NATIVE benchmark..."
send_cmd "SET_CONTROL OFF"
send_cmd "SET_CONTROLLER MPC"
send_cmd "SET_TARGET 70"
send_cmd "SET_CONTROL ON"
send_cmd "RESET_PERF_STATS"
sleep 10
send_cmd "SHOW_PERF_STATS"
send_cmd "SET_CONTROL OFF"

# Step 4: Kill logger + print log path
kill $LOGGER_PID

echo
echo "Benchmark log saved:"
echo "$LOG_FILE"

echo
echo "Done."
