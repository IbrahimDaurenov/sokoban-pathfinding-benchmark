#!/usr/bin/env python3
"""Bundle solver exports and benchmark statistics for the offline browser demo."""

import argparse
import json
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "benchmarks"))

from run_benchmarks import ALGORITHMS, DEFAULT_JOBS, TIME_LIMIT, collect, positive_int, write_reports


def write_data(maps, runs):
    levels = []
    for level in maps:
        results = {}
        for algorithm in ALGORITHMS:
            result = runs[level.key, algorithm]
            results[algorithm] = {
                "status": result["status"],
                "stats": result["stats"],
                "move_sequence": result["move_sequence"],
            }
        levels.append({
            "id": level.key,
            "label": level.path.stem,
            "cols": level.cols,
            "rows": level.rows,
            "grid": level.grid,
            "boxes": level.boxes,
            "runs": results,
        })
    payload = {"time_limit_seconds": TIME_LIMIT, "levels": levels}
    output = ROOT / "demo/demo_data.js"
    output.write_text("window.SOKOBAN_DEMO = " +
                      json.dumps(payload, separators=(",", ":"), ensure_ascii=True,
                                 allow_nan=False) + ";\n", encoding="utf-8")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--jobs", type=positive_int, default=DEFAULT_JOBS,
                        help=f"concurrent solver runs (default: {DEFAULT_JOBS})")
    parser.add_argument("--benchmark", action="store_true",
                        help="also write benchmark reports from this run")
    args = parser.parse_args()
    maps, runs = collect(args.jobs)
    if args.benchmark:
        write_reports(maps, runs, args.jobs)
    write_data(maps, runs)


if __name__ == "__main__":
    main()
