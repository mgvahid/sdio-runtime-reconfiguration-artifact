#!/usr/bin/env python3

import argparse
import csv
import json
from pathlib import Path

def count_csv_rows(path):
    if not path.exists():
        return 0
    with path.open() as f:
        return max(0, sum(1 for _ in f) - 1)

def count_lines(path):
    if not path.exists():
        return 0
    with path.open() as f:
        return sum(1 for _ in f)

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--session", required=True)
    args = parser.parse_args()

    session = Path(args.session)
    manifest_path = session / "manifest.json"
    telemetry_path = session / "telemetry.csv"
    parsed_telemetry_path = session / "telemetry_parsed.csv"
    events_path = session / "events.log"

    manifest = json.loads(manifest_path.read_text())

    manifest.setdefault("files", {})
    manifest["files"]["parsed_telemetry_csv"] = "telemetry_parsed.csv"


    manifest["recording_summary"] = {
        "telemetry_samples": count_csv_rows(telemetry_path),
        "events": count_lines(events_path),
        "telemetry_bytes": telemetry_path.stat().st_size if telemetry_path.exists() else 0,
        "parsed_telemetry_rows": count_csv_rows(parsed_telemetry_path),
        "parsed_telemetry_bytes": parsed_telemetry_path.stat().st_size if parsed_telemetry_path.exists() else 0,
        "events_bytes": events_path.stat().st_size if events_path.exists() else 0,
    }

    manifest_path.write_text(json.dumps(manifest, indent=2))
    print(f"Updated manifest: {manifest_path}")

if __name__ == "__main__":
    main()
