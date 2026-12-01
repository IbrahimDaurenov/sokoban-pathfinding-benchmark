# Sokoban benchmark results

Each solver process had a 20-second limit. Runs used 6 concurrent workers. Completed runtimes are solver times and timeout runtimes are wall-clock durations. Peak memory is maximum resident set size from GNU time in KiB.

Weighted cost counts a walk as 1 and a push as 3 for every returned route. BFS minimizes individual moves and Dijkstra minimizes weighted cost over individual moves. A* minimizes weighted cost over push transitions with shortest walks to the push stance. On larger maps A* can prove optimality by searching backward from the goals. Expanded states include the preliminary search passes. Independent corridors use exact planning and expand zero search states. Blank measurements indicate unavailable results.

| Map | Boxes | Algo | Status | Runtime (ms) | Expanded States | Moves | Weighted Cost | Peak Memory (KB) |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| maps/01_trivial.txt | 1 | bfs | solved | 0.041 | 1 | 1 | 3 | 3680 |
| maps/01_trivial.txt | 1 | dijkstra | solved | 0.023 | 1 | 1 | 3 | 3740 |
| maps/01_trivial.txt | 1 | astar | solved | 0.187 | 1 | 1 | 3 | 3712 |
| maps/02_two_boxes.txt | 2 | bfs | solved | 0.021 | 29 | 8 | 12 | 3704 |
| maps/02_two_boxes.txt | 2 | dijkstra | solved | 0.051 | 45 | 8 | 12 | 3736 |
| maps/02_two_boxes.txt | 2 | astar | solved | 0.318 | 2 | 8 | 12 | 3808 |
| maps/03_medium_corridor.txt | 1 | bfs | solved | 0.034 | 137 | 8 | 18 | 3736 |
| maps/03_medium_corridor.txt | 1 | dijkstra | solved | 0.120 | 232 | 8 | 18 | 3732 |
| maps/03_medium_corridor.txt | 1 | astar | solved | 0.347 | 5 | 8 | 18 | 3832 |
| maps/04_multi_box_4.txt | 4 | bfs | solved | 59.913 | 94975 | 24 | 40 | 13856 |
| maps/04_multi_box_4.txt | 4 | dijkstra | solved | 121.573 | 118750 | 24 | 40 | 20396 |
| maps/04_multi_box_4.txt | 4 | astar | solved | 1.713 | 248 | 24 | 40 | 4004 |
| maps/05_hard_6boxes.txt | 6 | bfs | solved | 72.583 | 167177 | 49 | 91 | 19968 |
| maps/05_hard_6boxes.txt | 6 | dijkstra | solved | 71.508 | 171377 | 49 | 91 | 20176 |
| maps/05_hard_6boxes.txt | 6 | astar | solved | 19.520 | 7267 | 49 | 91 | 7944 |
| maps/06_push_heavy.txt | 1 | bfs | solved | 0.038 | 41 | 11 | 33 | 3704 |
| maps/06_push_heavy.txt | 1 | dijkstra | solved | 0.018 | 54 | 11 | 33 | 3740 |
| maps/06_push_heavy.txt | 1 | astar | solved | 0.296 | 11 | 11 | 33 | 3836 |
| maps/07_deadlock_corner.txt | 1 | bfs | unsolvable | 0.000 | 0 |  |  | 3684 |
| maps/07_deadlock_corner.txt | 1 | dijkstra | unsolvable | 0.000 | 0 |  |  | 3716 |
| maps/07_deadlock_corner.txt | 1 | astar | unsolvable | 0.000 | 0 |  |  | 3740 |
| maps/08_invalid_count.txt | 1 | bfs | invalid | 0.000 | 0 |  |  | 3716 |
| maps/08_invalid_count.txt | 1 | dijkstra | invalid | 0.000 | 0 |  |  | 3684 |
| maps/08_invalid_count.txt | 1 | astar | invalid | 0.000 | 0 |  |  | 3712 |
| test_cases/big_1.in | 4 | bfs | timeout | 20211.153 |  |  |  | 2983896 |
| test_cases/big_1.in | 4 | dijkstra | timeout | 20159.593 |  |  |  | 1960420 |
| test_cases/big_1.in | 4 | astar | solved | 76.112 | 11215 | 98 | 174 | 11416 |
| test_cases/big_2.in | 8 | bfs | solved | 12970.964 | 18777642 | 72 | 132 | 1913928 |
| test_cases/big_2.in | 8 | dijkstra | timeout | 20103.222 |  |  |  | 1915584 |
| test_cases/big_2.in | 8 | astar | solved | 989.383 | 151033 | 74 | 126 | 29380 |
| test_cases/big_3.in | 6 | bfs | solved | 2377.515 | 4561842 | 277 | 443 | 420764 |
| test_cases/big_3.in | 6 | dijkstra | solved | 3557.680 | 4582228 | 277 | 439 | 421024 |
| test_cases/big_3.in | 6 | astar | solved | 709.642 | 338973 | 277 | 439 | 29004 |
| test_cases/big_4.in | 100 | bfs | solved | 0.014 | 0 | 994 | 1594 | 3684 |
| test_cases/big_4.in | 100 | dijkstra | solved | 0.014 | 0 | 994 | 1594 | 3732 |
| test_cases/big_4.in | 100 | astar | solved | 0.015 | 0 | 994 | 1594 | 3692 |
| test_cases/big_5.in | 4 | bfs | solved | 9049.339 | 15404213 | 317 | 611 | 1244688 |
| test_cases/big_5.in | 4 | dijkstra | solved | 11875.196 | 15425798 | 319 | 609 | 1244600 |
| test_cases/big_5.in | 4 | astar | solved | 1833.849 | 739656 | 319 | 609 | 88424 |
| test_cases/big_6.in | 8 | bfs | solved | 1411.026 | 2350859 | 157 | 255 | 281804 |
| test_cases/big_6.in | 8 | dijkstra | solved | 2108.040 | 2367503 | 159 | 253 | 281960 |
| test_cases/big_6.in | 8 | astar | solved | 206.571 | 83116 | 159 | 253 | 14728 |
| test_cases/big_7.in | 5 | bfs | timeout | 20127.063 |  |  |  | 2983968 |
| test_cases/big_7.in | 5 | dijkstra | timeout | 20095.907 |  |  |  | 1914500 |
| test_cases/big_7.in | 5 | astar | solved | 19667.137 | 6034977 | 415 | 785 | 843572 |
| test_cases/big_8.in | 6 | bfs | solved | 278.649 | 544217 | 213 | 339 | 61940 |
| test_cases/big_8.in | 6 | dijkstra | solved | 431.329 | 544241 | 213 | 339 | 61972 |
| test_cases/big_8.in | 6 | astar | solved | 293.529 | 72045 | 213 | 339 | 14348 |
| test_cases/big_9.in | 5 | bfs | solved | 408.633 | 670777 | 130 | 216 | 61956 |
| test_cases/big_9.in | 5 | dijkstra | solved | 619.273 | 676010 | 130 | 216 | 82924 |
| test_cases/big_9.in | 5 | astar | solved | 256.778 | 62002 | 130 | 216 | 14552 |
| test_cases/big_10.in | 6 | bfs | invalid | 0.000 | 0 |  |  | 3760 |
| test_cases/big_10.in | 6 | dijkstra | invalid | 0.000 | 0 |  |  | 3732 |
| test_cases/big_10.in | 6 | astar | invalid | 0.000 | 0 |  |  | 3740 |
| test_cases/big_11.in | 5 | bfs | timeout | 20178.585 |  |  |  | 2983896 |
| test_cases/big_11.in | 5 | dijkstra | timeout | 20076.723 |  |  |  | 1937848 |
| test_cases/big_11.in | 5 | astar | timeout | 20073.951 |  |  |  | 1443200 |
| test_cases/big_12.in | 4 | bfs | timeout | 20157.945 |  |  |  | 2984200 |
| test_cases/big_12.in | 4 | dijkstra | timeout | 20093.385 |  |  |  | 1962384 |
| test_cases/big_12.in | 4 | astar | solved | 10937.416 | 2003551 | 107 | 217 | 922756 |
| test_cases/big_13.in | 5 | bfs | timeout | 20135.751 |  |  |  | 2984276 |
| test_cases/big_13.in | 5 | dijkstra | timeout | 20121.275 |  |  |  | 2007764 |
| test_cases/big_13.in | 5 | astar | solved | 144.455 | 14956 | 51 | 87 | 13640 |
| test_cases/big_14.in | 4 | bfs | timeout | 20191.585 |  |  |  | 2984604 |
| test_cases/big_14.in | 4 | dijkstra | timeout | 20118.097 |  |  |  | 1945380 |
| test_cases/big_14.in | 4 | astar | solved | 1242.703 | 200678 | 74 | 156 | 110808 |
| test_cases/big_15.in | 4 | bfs | timeout | 20207.026 |  |  |  | 2983988 |
| test_cases/big_15.in | 4 | dijkstra | timeout | 20144.416 |  |  |  | 1946564 |
| test_cases/big_15.in | 4 | astar | solved | 2727.385 | 478956 | 94 | 196 | 246184 |
