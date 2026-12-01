#include "state.hpp"

#include <queue>

using namespace std;

namespace sokoban {

Result solve_bfs(const Map& map) {
    const auto zobrist = make_zobrist(map);
    const auto start = initial_state(map, zobrist);
    const auto offsets = move_offsets(map);
    Result result;

    vector<SearchNode> nodes{{start}};
    StateSet visited(0, state_hash);
    queue<size_t> pending;
    visited.insert(start);
    pending.push(0);

    while (!pending.empty()) {
        const auto index = pending.front();
        pending.pop();
        const auto current = nodes[index];
        if (at_goal(map, current.state)) {
            finish_path(result, nodes, index, false);
            return result;
        }
        ++result.expanded_states;

        for (size_t direction = 0; direction < offsets.size(); ++direction) {
            const auto step = take_step(map, zobrist, current.state, offsets[direction]);
            if (!step || !visited.insert(step->state).second) {
                continue;
            }
            const auto child = nodes.size();
            nodes.push_back({step->state, index, current.moves + 1,
                             current.pushes + (step->pushed_to >= 0),
                             move_letters[direction]});
            pending.push(child);
        }
    }
    return result;
}

}  // namespace sokoban
