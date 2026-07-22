#!/usr/bin/env python3
"""Print size, additive checksum, and SHA-256 for copied E3 WASM files."""

import csv
import hashlib
from pathlib import Path
import sys


def main() -> int:
    artifact_root = Path(__file__).resolve().parents[1]
    wasm_dir = artifact_root / "controllers" / "e3_wasm_artifacts"
    writer = csv.writer(sys.stdout, lineterminator="\n")
    writer.writerow(
        ("controller", "wasm_path", "size_bytes", "additive_checksum", "sha256")
    )
    for path in sorted(wasm_dir.glob("*.wasm")):
        data = path.read_bytes()
        relative = path.relative_to(artifact_root)
        writer.writerow(
            (
                path.stem,
                relative,
                len(data),
                sum(data) & 0xFFFFFFFF,
                hashlib.sha256(data).hexdigest(),
            )
        )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
