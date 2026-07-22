#!/usr/bin/env python3
import json
import os
import subprocess
import sys
from pathlib import Path

def run(cmd):
    return subprocess.check_output(cmd, text=True).strip()

def main():
    if len(sys.argv) != 5:
        print("Usage: extract_resource_baseline.py <elf> <size_tool> <nm_tool> <out_json>")
        sys.exit(1)

    elf = Path(sys.argv[1])
    size_tool = Path(sys.argv[2])
    nm_tool = Path(sys.argv[3])
    out_json = Path(sys.argv[4])

    size_out = run([str(size_tool), str(elf)])
    lines = size_out.splitlines()
    values = lines[-1].split()

    text = int(values[0])
    data = int(values[1])
    bss = int(values[2])
    dec = int(values[3])

    static_ram = data + bss

    board_profile = os.environ.get(
        "SDIO_BOARD_PROFILE",
        str(Path(__file__).parent / "boards" / "nucleo_f746zg.json")
    )

    with open(board_profile) as f:
        board = json.load(f)

    sram_total = board["memory"]["sram_bytes"]
    warning_threshold = board["resource_thresholds"]["warning_ram_free_bytes"]
    critical_threshold = board["resource_thresholds"]["critical_ram_free_bytes"]

    static_ram_free = sram_total - static_ram

    # -------------------------------
    # Added resource status logic
    # -------------------------------
    if static_ram_free < critical_threshold:
        resource_status = "CRITICAL"
    elif static_ram_free < warning_threshold:
        resource_status = "CAUTION"
    else:
        resource_status = "OK"

    nm_out = run([
        str(nm_tool),
        "--print-size",
        "--size-sort",
        "--radix=d",
        str(elf),
    ])

    ram_symbols = []
    for line in nm_out.splitlines():
        parts = line.split()
        if len(parts) >= 4:
            size = int(parts[1])
            symbol_type = parts[2]
            name = parts[3]
            if symbol_type in ("B", "b", "D", "d"):
                ram_symbols.append({
                    "name": name,
                    "type": symbol_type,
                    "size_bytes": size,
                })

    baseline = {
        "elf": str(elf),
        "board": board["board"],
        "flash_text_bytes": text,
        "data_bytes": data,
        "bss_bytes": bss,
        "total_image_bytes": dec,
        "static_ram_bytes": static_ram,
        "sram_total_bytes": sram_total,
        "static_ram_free_bytes": static_ram_free,

        # -----------------------------------------
        # Added new fields inside baseline dictionary
        # -----------------------------------------
        "resource_status": resource_status,
        "static_ram_warning_threshold_bytes": warning_threshold,
        "static_ram_critical_threshold_bytes": critical_threshold,

        "top_ram_symbols": ram_symbols[-40:],
    }

    out_json.parent.mkdir(parents=True, exist_ok=True)
    out_json.write_text(json.dumps(baseline, indent=2))

    print(f"SDIO resource baseline written: {out_json}")

if __name__ == "__main__":
    main()
