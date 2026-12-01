#include "solver.hpp"

#include <algorithm>
#include <chrono>

using namespace std;

namespace sokoban {

string_view name(Algorithm algorithm) {
    switch (algorithm) {
        case Algorithm::bfs: return "bfs";
        case Algorithm::dijkstra: return "dijkstra";
        case Algorithm::astar: return "astar";
    }
    return {};
}

string_view name(Status status) {
    switch (status) {
        case Status::solved: return "solved";
        case Status::unsolvable: return "unsolvable";
        case Status::invalid: return "invalid";
        case Status::unsupported: return "unsupported";
    }
    return {};
}

uint64_t weighted_cost(size_t moves, size_t pushes) {
    return moves + 2ULL * pushes;
}

Result solve(const Map& map, Algorithm algorithm) {
    const auto start = chrono::steady_clock::now();
    Result result;
    if (!map.valid) {
        result.status = Status::invalid;
    } else if (map.boxes == map.targets) {
        result.status = Status::solved;
    } else if (map.boxes.size() > exact_box_limit) {
        result.status = Status::unsupported;
    } else if (none_of(map.boxes.begin(), map.boxes.end(),
                       [&](int box) { return map.dead[box]; })) {
        switch (algorithm) {
            case Algorithm::bfs: result = solve_bfs(map); break;
            case Algorithm::dijkstra: result = solve_dijkstra(map); break;
            case Algorithm::astar: result = solve_astar(map); break;
        }
    }
    result.elapsed_us = chrono::duration_cast<chrono::microseconds>(
        chrono::steady_clock::now() - start).count();
    return result;
}

}  // namespace sokoban
