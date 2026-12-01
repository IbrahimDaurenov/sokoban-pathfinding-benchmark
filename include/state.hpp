#pragma once

#include "solver.hpp"

#include <array>
#include <limits>
#include <optional>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace sokoban {

struct State {
    int player = 0;
    std::array<int, exact_box_limit> boxes{};
    std::uint64_t hash = 0;
};

struct Zobrist {
    std::vector<std::array<std::uint64_t, 2>> keys;
};

struct Step {
    State state;
    int pushed_to = -1;
};

inline constexpr auto no_parent = std::numeric_limits<std::size_t>::max();

struct SearchNode {
    State state;
    std::size_t parent = no_parent;
    std::size_t moves = 0;
    std::size_t pushes = 0;
    char direction = '\0';
};

bool operator==(const State& left, const State& right) noexcept;
std::size_t state_hash(const State& state) noexcept;

using StateSet = std::unordered_set<State, decltype(&state_hash)>;
using StateIndex = std::unordered_map<State, std::size_t, decltype(&state_hash)>;

Zobrist make_zobrist(const Map& map);
State initial_state(const Map& map, const Zobrist& zobrist);
bool at_goal(const Map& map, const State& state);
bool frozen_2x2(const Map& map, const State& state, int box);
std::optional<Step> take_step(const Map& map, const Zobrist& zobrist,
                              const State& state, int offset);
void finish_path(Result& result, const std::vector<SearchNode>& nodes,
                 std::size_t index, bool weighted);

}  // namespace sokoban
