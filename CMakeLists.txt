cmake_minimum_required(VERSION 3.12)
project(sokoban LANGUAGES CXX)

add_executable(sokoban
    src/main.cpp
    src/map.cpp
    src/solver.cpp
    src/state.cpp
    src/bfs.cpp
    src/dijkstra.cpp
    src/astar.cpp
)
target_include_directories(sokoban PRIVATE include)
set_target_properties(sokoban PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED YES
    CXX_EXTENSIONS NO
)
target_compile_options(sokoban PRIVATE -O3 -Wall -Wextra)
