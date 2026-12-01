#pragma once

#include "map.hpp"

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

namespace sokoban {

enum class Algorithm { bfs, dijkstra, astar };
enum class Status { solved, unsolvable, invalid, unsupported };

struct Result {
    Status status = Status::unsolvable;
    std::string moves;
    std::uint64_t cost = 0;
    std::size_t move_count = 0;
    std::size_t push_count = 0;
    std::size_t expanded_states = 0;
    std::int64_t elapsed_us = 0;

    std::uint64_t weighted_cost() const { return move_count + 2ULL * push_count; }
};

std::string_view name(Algorithm algorithm);
std::string_view name(Status status);
Result solve(const Map& map, Algorithm algorithm);

}  // namespace sokoban
