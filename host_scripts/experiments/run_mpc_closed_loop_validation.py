#!/usr/bin/env python3

import argparse
import csv
import subprocess
import time
from pathlib import Path

import rclpy
from rclpy.node import Node
from std_msgs.msg import String
from rclpy.qos import QoSProfile, ReliabilityPolicy, HistoryPolicy


class IdentificationExperiment(Node):
    def __init__(self, session_dir, samples):
        super().__init__("sdio_identification_experiment")
        self.samples = samples
        self.count = 0
        self.recording = False

        telemetry_qos = QoSProfile(
            history=HistoryPolicy.KEEP_LAST,
            depth=100,
            reliability=ReliabilityPolicy.BEST_EFFORT
        )

        command_qos = QoSProfile(
            history=HistoryPolicy.KEEP_LAST,
            depth=10,
            reliability=ReliabilityPolicy.RELIABLE
        )

        self.pub = self.create_publisher(
            String,
            "/sdio/mcu41/config_cmd",
            command_qos
        )

        self.sub = self.create_subscription(
            String,
            "/sdio/mcu41/telemetry",
            self.telemetry_cb,
            telemetry_qos
        )

        self.file = (session_dir / "telemetry.csv").open("w", newline="")
        self.writer = csv.writer(self.file)
        self.writer.writerow(["raw"])

    def send_cmd(self, text):
        msg = String()
        msg.data = text
        self.pub.publish(msg)
        print(f"CMD: {text}")
        time.sleep(0.25)

    def telemetry_cb(self, msg):
        if not self.recording:
            return
        if not msg.data:
            return

        self.writer.writerow([msg.data])
        self.count += 1

    def close(self):
        self.file.flush()
        self.file.close()


def run(cmd):
    print(" ".join(cmd))
    return subprocess.check_output(cmd, text=True).strip()


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--name", required=True)
    parser.add_argument("--controller", default="PID_NATIVE")
    parser.add_argument("--model", default="DEFAULT")
    parser.add_argument("--samples", type=int, default=500)
    parser.add_argument("--targets", default="40,60,80,50,70,80,60,0")
    parser.add_argument("--hold-sec", type=float, default=5.0)
    args = parser.parse_args()

    tools_dir = Path(__file__).parent

    session = run([
        "python3", str(tools_dir / "create_experiment_session.py"),
        "--name", args.name,
        "--controller", args.controller,
        "--model", args.model,
        "--resource-json", "/root/microros_official/firmware/build/sdio_resource_baseline.json",
    ])

    session_dir = Path(session)

    rclpy.init()
    node = IdentificationExperiment(session_dir, args.samples)

    try:
        for _ in range(10):
            rclpy.spin_once(node, timeout_sec=0.1)

        node.send_cmd("SET_CONTROL OFF")
        node.send_cmd("SET_OPEN_LOOP OFF")
        node.send_cmd("SET_CONTROLLER MPC")
        node.send_cmd("SET_TARGET 0")

        node.recording = True

        node.send_cmd("SET_CONTROL ON")

        targets = [x.strip() for x in args.targets.split(",") if x.strip()]

        for target in targets:
            node.send_cmd(f"SET_TARGET {target}")
            time.sleep(args.hold_sec)

            end_time = time.monotonic() + args.hold_sec
            while time.monotonic() < end_time and node.count < args.samples:
                rclpy.spin_once(node, timeout_sec=0.1)

            if node.count >= args.samples:
                break

        node.send_cmd("SET_CONTROL OFF")
        node.send_cmd("SET_TARGET 0")

        if node.count < args.samples:
            print(
                f"WARNING: requested {args.samples} samples, "
                f"recorded {node.count}. Continuing with available samples."
            )

    finally:
        node.close()
        node.destroy_node()
        rclpy.shutdown()

    run(["python3", str(tools_dir / "parse_telemetry.py"), "--session", session])
    run(["python3", str(tools_dir / "export_identification_dataset.py"), "--session", session])
    run(["python3", str(tools_dir / "update_manifest.py"), "--session", session])
    min_identification_samples = max(30, int(args.samples * 0.15))

    run([
        "python3",
        str(tools_dir / "validate_experiment.py"),
        "--session",
        session,
        "--min-samples",
        str(min_identification_samples),
    ])    

    print(f"Experiment complete: {session}")


if __name__ == "__main__":
    main()
