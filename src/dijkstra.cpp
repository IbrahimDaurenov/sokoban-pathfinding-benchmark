#include "state.hpp"

#include <functional>
#include <queue>
#include <tuple>

using namespace std;

namespace sokoban {

Result solve_dijkstra(const Map& map) {
    const auto zobrist = make_zobrist(map);
    const auto start = initial_state(map, zobrist);
    const auto offsets = move_offsets(map);
    Result result;

    // The heap orders paths by weighted cost and then move count.
    using Entry = tuple<uint64_t, size_t, size_t>;
    priority_queue<Entry, vector<Entry>, greater<Entry>> pending;
    vector<SearchNode> nodes{{start}};
    StateIndex best(0, state_hash);
    best.emplace(start, 0);
    pending.emplace(0, 0, 0);

    while (!pending.empty()) {
        const auto index = get<2>(pending.top());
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

            const auto moves = current.moves + 1;
            const auto pushes = current.pushes + (step->pushed_to >= 0);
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
            nodes.push_back({step->state, index, moves, pushes, move_letters[direction]});
            pending.emplace(cost, moves, child);
        }
    }
    return result;
}

}  // namespace sokoban
