#!/usr/bin/env python3

import argparse
import csv
from pathlib import Path

import rclpy
from rclpy.node import Node
from std_msgs.msg import String


class TelemetryRecorder(Node):
    def __init__(self, topic, output_csv, max_samples):
        super().__init__("sdio_telemetry_recorder")
        self.output_csv = output_csv
        self.max_samples = max_samples
        self.count = 0
        self.done = False

        self.file = self.output_csv.open("w", newline="")
        self.writer = csv.writer(self.file)
        self.writer.writerow(["raw"])

        self.sub = self.create_subscription(
            String,
            topic,
            self.callback,
            10
        )

    def callback(self, msg):
        if not msg.data:
            return

        self.writer.writerow([msg.data])
        self.count += 1

        if self.count >= self.max_samples:
            self.done = True

    def close(self):
        self.file.flush()
        self.file.close()


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--session", required=True)
    parser.add_argument("--topic", default="/sdio/mcu41/telemetry")
    parser.add_argument("--samples", type=int, default=200)
    args = parser.parse_args()

    session_dir = Path(args.session)
    telemetry_csv = session_dir / "telemetry.csv"

    rclpy.init()
    node = TelemetryRecorder(args.topic, telemetry_csv, args.samples)

    print(f"Recording {args.samples} telemetry samples from {args.topic}")
    print(f"Output: {telemetry_csv}")

    try:
        while rclpy.ok() and not node.done:
            rclpy.spin_once(node, timeout_sec=1.0)
    finally:
        node.close()
        node.destroy_node()
        rclpy.shutdown()

    print(f"Recorded samples: {node.count}")


if __name__ == "__main__":
    main()