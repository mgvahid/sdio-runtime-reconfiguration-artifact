#!/usr/bin/env python3

import argparse
import csv
import json
from pathlib import Path


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--session", required=True)
    parser.add_argument("--expected-ms", type=float, default=72.0)
    parser.add_argument("--drop-factor", type=float, default=3.0)
    args = parser.parse_args()

    session = Path(args.session)
    telemetry_path = session / "telemetry_parsed.csv"
    report_path = session / "telemetry_integrity.json"

    timestamps = []

    with telemetry_path.open() as f:
        reader = csv.DictReader(f)
        for row in reader:
            timestamps.append(float(row["timestamp_ms"]))

    if len(timestamps) < 2:
        raise RuntimeError("Not enough telemetry samples")

    gaps = [
        (timestamps[i] - timestamps[i - 1])
        for i in range(1, len(timestamps))
    ]

    avg_gap = sum(gaps) / len(gaps)
    min_gap = min(gaps)
    max_gap = max(gaps)

    suspicious_gaps = [
        g for g in gaps
        if g > args.expected_ms * args.drop_factor
    ]

    estimated_missing = sum(
        max(0, round(g / args.expected_ms) - 1)
        for g in suspicious_gaps
    )

    effective_rate_hz = 1000.0 / avg_gap if avg_gap > 0 else 0.0

    report = {
        "samples": len(timestamps),
        "expected_period_ms": args.expected_ms,
        "avg_gap_ms": avg_gap,
        "min_gap_ms": min_gap,
        "max_gap_ms": max_gap,
        "effective_rate_hz": effective_rate_hz,
        "suspicious_gap_count": len(suspicious_gaps),
        "estimated_missing_samples": estimated_missing,
        "largest_gaps_ms": sorted(gaps, reverse=True)[:10],
    }

    report_path.write_text(json.dumps(report, indent=2))

    print("SDIO Telemetry Integrity")
    print("========================")
    print(f"Samples: {report['samples']}")
    print(f"Average gap: {avg_gap:.3f} ms")
    print(f"Min gap: {min_gap:.3f} ms")
    print(f"Max gap: {max_gap:.3f} ms")
    print(f"Effective rate: {effective_rate_hz:.3f} Hz")
    print(f"Suspicious gaps: {len(suspicious_gaps)}")
    print(f"Estimated missing samples: {estimated_missing}")
    print(f"Report: {report_path}")


if __name__ == "__main__":
    main()
