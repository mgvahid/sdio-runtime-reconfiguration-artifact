#!/usr/bin/env python3
import re
import sys
import csv
from pathlib import Path

PATTERN = re.compile(
    r"PERF_(?P<metric>[A-Z_]+)\s+"
    r"SAMPLES=(?P<samples>\d+)\s+"
    r"AVG=(?P<avg>\d+)\s+"
    r"MIN=(?P<min>\d+)\s+"
    r"MAX=(?P<max>\d+)"
)

def parse_log(path: Path):
    rows = []

    case_order = ["PID_NATIVE", "MPC_NATIVE"]
    perf_group_index = 0
    perf_count_in_group = 0

    with path.open("r", errors="ignore") as f:
        for line in f:
            match = PATTERN.search(line)
            if match:
                current_case = case_order[
                    min(perf_group_index, len(case_order) - 1)
                ]

                rows.append({
                    "case": current_case,
                    "metric": match.group("metric"),
                    "samples": int(match.group("samples")),
                    "avg_ns": int(match.group("avg")),
                    "min_ns": int(match.group("min")),
                    "max_ns": int(match.group("max")),
                    "avg_us": int(match.group("avg")) / 1000.0,
                    "min_us": int(match.group("min")) / 1000.0,
                    "max_us": int(match.group("max")) / 1000.0,
                })

                perf_count_in_group += 1
                if perf_count_in_group == 5:
                    perf_count_in_group = 0
                    perf_group_index += 1

    return rows

def main():
    if len(sys.argv) != 3:
        print("Usage: parse_e1_log.py <input.log> <output.csv>")
        sys.exit(1)

    input_path = Path(sys.argv[1])
    output_path = Path(sys.argv[2])

    rows = parse_log(input_path)

    output_path.parent.mkdir(parents=True, exist_ok=True)

    with output_path.open("w", newline="") as f:
        writer = csv.DictWriter(
            f,
            fieldnames=[
                "case",
                "metric",
                "samples",
                "avg_ns",
                "min_ns",
                "max_ns",
                "avg_us",
                "min_us",
                "max_us",
            ],
        )
        writer.writeheader()
        writer.writerows(rows)

    print(f"Wrote {len(rows)} rows to {output_path}")

if __name__ == "__main__":
    main()
