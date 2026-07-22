#!/usr/bin/env python3

import argparse
from datetime import datetime
from pathlib import Path

import rclpy
from rclpy.node import Node
from std_msgs.msg import String


class EventRecorder(Node):
    def __init__(self, topic, output_log, max_events):
        super().__init__("sdio_event_recorder")
        self.output_log = output_log
        self.max_events = max_events
        self.count = 0
        self.done = False

        self.file = self.output_log.open("w")

        self.sub = self.create_subscription(
            String,
            topic,
            self.callback,
            10
        )

    def callback(self, msg):
        if not msg.data:
            return

        timestamp = datetime.now().isoformat(timespec="milliseconds")
        self.file.write(f"{timestamp} {msg.data}\n")
        self.file.flush()

        self.count += 1

        if self.max_events > 0 and self.count >= self.max_events:
            self.done = True

    def close(self):
        self.file.flush()
        self.file.close()


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--session", required=True)
    parser.add_argument("--topic", default="/sdio/mcu41/event")
    parser.add_argument("--events", type=int, default=20)
    args = parser.parse_args()

    session_dir = Path(args.session)
    events_log = session_dir / "events.log"

    rclpy.init()
    node = EventRecorder(args.topic, events_log, args.events)

    print(f"Recording events from {args.topic}")
    print(f"Output: {events_log}")
    print(f"Event limit: {args.events}")

    try:
        while rclpy.ok() and not node.done:
            rclpy.spin_once(node, timeout_sec=1.0)
    finally:
        node.close()
        node.destroy_node()
        rclpy.shutdown()

    print(f"Recorded events: {node.count}")


if __name__ == "__main__":
    main()
