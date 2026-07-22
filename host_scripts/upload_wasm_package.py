#!/usr/bin/env python3
import argparse
import time
from pathlib import Path

import rclpy
from rclpy.node import Node
from std_msgs.msg import String


def checksum_sum(data: bytes) -> int:
    return sum(data) & 0xFFFFFFFF


class WasmUploader(Node):
    def __init__(self, topic: str):
        super().__init__("sdio_wasm_uploader")
        self.pub = self.create_publisher(String, topic, 10)

    def send(self, text: str, delay: float):
        msg = String()
        msg.data = text
        self.pub.publish(msg)
        print(text)
        time.sleep(delay)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--node", required=True, choices=["mcu41", "mcu42"])
    parser.add_argument("--name", required=True)
    parser.add_argument("--chunk-size", type=int, default=32)
    parser.add_argument("--delay", type=float, default=0.12)
    parser.add_argument("wasm")
    args = parser.parse_args()

    data = Path(args.wasm).read_bytes()

    if len(data) > 8192:
        raise SystemExit(f"ERR file too large: {len(data)} bytes > 8192")

    if args.chunk_size <= 0 or args.chunk_size > 64:
        raise SystemExit("ERR chunk size must be 1..64")

    checksum = checksum_sum(data)
    topic = f"/sdio/{args.node}/config_cmd"

    print(f"Uploading {args.wasm}")
    print(f"node={args.node} name={args.name} size={len(data)} checksum={checksum}")

    rclpy.init()
    uploader = WasmUploader(topic)

    time.sleep(1.0)

    uploader.send(f"BEGIN_PACKAGE {args.name} {len(data)} {checksum}", args.delay)

    for idx, off in enumerate(range(0, len(data), args.chunk_size)):
        chunk = data[off:off + args.chunk_size]
        uploader.send(f"PACKAGE_HEX_CHUNK {idx} {chunk.hex()}", args.delay)

    uploader.send("END_PACKAGE", args.delay)

    uploader.destroy_node()
    rclpy.shutdown()


if __name__ == "__main__":
    main()
