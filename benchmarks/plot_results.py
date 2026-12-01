#!/usr/bin/env python3
"""Render the runtime, states, and memory comparisons from results.csv."""

import argparse
import csv
import math
from pathlib import Path

import matplotlib

matplotlib.use("Agg")

import matplotlib.pyplot as plt
from matplotlib.lines import Line2D
from matplotlib.patches import Patch
from matplotlib.ticker import FuncFormatter, MaxNLocator, MultipleLocator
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
GRID = "#27394F"
SHOWCASE_MAPS = ("big_6", "big_8", "big_9", "big_13")


def compact(value, _position):
    if value >= 1_000_000:
        return f"{value / 1_000_000:g}M"
    if value >= 1_000:
        return f"{value / 1_000:g}k"
    return f"{value:g}"


def style_axis(axis, title, grid_axis):
    axis.set_title(title, loc="left", fontsize=16, fontweight="bold", color=TEXT, pad=12)
    axis.set_facecolor(PANEL)
    axis.set_axisbelow(True)
    axis.grid(axis=grid_axis, color=GRID, alpha=0.75, linewidth=0.75)
    axis.tick_params(axis="both", colors=MUTED, length=0, pad=8, labelsize=9)
    for spine in axis.spines.values():
        spine.set_visible(False)


def draw_metric(axis, rows, names, field, title, bottom):
    positive = []
    style_axis(axis, title, "y")
    axis.set_yscale("log")
    axis.yaxis.set_major_formatter(FuncFormatter(compact))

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


def read_results(input_csv):
    with input_csv.open(encoding="utf-8", newline="") as stream:
        suite = [row for row in csv.DictReader(stream) if row["Map"].startswith("test_cases/")]
    if not suite:
        raise SystemExit("No test_cases/ records in the benchmark CSV.")
    rows = {(row["Map"], row["Algo"]): row for row in suite}
    names = list(dict.fromkeys(row["Map"] for row in suite))
    return rows, names


def algorithm_handles():
    return [Patch(color=color, label=label) for label, color in ALGORITHMS.values()] + [
        Line2D([], [], marker="x", linestyle="None", color=TIMEOUT, label="Timeout"),
    ]


def draw_runtime_and_states(rows, names, output):
    positive_ms = [float(row["Runtime (ms)"]) for row in rows.values()
                   if row["Runtime (ms)"] and float(row["Runtime (ms)"]) > 0]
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
        handles = algorithm_handles()
        handles.append(Line2D([], [], marker="o", linestyle="None", markerfacecolor="none",
                              color=MUTED, label="Zero measured"))
        figure.legend(handles=handles, frameon=False, ncol=len(handles), loc="upper left",
                      bbox_to_anchor=(0.072, 0.852), labelcolor=TEXT, fontsize=10,
                      columnspacing=1.6, handlelength=1.25)
        figure.text(0.079, 0.061,
                    "Timeouts have no expanded-state count. Search supports up to 12 boxes.",
                    color=MUTED, fontsize=10)
        figure.savefig(output, dpi=220, facecolor=figure.get_facecolor())
        plt.close(figure)


def draw_peak_memory(axis, rows, names):
    style_axis(axis, "Peak Memory Footprint (MB)", "x")
    by_stem = {Path(name).stem: name for name in names}
    peaks = []
    for index, stem in enumerate(SHOWCASE_MAPS):
        for slot, (algorithm, (_, color)) in enumerate(ALGORITHMS.items()):
            row = rows.get((by_stem.get(stem), algorithm))
            if not row or not row["Peak Memory (KB)"]:
                continue
            memory_mb = int(row["Peak Memory (KB)"]) * 1024 / 1_000_000
            peaks.append(memory_mb)
            y = index + (slot - 1) * 0.23
            if row["Status"] == "timeout":
                axis.barh(y, memory_mb, height=0.18, color=color, alpha=0.25, hatch="///",
                          edgecolor=color, linewidth=0.7)
                axis.scatter(memory_mb, y, marker="x", color=TIMEOUT, s=23, zorder=4)
            else:
                axis.barh(y, memory_mb, height=0.18, color=color, linewidth=0)
            axis.annotate(f"{memory_mb:,.0f}", (memory_mb, y), xytext=(7, 0),
                          textcoords="offset points", color=TEXT, va="center", fontsize=10)
    if not peaks:
        axis.text(0.5, 0.5, "No showcase memory measurements", transform=axis.transAxes,
                  color=MUTED, ha="center", va="center")
    axis.set_yticks(range(len(SHOWCASE_MAPS)), SHOWCASE_MAPS)
    axis.set_ylim(len(SHOWCASE_MAPS) - 0.5, -0.5)
    axis.set_xlim(0, max(peaks, default=1) * 1.17)
    axis.xaxis.set_major_locator(MaxNLocator(nbins=7))


