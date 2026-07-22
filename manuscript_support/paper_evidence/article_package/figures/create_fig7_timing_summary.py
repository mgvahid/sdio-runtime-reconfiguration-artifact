#!/usr/bin/env python3
from pathlib import Path
import matplotlib.pyplot as plt

out_dir = Path("paper_evidence/article_package/figures")
out_dir.mkdir(parents=True, exist_ok=True)

labels = [
    "Profile\nreconfig",
    "Uploaded\nsmooth CTRL",
    "Native MPC\nNORMAL CTRL",
    "Native MPC\nDMPC CTRL",
    "Control thread\navg period",
]

# Representative values from E7, converted to milliseconds.
values_ms = [
    0.013,
    0.040,
    1.88,
    1.93,
    10.5,
]

fig, ax = plt.subplots(figsize=(8.0, 4.6))
bars = ax.bar(labels, values_ms)

ax.set_yscale("log")
ax.set_ylabel("Time (ms, log scale)")
ax.set_title("Fig. 7 — Runtime Diagnostic Timing Summary")

for bar, value in zip(bars, values_ms):
    ax.text(
        bar.get_x() + bar.get_width() / 2,
        value * 1.08,
        f"{value:g} ms",
        ha="center",
        va="bottom",
        fontsize=9,
    )

ax.grid(True, axis="y", which="both", linestyle="--", linewidth=0.5)
fig.tight_layout()

fig.savefig(out_dir / "fig7_runtime_diagnostic_timing_summary.svg")
fig.savefig(out_dir / "fig7_runtime_diagnostic_timing_summary.pdf")
fig.savefig(out_dir / "fig7_runtime_diagnostic_timing_summary.png", dpi=300)

print("Saved:")
print(out_dir / "fig7_runtime_diagnostic_timing_summary.svg")
print(out_dir / "fig7_runtime_diagnostic_timing_summary.pdf")
print(out_dir / "fig7_runtime_diagnostic_timing_summary.png")
