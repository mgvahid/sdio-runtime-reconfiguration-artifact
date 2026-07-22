#!/usr/bin/env python3
import argparse
import subprocess
import time
from pathlib import Path

def run_ros_cmd(topic, cmd, log_path, delay=0.8):
    ts = time.strftime("%Y-%m-%dT%H:%M:%S%z")
    line = f"[{ts}] SEND: {cmd}\n"
    print(line, end="")
    with log_path.open("a") as f:
        f.write(line)

    out = subprocess.run(
        ["ros2", "topic", "pub", topic, "std_msgs/msg/String", "{data: '" + cmd + "'}", "--times", "1"],
        stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT,
        text=True,
    ).stdout

    with log_path.with_name("command_pub_stdout.log").open("a") as f:
        f.write(f"\n--- CMD: {cmd} ---\n")
        f.write(out)

    time.sleep(delay)

def upload_wasm(topic, wasm_path, package_name, log_path, chunk_bytes=48, delay=0.10):
    data = wasm_path.read_bytes()
    size = len(data)
    checksum = sum(data) & 0xffffffff

    run_ros_cmd(topic, f"BEGIN_PACKAGE {package_name} {size} {checksum}", log_path, delay)

    offset = 0
    while offset < size:
        chunk = data[offset:offset + chunk_bytes]
        run_ros_cmd(topic, f"PACKAGE_HEX_CHUNK {offset} {chunk.hex()}", log_path, delay)
        offset += len(chunk)

    run_ros_cmd(topic, "END_PACKAGE", log_path, delay)
    run_ros_cmd(topic, "SHOW_PACKAGE_UPLOAD", log_path, delay)
    run_ros_cmd(topic, "SHOW_UPLOADED_PACKAGE", log_path, delay)

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--controller", required=True)
    ap.add_argument("--wasm", required=True)
    ap.add_argument("--topic", default="/sdio/mcu41/config_cmd")
    ap.add_argument("--target", type=int, default=70)
    ap.add_argument("--run-seconds", type=int, default=5)
    args = ap.parse_args()

    exp_dir = Path("experiments/article_E3_controller_portfolio")
    log_path = exp_dir / "logs" / f"{args.controller}_commands_sent.log"
    wasm_path = Path(args.wasm)
    package_name = f"E3_{args.controller.upper()}"

    data = wasm_path.read_bytes()
    with log_path.open("a") as f:
        f.write(f"\n===== CONTROLLER {args.controller} =====\n")
        f.write(f"WASM={wasm_path}\n")
        f.write(f"SIZE={len(data)} CHECKSUM={sum(data) & 0xffffffff}\n")

    run_ros_cmd(args.topic, "SET_CONTROL OFF", log_path)
    run_ros_cmd(args.topic, "SET_CONTROLLER PID", log_path)
    run_ros_cmd(args.topic, "UNLOAD_UPLOADED_PID_RUNTIME", log_path)
    run_ros_cmd(args.topic, "APPLY_COMM_PROFILE NORMAL", log_path)
    run_ros_cmd(args.topic, "SHOW_RUNTIME_MIN", log_path)

    upload_wasm(args.topic, wasm_path, package_name, log_path)

    run_ros_cmd(args.topic, "LOAD_UPLOADED_PID_RUNTIME", log_path)
    run_ros_cmd(args.topic, "CHECK_UPLOADED_RUNTIME", log_path)
    run_ros_cmd(args.topic, "SET_CONTROLLER UPLOADED_PID", log_path)
    run_ros_cmd(args.topic, "SHOW_RUNTIME_MIN", log_path)
    run_ros_cmd(args.topic, "SHOW_STATE_DEBUG", log_path)

    run_ros_cmd(args.topic, f"SET_TARGET {args.target}", log_path)
    run_ros_cmd(args.topic, "SET_CONTROL ON", log_path)

    for _ in range(args.run_seconds):
        run_ros_cmd(args.topic, "SHOW_STATE_DEBUG", log_path, delay=0.7)

    run_ros_cmd(args.topic, "SET_CONTROL OFF", log_path)
    run_ros_cmd(args.topic, "SHOW_RUNTIME_MIN", log_path)
    run_ros_cmd(args.topic, "SHOW_STATE_DEBUG", log_path)

if __name__ == "__main__":
    main()
