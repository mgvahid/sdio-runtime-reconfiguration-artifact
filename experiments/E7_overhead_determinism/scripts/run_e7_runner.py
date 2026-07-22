#!/usr/bin/env python3
import subprocess
import time
from pathlib import Path

EXP_DIR = Path("experiments/article_E7_overhead_determinism")
LOG_DIR = EXP_DIR / "logs"
CMD_TOPIC = "/sdio/mcu41/config_cmd"

LOG_DIR.mkdir(parents=True, exist_ok=True)

def ros_cmd(cmd: str, delay: float = 0.9):
    ts = time.strftime("%Y-%m-%dT%H:%M:%S%z")
    line = f"[{ts}] SEND: {cmd}\n"
    print(line, end="")
    with (LOG_DIR / "commands_sent.log").open("a") as f:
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

    with (LOG_DIR / "command_pub_stdout.log").open("a") as f:
        f.write(f"\n--- CMD: {cmd} ---\n")
        f.write(out)

    time.sleep(delay)

def upload_wasm(wasm_path: Path, package_name: str):
    data = wasm_path.read_bytes()
    size = len(data)
    checksum = sum(data) & 0xffffffff

    ros_cmd(f"BEGIN_PACKAGE {package_name} {size} {checksum}", delay=0.15)

    offset = 0
    chunk_size = 48
    while offset < size:
        chunk = data[offset:offset + chunk_size]
        ros_cmd(f"PACKAGE_HEX_CHUNK {offset} {chunk.hex()}", delay=0.12)
        offset += len(chunk)

    ros_cmd("END_PACKAGE", delay=0.5)
    ros_cmd("SHOW_PACKAGE_UPLOAD")
    ros_cmd("SHOW_UPLOADED_PACKAGE")

def mark_phase(name: str, description: str):
    banner = f"\n===== E7_PHASE {name}: {description} =====\n"
    print(banner)
    with (LOG_DIR / "commands_sent.log").open("a") as f:
        f.write(banner)

def diagnostic_snapshot(tag: str):
    with (LOG_DIR / "commands_sent.log").open("a") as f:
        f.write(f"\n--- DIAGNOSTIC SNAPSHOT: {tag} ---\n")

    ros_cmd("SHOW_COMM_STATUS", delay=0.5)
    ros_cmd("SHOW_RUNTIME", delay=0.5)
    ros_cmd("SHOW_RUNTIME_MIN", delay=0.5)
    ros_cmd("SHOW_STATE_DEBUG", delay=0.5)
    ros_cmd("SHOW_PERF_STATS", delay=0.5)
    ros_cmd("SHOW_RECONFIG_STATS", delay=0.5)

def sample_window(seconds: int, sample_every: int = 3):
    start = time.time()
    next_sample = start

    while time.time() - start < seconds:
        now = time.time()
        if now >= next_sample:
            ros_cmd("SHOW_STATE_DEBUG", delay=0.3)
            ros_cmd("SHOW_RUNTIME_MIN", delay=0.3)
            ros_cmd("SHOW_PERF_STATS", delay=0.3)
            next_sample += sample_every
        time.sleep(0.2)

def reset_stats():
    ros_cmd("RESET_PERF_STATS", delay=0.6)
    ros_cmd("SHOW_PERF_STATS", delay=0.6)

def phase_safe_idle():
    mark_phase("safe_idle", "COMMAND_SAFE, control OFF")
    ros_cmd("SET_CONTROL OFF")
    ros_cmd("APPLY_COMM_PROFILE COMMAND_SAFE")
    ros_cmd("SET_CONTROLLER PID")
    reset_stats()
    diagnostic_snapshot("safe_idle_start")
    sample_window(seconds=12)
    diagnostic_snapshot("safe_idle_end")

def phase_normal_mpc_off():
    mark_phase("normal_mpc_off", "NORMAL profile, MPC selected, control OFF, using currently active MPC model")
    ros_cmd("SET_CONTROL OFF")
    ros_cmd("APPLY_COMM_PROFILE NORMAL")
    ros_cmd("SET_CONTROLLER MPC")
    # E7 measures infrastructure overhead. Runtime model registration/binding was already validated in E4.
    # Avoid registering a new model here because the runtime model registry may already be full from previous experiments.
    reset_stats()
    diagnostic_snapshot("normal_mpc_off_start")
    sample_window(seconds=12)
    diagnostic_snapshot("normal_mpc_off_end")

def phase_normal_mpc_on():
    mark_phase("normal_mpc_on", "NORMAL profile, native MPC, control ON")
    ros_cmd("SET_CONTROL OFF")
    ros_cmd("APPLY_COMM_PROFILE NORMAL")
    ros_cmd("SET_CONTROLLER MPC")
    ros_cmd("SET_TARGET 70")
    reset_stats()
    diagnostic_snapshot("normal_mpc_on_before_control")
    ros_cmd("SET_CONTROL ON")
    sample_window(seconds=15)
    ros_cmd("SET_CONTROL OFF")
    diagnostic_snapshot("normal_mpc_on_after_stop")

def phase_uploaded_smooth_on():
    mark_phase("uploaded_smooth_on", "NORMAL profile, uploaded smooth_duty WASM, control ON")
    wasm_path = EXP_DIR / "controllers" / "smooth_duty.wasm"

    ros_cmd("SET_CONTROL OFF")
    ros_cmd("APPLY_COMM_PROFILE NORMAL")
    ros_cmd("SET_CONTROLLER PID")
    ros_cmd("UNLOAD_UPLOADED_PID_RUNTIME")

    upload_wasm(wasm_path, "E7_SMOOTH")

    ros_cmd("LOAD_UPLOADED_PID_RUNTIME")
    ros_cmd("CHECK_UPLOADED_RUNTIME")
    ros_cmd("SET_CONTROLLER UPLOADED_PID")
    ros_cmd("SET_TARGET 70")

    reset_stats()
    diagnostic_snapshot("uploaded_smooth_on_before_control")
    ros_cmd("SET_CONTROL ON")
    sample_window(seconds=15)
    ros_cmd("SET_CONTROL OFF")
    diagnostic_snapshot("uploaded_smooth_on_after_stop")

def phase_dmpc_profile_mpc_on():
    mark_phase("dmpc_profile_mpc_on", "DMPC profile, native MPC, control ON")
    ros_cmd("SET_CONTROL OFF")
    ros_cmd("SET_CONTROLLER MPC")
    ros_cmd("APPLY_COMM_PROFILE DMPC")
    ros_cmd("SET_TARGET 70")

    reset_stats()
    diagnostic_snapshot("dmpc_profile_mpc_on_before_control")
    ros_cmd("SET_CONTROL ON")
    sample_window(seconds=15)
    ros_cmd("SET_CONTROL OFF")
    diagnostic_snapshot("dmpc_profile_mpc_on_after_stop")

def final_safe_shutdown():
    mark_phase("final_safe_shutdown", "return to non-actuating COMMAND_SAFE")
    ros_cmd("SET_CONTROL OFF")
    ros_cmd("APPLY_COMM_PROFILE COMMAND_SAFE")
    diagnostic_snapshot("final_safe_shutdown")

def main():
    phase_safe_idle()
    phase_normal_mpc_off()
    phase_normal_mpc_on()
    phase_uploaded_smooth_on()
    phase_dmpc_profile_mpc_on()
    final_safe_shutdown()

if __name__ == "__main__":
    main()
