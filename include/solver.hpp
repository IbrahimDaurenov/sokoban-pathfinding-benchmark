#pragma once

#include "map.hpp"

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

namespace sokoban {

enum Algorithm { bfs, dijkstra, astar };
enum Status { solved, unsolvable, invalid, unsupported };

struct Result {
    Status status = Status::unsolvable;
    std::string moves;
    std::uint64_t cost = 0;
    std::size_t move_count = 0;
    std::size_t push_count = 0;
    std::size_t expanded_states = 0;
    std::int64_t elapsed_us = 0;
};

std::string_view name(Algorithm algorithm);
std::string_view name(Status status);
std::uint64_t weighted_cost(std::size_t moves, std::size_t pushes);
Result solve(const Map& map, Algorithm algorithm);
Result solve_bfs(const Map& map);
Result solve_dijkstra(const Map& map);
Result solve_astar(const Map& map);

}  // namespace sokoban
