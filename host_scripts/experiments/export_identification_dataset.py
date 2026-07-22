#!/usr/bin/env python3

import argparse
import csv
from pathlib import Path


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--session", required=True)
    args = parser.parse_args()

    session = Path(args.session)
    parsed_path = session / "telemetry_parsed.csv"
    out_path = session / "identification_dataset.csv"

    rows_written = 0

    with parsed_path.open() as fin, out_path.open("w", newline="") as fout:
        reader = csv.DictReader(fin)
        writer = csv.DictWriter(
            fout,
            fieldnames=[
                "time_s",
                "duty",
                "measured_speed",
                "filtered_speed",
                "target_speed",
                "control_enabled"
            ]
        )
        writer.writeheader()

        first_timestamp = None

        for row in reader:
            duty = float(row["duty"])
            measured_speed = float(row["measured_speed"])
            filtered_speed = float(row["filtered_speed"])
            target_speed = float(row["target_speed"])

            # Current firmware telemetry does not publish control_enabled.
            # For identification export, derive an approximate active flag from duty.
            # A future firmware update should publish control_enabled explicitly.
            control_enabled = 1 if duty > 0 else 0

            # Keep useful plant-response rows only.
            # This removes fully idle samples before/after the experiment.
            if duty == 0 and measured_speed == 0 and filtered_speed == 0 and target_speed == 0:
                continue

            timestamp_ms = float(row["timestamp_ms"])

            if first_timestamp is None:
                first_timestamp = timestamp_ms

            time_s = (timestamp_ms - first_timestamp) / 1000.0

            writer.writerow({
                "time_s": f"{time_s:.6f}",
                "duty": row["duty"],
                "measured_speed": row["measured_speed"],
                "filtered_speed": row["filtered_speed"],
                "target_speed": row["target_speed"],
                "control_enabled": control_enabled,
            })

            rows_written += 1

    print(f"Identification dataset written: {out_path}")
    print(f"Rows: {rows_written}")


if __name__ == "__main__":
    main()
