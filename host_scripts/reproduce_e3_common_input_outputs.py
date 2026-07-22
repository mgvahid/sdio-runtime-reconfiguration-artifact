#!/usr/bin/env python3
"""Recompute the E3 source-level common input/output matrix on a Linux host."""

import argparse
import csv
import ctypes
from pathlib import Path
import subprocess
import sys
import tempfile

CONTROLLERS = (
    "smooth_duty",
    "deadband",
    "stiction_aware",
    "rule_based",
    "lookup_table",
    "gain_scheduled",
)

CASES = (
    ("C1", 70, 70, 80),
    ("C2", 62, 70, 80),
    ("C3", 55, 70, 80),
    ("C4", 35, 70, 80),
    ("C5", 85, 70, 80),
    ("C6", 95, 70, 80),
    ("C7", 0, 70, 0),
    ("C8", 40, 45, 60),
    ("C9", 70, 95, 50),
)


def main() -> int:
    artifact_root = Path(__file__).resolve().parents[1]
    parser = argparse.ArgumentParser()
    parser.add_argument(
        "--source-dir",
        type=Path,
        default=artifact_root / "controllers" / "e3_c_sources",
    )
    parser.add_argument("--cc", default="gcc")
    args = parser.parse_args()

    outputs = {case[0]: [] for case in CASES}

    with tempfile.TemporaryDirectory(prefix="sdio-e3-harness-") as tmp:
        tmpdir = Path(tmp)
        for controller in CONTROLLERS:
            source = args.source_dir / f"{controller}.c"
            library = tmpdir / f"{controller}.so"
            subprocess.run(
                [
                    args.cc,
                    "-std=c99",
                    "-Wall",
                    "-Wextra",
                    "-O2",
                    "-shared",
                    "-fPIC",
                    str(source),
                    "-o",
                    str(library),
                ],
                check=True,
            )
            module = ctypes.CDLL(str(library))
            update = module.controller_update
            update.argtypes = (ctypes.c_int, ctypes.c_int, ctypes.c_int)
            update.restype = ctypes.c_int

            for case_id, speed, target, prev_duty in CASES:
                outputs[case_id].append(update(speed, target, prev_duty))

    writer = csv.writer(sys.stdout, lineterminator="\n")
    writer.writerow(
        ("case_id", "speed", "target", "prev_duty", *CONTROLLERS)
    )
    for case_id, speed, target, prev_duty in CASES:
        writer.writerow(
            (case_id, speed, target, prev_duty, *outputs[case_id])
        )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
