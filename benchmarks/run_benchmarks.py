#!/usr/bin/env python3
"""Run the native solver and record search time and process peak RSS."""

import argparse
from concurrent.futures import ThreadPoolExecutor
import csv
from dataclasses import dataclass
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import tempfile
import time


ROOT = Path(__file__).resolve().parents[1]
OUTPUT = ROOT / "benchmarks"
SOLVER = ROOT / "sokoban"
ALGORITHMS = ("bfs", "dijkstra", "astar")
TIME_LIMIT = 20
FIELDS = (
    "Map", "Boxes", "Algo", "Status", "Runtime (ms)", "Expanded States",
    "Moves", "Weighted Cost", "Peak Memory (KB)",
)


@dataclass(frozen=True)
class Level:
    key: str
    path: Path
    cols: int
    rows: int
    grid: list
    boxes: int


def natural_key(path):
    return [int(part) if part.isascii() and part.isdigit() else part.lower()
            for part in re.split(r"([0-9]+)", path.name)]


def levels():
    for suite, names in (("maps", ["maps"]), ("test_cases", ["test_cases", "test cases"])):
        paths = {}
        for name in names:
            folder = ROOT / name
            if folder.is_dir():
                for path in sorted(folder.iterdir(), key=natural_key):
                    if path.is_file() and path.suffix.lower() in {".in", ".txt", ".map", ".sok"}:
                        paths.setdefault(path.name, path)
        for path in sorted(paths.values(), key=natural_key):
            lines = path.read_text(encoding="utf-8", errors="replace").splitlines()
            try:
                cols, rows = map(int, lines[0].split())
            except (ValueError, IndexError):
                cols, rows = 0, 0
            grid = lines[1:rows + 1]
            yield Level(f"{suite}/{path.name}", path, cols, rows, grid,
                        sum(row.count("B") + row.count("R") for row in grid))


def run_solver(level, algorithm):
    with tempfile.TemporaryDirectory(prefix="sokoban-run-") as directory:
        directory = Path(directory)
        peak = directory / "peak.txt"
        export = directory / "result.json"
        cmd = [
            "/usr/bin/time", "-f", "%M", "-o", peak, "timeout", "--foreground", "--kill-after=1s",
            f"{TIME_LIMIT}s", SOLVER, "--map", level.path, "--algo", algorithm,
            "--export-json", export,
        ]
        started = time.perf_counter()
        proc = subprocess.run(cmd, cwd=ROOT, capture_output=True, text=True, start_new_session=True,
                              env={**os.environ, "LC_ALL": "C"})
        sampled_ms = (time.perf_counter() - started) * 1000
        readings = peak.read_text().splitlines() if peak.exists() else []
        rss = next((int(line) for line in reversed(readings) if line.isdigit()), None)
        if proc.returncode == 0 and export.is_file():
            result = json.loads(export.read_text(encoding="utf-8"))
        else:
            if proc.returncode == 124:
                status = "timeout"
            elif proc.returncode == 137 and sampled_ms >= TIME_LIMIT * 1000:
                status = "timeout"
            else:
                status = "error"
            result = {
                "status": status, "move_sequence": "", "stats": {
                    "runtime_ms": round(sampled_ms, 3),
                    "expanded_states": None, "moves": None, "weighted_cost": None,
                },
            }
            if status == "error":
                print(f"{level.key} {algorithm}: exit {proc.returncode} {proc.stderr.strip()}",
                      flush=True)
        stats = result["stats"]
        stats["peak_memory_kb"] = rss
        if result["status"] != "solved":
            stats["moves"] = None
            stats["weighted_cost"] = None
        return result


def positive_int(value):
    number = int(value)
    if number < 1:
        raise argparse.ArgumentTypeError("expected a positive integer")
    return number


def collect(jobs=1):
    if not SOLVER.is_file() or not os.access(SOLVER, os.X_OK):
        raise SystemExit("Build ./sokoban with make first.")
    if not Path("/usr/bin/time").is_file() or not shutil.which("timeout"):
        raise SystemExit("GNU time (/usr/bin/time) and GNU timeout are required.")
    maps = list(levels())
    if not maps:
        raise SystemExit("No maps found in maps/ or test_cases/.")
    # Put large boards first so concurrent workers do not end on the same long tail.
    planned = sorted(maps, key=lambda level: level.cols * level.rows, reverse=True) if jobs > 1 else maps
    tasks = [(level, algorithm) for level in planned for algorithm in ALGORITHMS]

    def run(task):
        level, algorithm = task
        result = run_solver(level, algorithm)
        print(f"{level.key:<32} {algorithm:<8} {result['status']:<11} "
              f"{result['stats']['runtime_ms']:>10.3f} ms", flush=True)
        return result

    with ThreadPoolExecutor(max_workers=jobs) as pool:
        runs = {(level.key, algorithm): result
                for (level, algorithm), result in zip(tasks, pool.map(run, tasks))}
    return maps, runs


def table_rows(maps, runs):
    for level in maps:
        for algorithm in ALGORITHMS:
            result = runs[level.key, algorithm]
            stats = result["stats"]
            yield (
                level.key, level.boxes, algorithm, result["status"],
                f'{stats["runtime_ms"]:.3f}', stats["expanded_states"], stats["moves"],
                stats["weighted_cost"], stats["peak_memory_kb"],
            )


def write_reports(maps, runs, jobs=1):
    rows = list(table_rows(maps, runs))
    with (OUTPUT / "results.csv").open("w", encoding="utf-8", newline="") as stream:
        writer = csv.writer(stream)
        writer.writerow(FIELDS)
        writer.writerows(rows)

    with (OUTPUT / "results.md").open("w", encoding="utf-8") as stream:
        print("# Sokoban benchmark results\n", file=stream)
        print(f"Each solver process had a {TIME_LIMIT}-second limit. Runs used {jobs} "
              f"concurrent worker{'s' if jobs != 1 else ''}. Completed runtimes are solver "
              "times and timeout runtimes are wall-clock durations. Peak memory is maximum "
              "resident set size from GNU time in KiB.\n", file=stream)
        print("Weighted cost counts a walk as 1 and a push as 3 for every returned "
              "route. BFS minimizes individual moves and Dijkstra minimizes weighted cost "
              "over individual moves. A* minimizes weighted cost over push transitions "
              "with shortest walks to the push stance. On larger maps A* can prove "
              "optimality by searching backward from the goals. Expanded states include "
              "the preliminary search passes. Independent corridors use exact planning and "
              "expand zero search states. Blank measurements indicate unavailable results.\n",
              file=stream)
        print("| " + " | ".join(FIELDS) + " |", file=stream)
        print("| " + " | ".join(["---"] * len(FIELDS)) + " |", file=stream)
        for row in rows:
            print("| " + " | ".join("" if field is None else str(field).replace("|", "\\|")
                                    for field in row) + " |", file=stream)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--jobs", type=positive_int, default=1,
                        help="concurrent runs (default: one for isolated timing)")
    args = parser.parse_args()
    maps, runs = collect(args.jobs)
    write_reports(maps, runs, args.jobs)


if __name__ == "__main__":
    main()
