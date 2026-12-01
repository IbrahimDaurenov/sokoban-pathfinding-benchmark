# Sokoban Solver & Pathfinding Benchmark

A procedural C++17 Sokoban solver comparing **BFS**, **Dijkstra**, and **A\***. Replay solutions or try a level in the offline HTML5 Canvas demo.

![Benchmark Comparison](benchmarks/benchmark_comparison.png)

## Benchmark snapshot

23 maps, 69 runs, and a **3-second limit** per run.

| Map | BFS | Dijkstra | A* | A* weighted cost |
| --- | ---: | ---: | ---: | ---: |
| big_6 | Timeout | Timeout | 1.85 s | 253 |
| big_8 | 657 ms | 744 ms | 742 ms | 339 |
| big_9 | 938 ms | 1.19 s | 914 ms | 216 |
| big_12 | Timeout | Timeout | Timeout | — |
| big_13 | Timeout | Timeout | 2.47 s | 87 |
| big_15 | Timeout | Timeout | Timeout | — |

On big_8, A* expanded **332,821** states and BFS expanded **544,217**. See the [full results](benchmarks/results.md) for all runs and peak memory. Search supports up to 12 boxes.

## Solver layout

- [BFS](src/bfs.cpp) uses a FIFO queue to minimize moves.
- [Dijkstra](src/dijkstra.cpp) uses a min-heap to minimize weighted cost. Walks cost 1 and pushes cost 3.
- [A*](src/astar.cpp) uses the same costs with admissible Manhattan box-to-target matching and a player-distance bound.

[Shared state helpers](src/state.cpp) handle 64-bit Zobrist hashing and 2×2 freeze detection. [Map parsing](src/map.cpp) marks static dead squares.

## Quick start

~~~sh
make
./sokoban --map test_cases/big_8.in --algo astar
xdg-open demo/index.html
~~~

[Open the offline demo](demo/index.html) for playback, manual play, and side-by-side stats.

![Interactive Visualizer](docs/demo_preview.png)
