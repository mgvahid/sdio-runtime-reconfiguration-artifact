#!/usr/bin/env python3

import argparse
import json
import shutil
import subprocess
from datetime import datetime
from pathlib import Path

def git_commit():
    try:
        return subprocess.check_output(
            ["git", "rev-parse", "HEAD"],
            text=True
        ).strip()
    except Exception:
        return "unknown"

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--name", required=True)
    parser.add_argument("--controller", default="unknown")
    parser.add_argument("--model", default="unknown")
    parser.add_argument("--board", default="nucleo_f746zg")
    parser.add_argument("--resource-json", default="/root/microros_official/firmware/build/sdio_resource_baseline.json")
    parser.add_argument("--out-dir", default="experiments")
    args = parser.parse_args()

    timestamp = datetime.now().strftime("%Y%m%d_%H%M%S")
    session_id = f"{timestamp}_{args.name}"

    session_dir = Path(args.out_dir) / session_id
    session_dir.mkdir(parents=True, exist_ok=False)

    metadata = {
        "session_id": session_id,
        "timestamp": timestamp,
        "name": args.name,
        "board": args.board,
        "controller": args.controller,
        "model": args.model,
        "git_commit": git_commit(),
        "files": {
            "telemetry_csv": "telemetry.csv",
            "events_log": "events.log",
            "manifest": "manifest.json",
            "resource_baseline": "resource_baseline.json"
        }
    }

    resource_path = Path(args.resource_json)
    if resource_path.exists():
        shutil.copy(resource_path, session_dir / "resource_baseline.json")
    else:
        metadata["resource_baseline_missing"] = True

    (session_dir / "telemetry.csv").write_text("")
    (session_dir / "events.log").write_text("")
    (session_dir / "manifest.json").write_text(json.dumps(metadata, indent=2))

    print(session_dir)

if __name__ == "__main__":
    main()
