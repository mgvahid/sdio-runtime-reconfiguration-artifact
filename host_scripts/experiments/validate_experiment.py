#!/usr/bin/env python3

import argparse
import csv
import json
from pathlib import Path


def fail(messages, text):
    messages.append(f"FAIL: {text}")


def warn(messages, text):
    messages.append(f"WARN: {text}")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--session", required=True)
    parser.add_argument("--min-samples", type=int, default=20)
    args = parser.parse_args()

    session = Path(args.session)
    messages = []
    valid = True

    required = [
        "manifest.json",
        "telemetry.csv",
        "telemetry_parsed.csv",
        "identification_dataset.csv",
    ]

    for name in required:
        if not (session / name).exists():
            fail(messages, f"missing {name}")
            valid = False

    id_path = session / "identification_dataset.csv"

    rows = []
    if id_path.exists():
        with id_path.open() as f:
            reader = csv.DictReader(f)
            rows = list(reader)

        if len(rows) < args.min_samples:
            fail(messages, f"too few samples: {len(rows)} < {args.min_samples}")
            valid = False

        nonzero_motion = any(
            float(r["measured_speed"]) != 0 or float(r["filtered_speed"]) != 0
            for r in rows
        )

        nonzero_input = any(
            float(r["duty"]) != 0
            for r in rows
        )

        if not nonzero_motion:
            fail(messages, "all speed samples are zero")
            valid = False

        if not nonzero_input:
            warn(messages, "all duty samples are zero")

    manifest_path = session / "manifest.json"
    if manifest_path.exists():
        manifest = json.loads(manifest_path.read_text())
        manifest["validation"] = {
            "valid": valid,
            "messages": messages,
        }
        manifest_path.write_text(json.dumps(manifest, indent=2))

    print("VALID" if valid else "INVALID")
    for m in messages:
        print(m)


if __name__ == "__main__":
    main()
