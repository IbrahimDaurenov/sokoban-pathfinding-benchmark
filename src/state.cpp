#include "state.hpp"

#include <algorithm>
#include <chrono>

using namespace std;

namespace sokoban {
namespace {

uint64_t next_key(uint64_t& seed) {
    seed ^= seed >> 12;
    seed ^= seed << 25;
    seed ^= seed >> 27;
    return seed * 2685821657736338717ULL;
}

}  // namespace

bool operator==(const State& left, const State& right) noexcept {
    return left.player == right.player && left.boxes == right.boxes;
}

size_t state_hash(const State& state) noexcept {
    return static_cast<size_t>(state.hash);
}

Zobrist make_zobrist(const Map& map) {
    Zobrist zobrist;
    zobrist.keys.resize(map.tiles.size());
    const auto ticks = chrono::steady_clock::now().time_since_epoch().count();
    uint64_t seed = static_cast<uint64_t>(ticks) | 1;
    for (auto& key : zobrist.keys) {
        key = {next_key(seed), next_key(seed)};
    }
    return zobrist;
}

State initial_state(const Map& map, const Zobrist& zobrist) {
    State state;
    state.player = map.player;
    state.hash = zobrist.keys[state.player][0];
    copy(map.boxes.begin(), map.boxes.end(), state.boxes.begin());
    for (const int box : map.boxes) {
        state.hash ^= zobrist.keys[box][1];
    }
    return state;
}

bool at_goal(const Map& map, const State& state) {
    return equal(map.targets.begin(), map.targets.end(), state.boxes.begin());
}

bool frozen_2x2(const Map& map, const State& state, int box) {
    const auto end = state.boxes.begin() + map.boxes.size();
    for (const int top : {box - map.cols - 1, box - map.cols, box - 1, box}) {
        bool blocked = true;
        bool off_target = false;
        for (const int cell : {top, top + 1, top + map.cols, top + map.cols + 1}) {
            if (is_wall(map, cell)) {
                continue;
            }
            if (!binary_search(state.boxes.begin(), end, cell)) {
                blocked = false;
                break;
            }
            off_target |= !is_target(map, cell);
        }
        if (blocked && off_target) {
            return true;
        }
    }
    return false;
}

optional<Step> take_step(const Map& map, const Zobrist& zobrist,
                         const State& state, int offset) {
    const int next = state.player + offset;
    if (is_wall(map, next)) {
        return nullopt;
    }

    Step step{state, -1};
    step.state.player = next;
    step.state.hash ^= zobrist.keys[state.player][0] ^ zobrist.keys[next][0];
    const auto begin = step.state.boxes.begin();
    const auto end = begin + map.boxes.size();
    auto box = lower_bound(begin, end, next);
    if (box == end || *box != next) {
        return step;
    }

    const int destination = next + offset;
    if (map.dead[destination] || binary_search(begin, end, destination)) {
        return nullopt;
    }
    // Preserve a sorted layout so interchangeable boxes have the same key.
    while (box != begin && *(box - 1) > destination) {
        *box = *(box - 1);
        --box;
    }
    while (box + 1 != end && *(box + 1) < destination) {
        *box = *(box + 1);
        ++box;
    }
    *box = destination;
    step.state.hash ^= zobrist.keys[next][1] ^ zobrist.keys[destination][1];
    step.pushed_to = destination;
    return step;
}

void finish_path(Result& result, const vector<SearchNode>& nodes,
                 size_t index, bool weighted) {
    const auto& goal = nodes[index];
    result.status = Status::solved;
    result.move_count = goal.moves;
    result.push_count = goal.pushes;
    result.cost = weighted ? weighted_cost(goal.moves, goal.pushes) : goal.moves;
    result.moves.resize(goal.moves);
    for (; nodes[index].parent != no_parent; index = nodes[index].parent) {
        const auto& node = nodes[index];
        result.moves[node.moves - 1] = node.direction;
    }
}

}  // namespace sokoban
