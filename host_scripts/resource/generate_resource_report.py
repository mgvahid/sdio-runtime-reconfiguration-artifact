#!/usr/bin/env python3

import json
import sys
from pathlib import Path

if len(sys.argv) != 3:
    print("Usage: generate_resource_report.py baseline.json report.md")
    sys.exit(1)

baseline_path = Path(sys.argv[1])
report_path = Path(sys.argv[2])

b = json.loads(baseline_path.read_text())

status = b["resource_status"]

report = []
report.append("# SDIO Resource Report")
report.append("")
report.append("## Summary")
report.append("")
report.append(f"- Resource status: **{status}**")
report.append(f"- Flash text: `{b['flash_text_bytes']}` bytes")
report.append(f"- Data: `{b['data_bytes']}` bytes")
report.append(f"- BSS: `{b['bss_bytes']}` bytes")
report.append(f"- Static RAM used: `{b['static_ram_bytes']}` bytes")
report.append(f"- Static SRAM free: `{b['static_ram_free_bytes']}` bytes")
report.append("")
report.append("## Thresholds")
report.append("")
report.append(f"- Warning threshold: `{b['static_ram_warning_threshold_bytes']}` bytes free")
report.append(f"- Critical threshold: `{b['static_ram_critical_threshold_bytes']}` bytes free")
report.append("")
report.append("## Largest RAM Symbols")
report.append("")
report.append("| Symbol | Type | Size (bytes) |")
report.append("|---|---:|---:|")

for s in reversed(b["top_ram_symbols"][-20:]):
    report.append(f"| `{s['name']}` | `{s['type']}` | {s['size_bytes']} |")

report.append("")
report.append("## Interpretation")
report.append("")

if status == "OK":
    report.append("The firmware has acceptable static SRAM headroom.")
elif status == "CAUTION":
    report.append(
        "The firmware is functional but static SRAM headroom is limited. "
        "Future features should be checked carefully before deployment."
    )
else:
    report.append(
        "The firmware is in a critical memory condition. "
        "New features should not be added before reducing static RAM usage."
    )

report_path.parent.mkdir(parents=True, exist_ok=True)
report_path.write_text("\n".join(report))

print(f"SDIO resource report written: {report_path}")
