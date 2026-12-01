# Sokoban Solver & Pathfinding Benchmark

![Interactive Visualizer](docs/demo_preview.png)

**Push crates. Measure search. Replay every move.**<br>
Compare BFS, Dijkstra, and A* in C++17, then replay a solution or solve it yourself in the offline Canvas demo.

![C++17 · Python · HTML5 Canvas · Zero-Dependency Core](docs/tech_badges.svg)

[Open the visualizer](https://ibrahimdaurenov.github.io/sokoban-pathfinding-benchmark/demo/) · [Full benchmark results](benchmarks/results.md)

## Benchmark suite

**23 maps · 69 runs · 3-second limit per run**

- **Sanity maps** in [maps/](maps/) cover a one-push baseline, multiple crates, push-heavy corridors, a corner deadlock, and a mismatched crate count.
- **Warehouse cases** in [test_cases/](test_cases/) cover tight 8×10 corridors, crowded rooms with crates already on targets, and open 16×15 layouts that give the search many possible moves. The suite also includes a 25×14 stress map and a 100-crate corridor fixture above the solver’s 12-crate limit.

![Runtime & States](benchmarks/benchmark_comparison.png)

![Memory & Reduction](benchmarks/memory_and_speedup.png)

| Map | Grid & Crates | Challenge Type | BFS | Dijkstra | A* Time | A* States | Peak RAM (A* vs BFS) |
| --- | --- | --- | ---: | ---: | ---: | ---: | ---: |
| [big_6](test_cases/big_6.in) | 9×8 · 8 crates | Chokepoints and crates already on targets | Timeout | Timeout | **1.85 s** | 605,631 | **160 vs 597 MB** |
| [big_8](test_cases/big_8.in) | 10×8 · 6 crates | Tight pockets and adjacent crates | 657 ms | 744 ms | 742 ms | 332,821 | **81 vs 152 MB** |
| [big_9](test_cases/big_9.in) | 8×10 · 5 crates | Partitioned corridors and clustered targets | 938 ms | 1.19 s | 914 ms | 434,336 | **93 vs 152 MB** |
| [big_13](test_cases/big_13.in) | 16×15 · 5 crates | Open rooms with many detours | Timeout | Timeout | **2.47 s** | 742,864 | **326 vs 603 MB** |

On big_8 and big_9, BFS expanded **1.64×** and **1.54×** as many states as A*, respectively. Peak RAM includes measurements from runs stopped at the time limit.

## How it works

~~~mermaid
flowchart LR
    map["Map parser"] --> state["Zobrist hash and<br/>2×2 deadlock filter"]
    state --> search["BFS / Dijkstra / A*"]
    search --> trace["JSON trace"]
    trace --> demo["HTML5 Canvas"]
~~~

- [src/bfs.cpp](src/bfs.cpp) uses a FIFO queue to find the fewest moves.
- [src/dijkstra.cpp](src/dijkstra.cpp) minimizes weighted cost with a min-heap. A walk costs 1 and a push costs 3.
- [src/astar.cpp](src/astar.cpp) adds admissible Manhattan crate-to-target matching and a player-distance bound.
- [src/state.cpp](src/state.cpp) updates 64-bit Zobrist hashes and detects frozen 2×2 blocks.

## Quick start

~~~sh
make
./sokoban --map test_cases/big_8.in --algo astar
xdg-open demo/index.html
~~~
