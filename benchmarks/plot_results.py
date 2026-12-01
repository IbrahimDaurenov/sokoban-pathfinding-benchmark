#!/usr/bin/env python3
"""Render the test-suite benchmark comparison from results.csv."""

import argparse
import csv
import math
from pathlib import Path

import matplotlib

matplotlib.use("Agg")

import matplotlib.pyplot as plt
from matplotlib.lines import Line2D
from matplotlib.patches import Patch
from matplotlib.ticker import FuncFormatter
from run_benchmarks import TIME_LIMIT


HERE = Path(__file__).resolve().parent
ALGORITHMS = {
    "bfs": ("BFS", "#6EA8F7"),
    "dijkstra": ("Dijkstra", "#C59BFA"),
    "astar": ("A*", "#4DE0B4"),
}
BACKGROUND = "#0B1220"
PANEL = "#101B2C"
TEXT = "#E7F1FF"
MUTED = "#9AAEC8"
TIMEOUT = "#FF9B7F"


def compact(value, _position):
    if value >= 1_000_000:
        return f"{value / 1_000_000:g}M"
    if value >= 1_000:
        return f"{value / 1_000:g}k"
    return f"{value:g}"


def draw_metric(axis, rows, names, field, title, bottom):
    positive = []
    axis.set_title(title, loc="left", fontsize=16, fontweight="bold", color=TEXT, pad=12)
    axis.set_facecolor(PANEL)
    axis.set_yscale("log")
    axis.set_axisbelow(True)
    axis.grid(axis="y", color="#27394F", alpha=0.75, linewidth=0.75)
    axis.yaxis.set_major_formatter(FuncFormatter(compact))
    axis.tick_params(axis="both", colors=MUTED, length=0, pad=8, labelsize=9)
    for spine in axis.spines.values():
        spine.set_visible(False)

    width = 0.21
    for slot, (key, (_, color)) in enumerate(ALGORITHMS.items()):
        for index, name in enumerate(names):
            row = rows.get((name, key))
            if not row:
                continue
            x = index + (slot - 1) * 0.25
            value = row.get(field)
            if field == "Runtime (ms)" and row["Status"] == "timeout" and value:
                y = float(value)
                positive.append(y)
                axis.bar(x, y - bottom, bottom=bottom, width=width,
                         color=color, alpha=0.15, hatch="///", edgecolor=color, linewidth=0.6)
                axis.scatter([x], [y], marker="x", color=TIMEOUT, s=31, linewidths=1.4, zorder=4)
            elif value and float(value) > 0:
                y = float(value)
                positive.append(y)
                axis.bar(x, y - bottom, bottom=bottom, width=width, color=color, linewidth=0)
            elif value:
                axis.scatter([x], [bottom * 1.55], marker="o", facecolors="none",
                             edgecolors=color, s=23, linewidths=1.2, zorder=4)
            elif row["Status"] == "timeout":
                axis.scatter([x], [bottom * 1.55], marker="x", color=TIMEOUT,
                             s=23, linewidths=1.1, zorder=4)
    top = max(positive, default=bottom * 10)
    axis.set_ylim(bottom, math.pow(10, math.ceil(math.log10(top * 1.15))))
    axis.set_xlim(-0.58, len(names) - 0.42)


def draw(input_csv, output):
    with input_csv.open(encoding="utf-8", newline="") as stream:
        suite = [row for row in csv.DictReader(stream) if row["Map"].startswith("test_cases/")]
    if not suite:
        raise SystemExit("No test_cases/ records in the benchmark CSV.")
    rows = {(row["Map"], row["Algo"]): row for row in suite}
    names = list(dict.fromkeys(row["Map"] for row in suite))
    positive_ms = [float(row["Runtime (ms)"]) for row in suite if float(row["Runtime (ms)"]) > 0]
    runtime_bottom = min(0.01, math.pow(10, math.floor(math.log10(min(positive_ms, default=0.01))) - 1))

    with plt.rc_context({"font.family": "DejaVu Sans"}):
        figure, axes = plt.subplots(2, 1, figsize=(15.2, 8.3), sharex=True)
        figure.patch.set_facecolor(BACKGROUND)
        figure.subplots_adjust(left=0.079, right=0.977, top=0.766, bottom=0.142, hspace=0.4)
        figure.text(0.079, 0.925, "Sokoban search benchmark", color=TEXT,
                    fontsize=29, fontweight="bold")
        figure.text(0.080, 0.881,
                    f"{len(names)} test cases  /  3 algorithms  /  {TIME_LIMIT}-second limit",
                    color=MUTED, fontsize=12)
        draw_metric(axes[0], rows, names, "Expanded States", "Expanded states (log scale)", 0.4)
        draw_metric(axes[1], rows, names, "Runtime (ms)", "Runtime (ms, log scale)", runtime_bottom)
        axes[1].set_xticks(range(len(names)), [Path(name).stem for name in names])
        handles = [Patch(color=color, label=label) for label, color in ALGORITHMS.values()]
        handles.extend([
            Line2D([], [], marker="x", linestyle="None", color=TIMEOUT, label="Timeout"),
            Line2D([], [], marker="o", linestyle="None", markerfacecolor="none",
                   color=MUTED, label="Zero measured"),
        ])
        figure.legend(handles=handles, frameon=False, ncol=len(handles), loc="upper left",
                      bbox_to_anchor=(0.072, 0.852), labelcolor=TEXT, fontsize=10,
                      columnspacing=1.6, handlelength=1.25)
        figure.text(0.079, 0.061,
                    "Timeouts have no expanded-state count. Search supports up to 12 boxes.",
                    color=MUTED, fontsize=10)
        figure.savefig(output, dpi=220, facecolor=figure.get_facecolor())
        plt.close(figure)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--input", type=Path, default=HERE / "results.csv")
    parser.add_argument("--output", type=Path, default=HERE / "benchmark_comparison.png")
    args = parser.parse_args()
    draw(args.input, args.output)


if __name__ == "__main__":
    main()
