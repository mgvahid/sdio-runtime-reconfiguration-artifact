#!/usr/bin/env python3
import argparse
import subprocess
import time
from pathlib import Path

def ros_pub(topic: str, cmd: str, log_path: Path, delay: float):
    ts = time.strftime("%Y-%m-%dT%H:%M:%S%z")
    line = f"[{ts}] SEND: {cmd}\n"
    with log_path.open("a") as f:
        f.write(line)
    print(line, end="")

    result = subprocess.run(
        [
            "ros2", "topic", "pub", topic, "std_msgs/msg/String",
            "{data: '" + cmd + "'}",
            "--times", "1",
        ],
        stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT,
        text=True,
    )

    with log_path.with_name("upload_pub_stdout.log").open("a") as f:
        f.write(f"\n--- CMD: {cmd} ---\n")
        f.write(result.stdout)

    time.sleep(delay)

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--topic", default="/sdio/mcu41/config_cmd")
    parser.add_argument("--wasm", required=True)
    parser.add_argument("--name", default="ARTICLE_E2_SMOOTH")
    parser.add_argument("--chunk-bytes", type=int, default=48)
    parser.add_argument("--delay", type=float, default=0.12)
    args = parser.parse_args()

    wasm_path = Path(args.wasm)
    data = wasm_path.read_bytes()
    size = len(data)
    checksum = sum(data) & 0xffffffff

    log_path = wasm_path.parent / "upload_commands_sent.log"
    if log_path.exists():
        log_path.unlink()

    print(f"Uploading: {wasm_path}")
    print(f"Package name: {args.name}")
    print(f"Size: {size}")
    print(f"Checksum: {checksum}")
    print(f"Chunk bytes: {args.chunk_bytes}")

    ros_pub(args.topic, f"BEGIN_PACKAGE {args.name} {size} {checksum}", log_path, args.delay)

    offset = 0
    chunk_count = 0
    while offset < size:
        chunk = data[offset:offset + args.chunk_bytes]
        hexdata = chunk.hex()
        ros_pub(args.topic, f"PACKAGE_HEX_CHUNK {offset} {hexdata}", log_path, args.delay)
        offset += len(chunk)
        chunk_count += 1

    ros_pub(args.topic, "END_PACKAGE", log_path, args.delay)
    ros_pub(args.topic, "SHOW_PACKAGE_UPLOAD", log_path, args.delay)
    ros_pub(args.topic, "SHOW_UPLOADED_PACKAGE", log_path, args.delay)

    print(f"Upload commands completed. Chunks sent: {chunk_count}")

if __name__ == "__main__":
    main()
