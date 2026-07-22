#!/usr/bin/env python3
import argparse
import subprocess
import time
from pathlib import Path

CMD_TOPIC = "/sdio/mcu41/config_cmd"

def ros_cmd(cmd: str, log_path: Path, delay: float = 0.9):
    ts = time.strftime("%Y-%m-%dT%H:%M:%S%z")
    line = f"[{ts}] SEND: {cmd}\n"
    print(line, end="")
    with log_path.open("a") as f:
        f.write(line)

    out = subprocess.run(
        [
            "ros2", "topic", "pub", CMD_TOPIC,
            "std_msgs/msg/String",
            "{data: '" + cmd + "'}",
            "--times", "1",
        ],
        stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT,
        text=True,
    ).stdout

    with log_path.with_name("command_pub_stdout.log").open("a") as f:
        f.write(f"\n--- CMD: {cmd} ---\n")
        f.write(out)

    time.sleep(delay)

def upload_wasm(wasm_path: Path, package_name: str, log_path: Path, delay: float = 0.10):
    data = wasm_path.read_bytes()
    size = len(data)
    checksum = sum(data) & 0xffffffff

    ros_cmd(f"BEGIN_PACKAGE {package_name} {size} {checksum}", log_path, delay)

    offset = 0
    chunk_bytes = 48
    while offset < size:
        chunk = data[offset:offset + chunk_bytes]
        ros_cmd(f"PACKAGE_HEX_CHUNK {offset} {chunk.hex()}", log_path, delay)
        offset += len(chunk)

    ros_cmd("END_PACKAGE", log_path, delay)
    ros_cmd("SHOW_PACKAGE_UPLOAD", log_path, delay)
    ros_cmd("SHOW_UPLOADED_PACKAGE", log_path, delay)

def run_motor_window(log_path: Path, target: int = 70, seconds: int = 5):
    ros_cmd(f"SET_TARGET {target}", log_path)
    ros_cmd("SET_CONTROL ON", log_path)

    for _ in range(seconds):
        ros_cmd("SHOW_STATE_DEBUG", log_path, delay=0.7)
        ros_cmd("SHOW_RUNTIME_MIN", log_path, delay=0.7)

    ros_cmd("SET_CONTROL OFF", log_path)
    ros_cmd("SHOW_RUNTIME", log_path)
    ros_cmd("SHOW_STATE_DEBUG", log_path)

def apply_safe_baseline(log_path: Path):
    with log_path.open("a") as f:
        f.write("\n===== POLICY safe_baseline =====\n")
        f.write("Bundle: controller=PID selected, control=OFF, profile=COMMAND_SAFE, model=DEFAULT/no runtime change\n")

    ros_cmd("SET_CONTROL OFF", log_path)
    ros_cmd("APPLY_COMM_PROFILE COMMAND_SAFE", log_path)
    ros_cmd("SET_CONTROLLER PID", log_path)
    ros_cmd("SHOW_COMM_STATUS", log_path)
    ros_cmd("SHOW_RUNTIME", log_path)
    ros_cmd("SHOW_STATE_DEBUG", log_path)

def apply_mpc_model_A(log_path: Path):
    with log_path.open("a") as f:
        f.write("\n===== POLICY mpc_model_A =====\n")
        f.write("Bundle: controller=MPC, model=E5_MODEL_A, profile=NORMAL, run target=70\n")

    ros_cmd("SET_CONTROL OFF", log_path)
    ros_cmd("APPLY_COMM_PROFILE NORMAL", log_path)
    ros_cmd("SET_CONTROLLER MPC", log_path)

    ros_cmd("REGISTER_MODEL E5_MODEL_A 0.895 0.093 0.200", log_path)
    ros_cmd("ACTIVATE_MODEL E5_MODEL_A", log_path)
    ros_cmd("BIND_CONTROLLER_MODEL MPC E5_MODEL_A", log_path)

    ros_cmd("SHOW_MODEL_DEBUG", log_path)
    ros_cmd("SHOW_BINDING", log_path)
    ros_cmd("SHOW_COMM_STATUS", log_path)
    ros_cmd("SHOW_RUNTIME", log_path)
    ros_cmd("SHOW_STATE_DEBUG", log_path)

    run_motor_window(log_path, target=70, seconds=5)

def apply_uploaded_controller(log_path: Path, scenario: str, wasm_name: str):
    exp_dir = Path("experiments/article_E5_policy_bundles")
    wasm_path = exp_dir / "controllers" / wasm_name
    package_name = "E5_" + scenario.upper()

    with log_path.open("a") as f:
        f.write(f"\n===== POLICY {scenario} =====\n")
        f.write(f"Bundle: controller=UPLOADED_PID({wasm_name}), profile=NORMAL, target=70\n")
        f.write("Note: uploaded controller ABI does not directly consume runtime model parameters.\n")

    if not wasm_path.exists():
        raise FileNotFoundError(f"Missing WASM file: {wasm_path}")

    ros_cmd("SET_CONTROL OFF", log_path)
    ros_cmd("APPLY_COMM_PROFILE NORMAL", log_path)

    # Return to native mode before replacing uploaded runtime.
    ros_cmd("SET_CONTROLLER PID", log_path)
    ros_cmd("UNLOAD_UPLOADED_PID_RUNTIME", log_path)

    upload_wasm(wasm_path, package_name, log_path)

    ros_cmd("LOAD_UPLOADED_PID_RUNTIME", log_path)
    ros_cmd("CHECK_UPLOADED_RUNTIME", log_path)
    ros_cmd("SET_CONTROLLER UPLOADED_PID", log_path)

    ros_cmd("SHOW_COMM_STATUS", log_path)
    ros_cmd("SHOW_RUNTIME", log_path)
    ros_cmd("SHOW_RUNTIME_MIN", log_path)
    ros_cmd("SHOW_STATE_DEBUG", log_path)

    run_motor_window(log_path, target=70, seconds=5)

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--scenario", required=True)
    parser.add_argument("--log", required=True)
    args = parser.parse_args()

    log_path = Path(args.log)
    log_path.parent.mkdir(parents=True, exist_ok=True)

    if args.scenario == "safe_baseline":
        apply_safe_baseline(log_path)
    elif args.scenario == "mpc_model_A":
        apply_mpc_model_A(log_path)
    elif args.scenario == "uploaded_smooth":
        apply_uploaded_controller(log_path, "uploaded_smooth", "smooth_duty.wasm")
    elif args.scenario == "uploaded_deadband":
        apply_uploaded_controller(log_path, "uploaded_deadband", "deadband.wasm")
    elif args.scenario == "uploaded_stiction":
        apply_uploaded_controller(log_path, "uploaded_stiction", "stiction_aware.wasm")
    else:
        raise SystemExit(f"Unknown scenario: {args.scenario}")

if __name__ == "__main__":
    main()