def draw_state_reduction(axis, rows, names):
    style_axis(axis, "State-Space Reduction Factor", "x")
    comparisons = []
    for name in names:
        bfs = rows.get((name, "bfs"))
        astar = rows.get((name, "astar"))
        if not bfs or not astar or bfs["Status"] != "solved" or astar["Status"] != "solved":
            continue
        bfs_states = int(bfs["Expanded States"] or 0)
        astar_states = int(astar["Expanded States"] or 0)
        if bfs_states > 0 and astar_states > 0:
            comparisons.append((Path(name).stem, bfs_states, astar_states))
    if not comparisons:
        axis.set_xticks([])
        axis.set_yticks([])
        axis.text(0.5, 0.5, "No test case finished in both searches", transform=axis.transAxes,
                  color=MUTED, ha="center", va="center")
        return

    ratios = [bfs / astar for _, bfs, astar in comparisons]
    upper = max(2.05, max(ratios) * 1.21)
    axis.set_xlim(0, upper)
    axis.set_ylim(len(comparisons) - 0.45, -0.55)
    axis.set_yticks(range(len(comparisons)), [name for name, _, _ in comparisons])
    axis.set_xlabel("BFS expanded states ÷ A* expanded states", color=MUTED, fontsize=10,
                    labelpad=9)
    axis.xaxis.set_major_locator(MultipleLocator(0.5) if upper < 3 else MaxNLocator(nbins=5))
    axis.xaxis.set_major_formatter(FuncFormatter(lambda value, _: f"{value:g}×"))
    axis.axvline(1, color=MUTED, linewidth=1, linestyle="--", alpha=0.8)
    for index, ((_, bfs, astar), ratio) in enumerate(zip(comparisons, ratios)):
        axis.barh(index, ratio, height=0.28, color=ALGORITHMS["astar"][1], linewidth=0)
        axis.annotate(f"{ratio:.2f}×", (ratio, index), xytext=(7, 0), textcoords="offset points",
                      color=TEXT, va="center", fontsize=12, fontweight="bold")
        axis.text(upper * 0.035, index + 0.27, f"{bfs:,} BFS  →  {astar:,} A*",
                  color=MUTED, fontsize=9, va="center")


def draw_memory_and_reduction(rows, names, output):
    with plt.rc_context({"font.family": "DejaVu Sans"}):
        figure, (memory, reduction) = plt.subplots(
            1, 2, figsize=(14.8, 6.2), gridspec_kw={"width_ratios": (1.45, 1)},
        )
        figure.patch.set_facecolor(BACKGROUND)
        figure.subplots_adjust(left=0.095, right=0.972, top=0.715, bottom=0.177, wspace=0.30)
        figure.text(0.095, 0.920, "Memory and search reduction", color=TEXT,
                    fontsize=28, fontweight="bold")
        figure.text(0.096, 0.869, "Showcase maps  /  Peak resident memory and the size of the search",
                    color=MUTED, fontsize=12)
        handles = algorithm_handles()
        figure.legend(handles=handles, frameon=False, ncol=len(handles), loc="upper left",
                      bbox_to_anchor=(0.087, 0.837), labelcolor=TEXT, fontsize=10,
                      columnspacing=1.6, handlelength=1.25)
        draw_peak_memory(memory, rows, names)
        draw_state_reduction(reduction, rows, names)
        figure.text(0.095, 0.061,
                    "Memory is peak RSS through completion or timeout. State ratios cover test cases solved by both algorithms.",
                    color=MUTED, fontsize=10)
        figure.savefig(output, dpi=220, facecolor=figure.get_facecolor())
        plt.close(figure)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--input", type=Path, default=HERE / "results.csv")
    parser.add_argument("--output", type=Path, default=HERE / "benchmark_comparison.png")
    parser.add_argument("--memory-output", type=Path, default=HERE / "memory_and_speedup.png")
    args = parser.parse_args()
    rows, names = read_results(args.input)
    draw_runtime_and_states(rows, names, args.output)
    draw_memory_and_reduction(rows, names, args.memory_output)


if __name__ == "__main__":
    main()
