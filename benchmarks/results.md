# Sokoban benchmark results

Each solver process had a 3-second limit. Runs used 4 concurrent workers. Completed runtimes are solver times and timeout runtimes are wall-clock durations. Peak memory is maximum resident set size from GNU time in KiB.

Weighted cost counts a walk as 1 and a push as 3 for every returned route. BFS minimizes moves. Dijkstra and A* minimize weighted cost. All three expand individual player states, and A* also prunes 2×2 freezes. Search supports up to 12 boxes. Blank measurements indicate unavailable results.

| Map | Boxes | Algo | Status | Runtime (ms) | Expanded States | Moves | Weighted Cost | Peak Memory (KB) |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| maps/01_trivial.txt | 1 | bfs | solved | 0.008 | 1 | 1 | 3 | 3692 |
| maps/01_trivial.txt | 1 | dijkstra | solved | 0.004 | 1 | 1 | 3 | 3696 |
| maps/01_trivial.txt | 1 | astar | solved | 0.018 | 1 | 1 | 3 | 3696 |
| maps/02_two_boxes.txt | 2 | bfs | solved | 0.025 | 29 | 8 | 12 | 3696 |
| maps/02_two_boxes.txt | 2 | dijkstra | solved | 0.082 | 41 | 8 | 12 | 3544 |
| maps/02_two_boxes.txt | 2 | astar | solved | 0.049 | 21 | 8 | 12 | 3696 |
| maps/03_medium_corridor.txt | 1 | bfs | solved | 0.144 | 137 | 8 | 18 | 3696 |
| maps/03_medium_corridor.txt | 1 | dijkstra | solved | 0.117 | 226 | 8 | 18 | 3608 |
| maps/03_medium_corridor.txt | 1 | astar | solved | 0.042 | 31 | 8 | 18 | 3644 |
| maps/04_multi_box_4.txt | 4 | bfs | solved | 74.937 | 94975 | 24 | 40 | 24672 |
| maps/04_multi_box_4.txt | 4 | dijkstra | solved | 147.169 | 115040 | 24 | 40 | 41888 |
| maps/04_multi_box_4.txt | 4 | astar | solved | 15.035 | 9617 | 24 | 40 | 5932 |
| maps/05_hard_6boxes.txt | 6 | bfs | solved | 128.154 | 167177 | 49 | 91 | 39588 |
| maps/05_hard_6boxes.txt | 6 | dijkstra | solved | 221.556 | 171377 | 49 | 91 | 41760 |
| maps/05_hard_6boxes.txt | 6 | astar | solved | 175.754 | 121101 | 49 | 91 | 41968 |
| maps/06_push_heavy.txt | 1 | bfs | solved | 0.043 | 41 | 11 | 33 | 3696 |
| maps/06_push_heavy.txt | 1 | dijkstra | solved | 0.034 | 54 | 11 | 33 | 3504 |
| maps/06_push_heavy.txt | 1 | astar | solved | 0.060 | 11 | 11 | 33 | 3656 |
| maps/07_deadlock_corner.txt | 1 | bfs | unsolvable | 0.000 | 0 |  |  | 3696 |
| maps/07_deadlock_corner.txt | 1 | dijkstra | unsolvable | 0.000 | 0 |  |  | 3696 |
| maps/07_deadlock_corner.txt | 1 | astar | unsolvable | 0.000 | 0 |  |  | 3696 |
| maps/08_invalid_count.txt | 1 | bfs | invalid | 0.000 | 0 |  |  | 3692 |
| maps/08_invalid_count.txt | 1 | dijkstra | invalid | 0.000 | 0 |  |  | 3636 |
| maps/08_invalid_count.txt | 1 | astar | invalid | 0.000 | 0 |  |  | 3696 |
| test_cases/big_1.in | 4 | bfs | timeout | 3056.534 |  |  |  | 585260 |
| test_cases/big_1.in | 4 | dijkstra | timeout | 3042.543 |  |  |  | 330048 |
| test_cases/big_1.in | 4 | astar | timeout | 3043.016 |  |  |  | 331932 |
| test_cases/big_2.in | 8 | bfs | timeout | 3052.460 |  |  |  | 585560 |
| test_cases/big_2.in | 8 | dijkstra | timeout | 3050.984 |  |  |  | 313160 |
| test_cases/big_2.in | 8 | astar | timeout | 3023.751 |  |  |  | 204284 |
| test_cases/big_3.in | 6 | bfs | timeout | 3050.776 |  |  |  | 583464 |
| test_cases/big_3.in | 6 | dijkstra | timeout | 3039.399 |  |  |  | 340012 |
| test_cases/big_3.in | 6 | astar | timeout | 3035.892 |  |  |  | 313088 |
| test_cases/big_4.in | 100 | bfs | unsupported | 0.000 | 0 |  |  | 3672 |
| test_cases/big_4.in | 100 | dijkstra | unsupported | 0.000 | 0 |  |  | 3696 |
| test_cases/big_4.in | 100 | astar | unsupported | 0.000 | 0 |  |  | 3636 |
| test_cases/big_5.in | 4 | bfs | timeout | 3049.105 |  |  |  | 583608 |
| test_cases/big_5.in | 4 | dijkstra | timeout | 3033.802 |  |  |  | 354332 |
| test_cases/big_5.in | 4 | astar | timeout | 3032.065 |  |  |  | 330864 |
| test_cases/big_6.in | 8 | bfs | timeout | 3049.232 |  |  |  | 583176 |
| test_cases/big_6.in | 8 | dijkstra | timeout | 3043.041 |  |  |  | 310400 |
| test_cases/big_6.in | 8 | astar | solved | 1848.891 | 605631 | 159 | 253 | 155956 |
| test_cases/big_7.in | 5 | bfs | timeout | 3056.725 |  |  |  | 583984 |
| test_cases/big_7.in | 5 | dijkstra | timeout | 3042.884 |  |  |  | 314676 |
| test_cases/big_7.in | 5 | astar | timeout | 3035.824 |  |  |  | 314952 |
| test_cases/big_8.in | 6 | bfs | solved | 657.162 | 544217 | 213 | 339 | 148156 |
| test_cases/big_8.in | 6 | dijkstra | solved | 743.684 | 544241 | 213 | 339 | 156208 |
| test_cases/big_8.in | 6 | astar | solved | 742.365 | 332821 | 213 | 339 | 79300 |
| test_cases/big_9.in | 5 | bfs | solved | 938.062 | 670777 | 130 | 216 | 148000 |
| test_cases/big_9.in | 5 | dijkstra | solved | 1185.221 | 675998 | 130 | 216 | 156344 |
| test_cases/big_9.in | 5 | astar | solved | 914.072 | 434336 | 130 | 216 | 91240 |
| test_cases/big_10.in | 6 | bfs | invalid | 0.000 | 0 |  |  | 3696 |
| test_cases/big_10.in | 6 | dijkstra | invalid | 0.000 | 0 |  |  | 3644 |
| test_cases/big_10.in | 6 | astar | invalid | 0.000 | 0 |  |  | 3696 |
| test_cases/big_11.in | 5 | bfs | timeout | 3057.184 |  |  |  | 588104 |
| test_cases/big_11.in | 5 | dijkstra | timeout | 3046.033 |  |  |  | 316156 |
| test_cases/big_11.in | 5 | astar | timeout | 3042.595 |  |  |  | 336392 |
| test_cases/big_12.in | 4 | bfs | timeout | 3071.184 |  |  |  | 589776 |
| test_cases/big_12.in | 4 | dijkstra | timeout | 3046.278 |  |  |  | 328488 |
| test_cases/big_12.in | 4 | astar | timeout | 3045.228 |  |  |  | 368228 |
| test_cases/big_13.in | 5 | bfs | timeout | 3056.770 |  |  |  | 588604 |
| test_cases/big_13.in | 5 | dijkstra | timeout | 3037.265 |  |  |  | 323896 |
| test_cases/big_13.in | 5 | astar | solved | 2465.144 | 742864 | 51 | 87 | 318100 |
| test_cases/big_14.in | 4 | bfs | timeout | 3059.601 |  |  |  | 589092 |
| test_cases/big_14.in | 4 | dijkstra | timeout | 3042.775 |  |  |  | 320844 |
| test_cases/big_14.in | 4 | astar | timeout | 3043.041 |  |  |  | 336348 |
| test_cases/big_15.in | 4 | bfs | timeout | 3058.806 |  |  |  | 588812 |
| test_cases/big_15.in | 4 | dijkstra | timeout | 3039.985 |  |  |  | 319860 |
| test_cases/big_15.in | 4 | astar | timeout | 3039.528 |  |  |  | 335352 |
