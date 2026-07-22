#!/usr/bin/env python3

import argparse
import csv
from pathlib import Path

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--session", required=True)
    args = parser.parse_args()

    session = Path(args.session)
    raw_path = session / "telemetry.csv"
    parsed_path = session / "telemetry_parsed.csv"

    rows = []

    with raw_path.open() as f:
        reader = csv.DictReader(f)
        for r in reader:
            raw = r["raw"].strip()
            if not raw:
                continue
            values = [v.strip() for v in raw.split(",")]
            rows.append(values)

    max_cols = max(len(r) for r in rows) if rows else 0

    # -----------------------------
    # SDIO telemetry header mapping
    # -----------------------------
    sdio_headers = [
        "timestamp_ms",
        "period_ms",
        "duty",
        "encoder_count",
        "encoder_delta",
        "measured_speed",
        "filtered_speed",
        "predicted_next_speed",
        "prediction_error",
        "filtered_prediction_error",
        "target_speed",
        "mpc_best_cost",
        "mpc_best_predicted_speed",
        "controller_mode",
        "pid_kp",
        "pid_ki",
        "pid_kd",
        "model_a_scaled",
        "model_b_scaled",
        "filter_alpha_scaled",
        "mpc_horizon",
        "effort_lambda_scaled",
        "neighbor_weight_scaled",
        "mpc_tracking_cost",
        "mpc_effort_cost",
        "mpc_neighbor_cost"
    ]

    if max_cols <= len(sdio_headers):
        headers = sdio_headers[:max_cols]
    else:
        headers = sdio_headers + [
            f"field_{i}" for i in range(len(sdio_headers), max_cols)
        ]

    with parsed_path.open("w", newline="") as f:
        writer = csv.writer(f)
        writer.writerow(headers)
        for r in rows:
            writer.writerow(r + [""] * (max_cols - len(r)))

    print(f"Parsed telemetry written: {parsed_path}")
    print(f"Rows: {len(rows)}")
    print(f"Columns: {max_cols}")

if __name__ == "__main__":
    main()
