# Sokoban Solver & Pathfinding Benchmark

A high-performance C++17 Sokoban state-space solver comparing **BFS**, **Dijkstra**, and **A\***. Replay solutions, compare search metrics, or solve a puzzle yourself in the interactive HTML5 Canvas visualizer.

## Visual showcase

![Interactive Visualizer](docs/demo_preview.png)

Open [demo/index.html](demo/index.html) in a browser for animated playback, side-by-side algorithm stats, and manual play.

## Benchmark comparison

![Benchmark Comparison](benchmarks/benchmark_comparison.png)

- **A* solved `big_13` in 144 ms.** BFS and Dijkstra both hit the 20-second limit.
- **7.55× fewer expanded states on `big_8`.** A* expanded 72,045 states and BFS expanded 544,217.
- **A* took about one-tenth of Dijkstra’s time on `big_6`.** Both reached a weighted cost of 253 in 207 ms and 2.11 s, respectively.
- **13 of 14 valid test-suite maps solved by A*.** All three algorithms timed out on `big_11`.

| Map | Board | BFS | Dijkstra | A* | A* cost |
| --- | --- | ---: | ---: | ---: | ---: |
| `big_7` | 16×14 | Timeout | Timeout | 19.67 s | 785 |
| `big_11` | 19×14 | Timeout | Timeout | Timeout | — |
| `big_12` | 16×16 | Timeout | Timeout | 10.94 s | 217 |
| `big_13` | 16×15 | Timeout | Timeout | 144 ms | 87 |
| `big_15` | 25×14 | Timeout | Timeout | 2.73 s | 196 |

See the [full benchmark results](benchmarks/results.md) for all 69 runs, peak memory, and how expanded states are counted.

## Core engineering

- 64-bit randomized XOR-shift Zobrist hashing with a flat visited table.
- Static dead-square detection and dynamic 2×2 freeze-deadlock pruning.
- Admissible bipartite matching strengthens Manhattan distances with reverse pushes and lower bounds on player walking.
- Zero heap allocations in successor generation. Search storage grows between expansions.

## Quick start

```sh
make
./sokoban --map test_cases/big_13.in --algo astar
xdg-open demo/index.html
```
