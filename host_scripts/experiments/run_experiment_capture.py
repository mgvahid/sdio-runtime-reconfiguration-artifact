#!/usr/bin/env python3

import argparse
import subprocess
from pathlib import Path

def run(cmd):
    print(" ".join(cmd))
    return subprocess.check_output(cmd, text=True).strip()

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--name", required=True)
    parser.add_argument("--controller", default="unknown")
    parser.add_argument("--model", default="unknown")
    parser.add_argument("--telemetry-samples", type=int, default=200)
    parser.add_argument("--event-count", type=int, default=0)
    args = parser.parse_args()

    tools_dir = Path(__file__).parent

    session = run([
        "python3", str(tools_dir / "create_experiment_session.py"),
        "--name", args.name,
        "--controller", args.controller,
        "--model", args.model,
        "--resource-json", str(Path.home() / "microros_official/firmware/build/sdio_resource_baseline.json"),
    ])

    run([
        "python3", str(tools_dir / "record_telemetry.py"),
        "--session", session,
        "--samples", str(args.telemetry_samples),
    ])

    if args.event_count > 0:
        run([
            "python3", str(tools_dir / "record_events.py"),
            "--session", session,
            "--events", str(args.event_count),
        ])

    run([
        "python3", str(tools_dir / "parse_telemetry.py"),
        "--session", session,
    ])

    run([
        "python3", str(tools_dir / "export_identification_dataset.py"),
        "--session", session,
    ])

    run([
        "python3", str(tools_dir / "update_manifest.py"),
        "--session", session,
    ])

    run([
        "python3", str(tools_dir / "validate_experiment.py"),
        "--session", session,
        "--min-samples", str(args.telemetry_samples),
    ])    

    print(f"Experiment complete: {session}")

if __name__ == "__main__":
    main()
