#include "state.hpp"

#include <algorithm>
#include <cstdlib>
#include <functional>
#include <queue>
#include <tuple>

using namespace std;

namespace sokoban {
namespace {

int manhattan(int left, int right, int cols) {
    return abs(left % cols - right % cols) + abs(left / cols - right / cols);
}

uint64_t matching_distance(const Map& map, const State& state) {
    // Each mask records which targets have been assigned to the first boxes.
    const auto count = map.targets.size();
    uint64_t distances[exact_box_limit][exact_box_limit];
    for (size_t box = 0; box < count; ++box) {
        for (size_t target = 0; target < count; ++target) {
            distances[box][target] = manhattan(state.boxes[box], map.targets[target], map.cols);
        }
    }

    array<uint64_t, 1 << exact_box_limit> best;
    const unsigned end = 1U << count;
    fill_n(best.begin(), end, numeric_limits<uint64_t>::max());
    best[0] = 0;
    for (unsigned mask = 0; mask + 1 < end; ++mask) {
        size_t box = 0;
        for (unsigned bits = mask; bits; bits &= bits - 1) {
            ++box;
        }
        for (size_t target = 0; target < count; ++target) {
            const unsigned bit = 1U << target;
            if (!(mask & bit)) {
                best[mask | bit] = min(best[mask | bit], best[mask] + distances[box][target]);
            }
        }
    }
    return best[end - 1];
}

uint64_t move_bound(const Map& map, const State& state, uint64_t pushes) {
    if (pushes == 0) {
        return 0;
    }
    int nearest = numeric_limits<int>::max();
    int unplaced = nearest;
    for (size_t i = 0; i < map.boxes.size(); ++i) {
        const int box = state.boxes[i];
        const int distance = manhattan(state.player, box, map.cols);
        nearest = min(nearest, distance);
        if (!is_target(map, box)) {
            unplaced = min(unplaced, distance);
        }
    }
    // The first push may move a placed box. Reaching an unplaced box still
    // bounds the total moves, and reaching any box bounds the first walk.
    return max(pushes + nearest - 1, static_cast<uint64_t>(unplaced));
}

}  // namespace

Result solve_astar(const Map& map) {
    const auto zobrist = make_zobrist(map);
    const auto start = initial_state(map, zobrist);
    const auto offsets = move_offsets(map);
    Result result;
    for (const int box : map.boxes) {
        if (frozen_2x2(map, start, box)) {
            return result;
        }
    }

    // Cost bound, move bound, node index, and cached matching distance.
    using Entry = tuple<uint64_t, uint64_t, size_t, uint64_t>;
    priority_queue<Entry, vector<Entry>, greater<Entry>> pending;
    vector<SearchNode> nodes{{start}};
    StateIndex best(0, state_hash);
    best.emplace(start, 0);
    const auto start_pushes = matching_distance(map, start);
    const auto start_moves = move_bound(map, start, start_pushes);
    pending.emplace(start_moves + 2 * start_pushes, start_moves, 0, start_pushes);

    while (!pending.empty()) {
        const auto [priority, move_priority, index, push_bound] = pending.top();
        pending.pop();
        const auto current = nodes[index];
        if (best.at(current.state) != index) {
            continue;
        }
        if (at_goal(map, current.state)) {
            finish_path(result, nodes, index, true);
            return result;
        }
        ++result.expanded_states;

        for (size_t direction = 0; direction < offsets.size(); ++direction) {
            const auto step = take_step(map, zobrist, current.state, offsets[direction]);
            if (!step) {
                continue;
            }
            const bool pushed = step->pushed_to >= 0;
            if (pushed && frozen_2x2(map, step->state, step->pushed_to)) {
                continue;
            }

            const auto moves = current.moves + 1;
            const auto pushes = current.pushes + pushed;
            const auto cost = weighted_cost(moves, pushes);
            const auto child = nodes.size();
            auto [entry, inserted] = best.try_emplace(step->state, child);
            if (!inserted) {
                const auto& old = nodes[entry->second];
                const auto old_cost = weighted_cost(old.moves, old.pushes);
                if (tie(old_cost, old.moves) <= tie(cost, moves)) {
                    continue;
                }
                entry->second = child;
            }
            const auto remaining_pushes = pushed ? matching_distance(map, step->state) : push_bound;
            const auto remaining_moves = move_bound(map, step->state, remaining_pushes);
            nodes.push_back({step->state, index, moves, pushes, move_letters[direction]});
            pending.emplace(cost + remaining_moves + 2 * remaining_pushes,
                            moves + remaining_moves, child, remaining_pushes);
        }
    }
    return result;
}

}  // namespace sokoban
