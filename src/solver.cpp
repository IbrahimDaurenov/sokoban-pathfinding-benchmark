#include "solver.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdlib>
#include <limits>
#include <queue>
#include <stdexcept>
#include <tuple>
#include <vector>

namespace sokoban {
namespace {

using Cost = std::uint64_t;
using Index = std::uint32_t;
constexpr Index no_parent = std::numeric_limits<Index>::max();
constexpr Cost impossible = std::numeric_limits<Cost>::max();

class Zobrist {
public:
    explicit Zobrist(std::size_t size) : keys_(size) {
        const auto ticks = std::chrono::steady_clock::now().time_since_epoch().count();
        std::uint64_t seed = static_cast<std::uint64_t>(ticks) | 1;
        for (auto& key : keys_) {
            key = {next(seed), next(seed)};
        }
    }

    std::uint64_t player(int cell) const { return keys_[cell][0]; }
    std::uint64_t box(int cell) const { return keys_[cell][1]; }

private:
    static std::uint64_t next(std::uint64_t& x) {
        x ^= x >> 12;
        x ^= x << 25;
        x ^= x >> 27;
        return x * 2685821657736338717ULL;
    }

    std::vector<std::array<std::uint64_t, 2>> keys_;
};

template <class Cell>
using Boxes = std::array<Cell, exact_box_limit>;

template <class Cell>
struct Node {
    std::uint64_t hash = 0;
    Boxes<Cell> boxes{};
    Index parent = no_parent;
    Index moves = 0;
    Index pushes = 0;
    Cell player = 0;
    std::uint8_t direction = 0;
    bool superseded = false;

    Cost cost(bool weighted) const { return moves + (weighted ? 2ULL * pushes : 0); }
};

// Open addressing keeps probes contiguous. Store indices so growth can move nodes.
template <class Cell>
class Visited {
public:
    void prepare(std::size_t extra, const std::vector<Node<Cell>>& nodes) {
        if (count_ + extra <= slots_.size() * 3 / 4) {
            return;
        }
        auto previous = std::move(slots_);
        slots_.assign(previous.size() * 2, {});
        for (const auto entry : previous) {
            if (entry.id) {
                slots_[empty_slot(nodes[entry.id - 1].hash)] = entry;
            }
        }
    }

    std::size_t find(const Node<Cell>& state, const std::vector<Node<Cell>>& nodes) const {
        const auto tag = static_cast<std::uint32_t>(state.hash >> 32);
        auto slot = bucket(state.hash);
        while (slots_[slot].id) {
            const auto& entry = slots_[slot];
            if (entry.tag == tag) {
                const auto& old = nodes[entry.id - 1];
                if (old.hash == state.hash && old.player == state.player &&
                    old.boxes == state.boxes) {
                    break;
                }
            }
            slot = (slot + 1) & (slots_.size() - 1);
        }
        return slot;
    }

    Index at(std::size_t slot) const { return slots_[slot].id - 1; }
    void set(std::size_t slot, std::uint64_t hash, Index index) {
        count_ += slots_[slot].id == 0;
        slots_[slot] = {index + 1, static_cast<std::uint32_t>(hash >> 32)};
    }

private:
    struct Entry {
        Index id = 0;
        std::uint32_t tag = 0;
    };

    std::size_t bucket(std::uint64_t hash) const { return hash & (slots_.size() - 1); }
    std::size_t empty_slot(std::uint64_t hash) const {
        auto slot = bucket(hash);
        while (slots_[slot].id) {
            slot = (slot + 1) & (slots_.size() - 1);
        }
        return slot;
    }

    std::vector<Entry> slots_ = std::vector<Entry>(1024);
    std::size_t count_ = 0;
};

struct Pending {
    Cost cost = 0;
    Cost moves = 0;
    Index index = no_parent;
};

struct Later {
    bool operator()(const Pending& a, const Pending& b) const {
        // On equal bounds, prefer the newest path to reach a goal sooner.
        return std::tie(a.cost, a.moves, b.index) > std::tie(b.cost, b.moves, a.index);
    }
};

template <class T>
void make_room(std::vector<T>& data, std::size_t extra) {
    if (data.capacity() - data.size() < extra) {
        data.reserve(std::max(data.size() + extra, data.capacity() + data.capacity() / 2));
    }
}

class Frontier : public std::priority_queue<Pending, std::vector<Pending>, Later> {
public:
    void prepare(std::size_t extra) { make_room(c, extra); }
};

class Walking {
public:
    explicit Walking(const Map& map)
        : map_(map), queue_(map.tiles.size()), direction_(map.tiles.size()),
          base_(map.tiles.size(), -1), occupied(map.tiles.size()), distance(map.tiles.size()) {
        for (std::size_t cell = 0; cell < map.tiles.size(); ++cell) {
            if (map.wall(static_cast<int>(cell))) {
                base_[cell] = -2;
            }
        }
    }

    template <class Cell>
    void load(const Boxes<Cell>& boxes) {
        for (std::size_t i = 0; i < count_; ++i) {
            occupied[boxes_[i]] = false;
        }
        count_ = map_.boxes.size();
        for (std::size_t i = 0; i < map_.boxes.size(); ++i) {
            boxes_[i] = boxes[i];
            occupied[boxes[i]] = true;
        }
    }

    template <bool Trace = false>
    void flood(int start, int goal = -1) {
        const auto offsets = map_.offsets();
        std::copy(base_.begin(), base_.end(), distance.begin());
        for (std::size_t i = 0; i < count_; ++i) {
            distance[boxes_[i]] = -2;
        }
        distance[start] = 0;
        queue_[0] = start;
        std::size_t tail = 1;
        for (std::size_t head = 0; head < tail; ++head) {
            const int cell = queue_[head];
            if (cell == goal) {
                return;
            }
            for (std::uint8_t direction = 0; direction < offsets.size(); ++direction) {
                const int next = cell + offsets[direction];
                if (distance[next] == -1) {
                    distance[next] = distance[cell] + 1;
                    if constexpr (Trace) {
                        direction_[next] = direction;
                    }
                    queue_[tail++] = next;
                }
            }
        }
    }

    void append_reverse(std::string& route, int from, int to) {
        flood<true>(from, to);
        const auto offsets = map_.offsets();
        while (to != from) {
            const auto direction = direction_[to];
            route.push_back(move_letters[direction]);
            to -= offsets[direction];
        }
    }

private:
    const Map& map_;
    std::vector<int> queue_;
    std::vector<std::uint8_t> direction_;
    std::vector<int> base_;
    Boxes<int> boxes_{};
    std::size_t count_ = 0;

public:
    std::vector<std::uint8_t> occupied;
    std::vector<int> distance;
};

int manhattan(int from, int to, int cols) {
    return std::abs(from % cols - to % cols) + std::abs(from / cols - to / cols);
}

std::vector<int> finishing_cells(const Map& map) {
    std::vector<int> result;
    for (const int goal : map.targets) {
        for (const int offset : map.offsets()) {
            const int end = goal - offset;
            if (!map.wall(end) && !map.target(end) &&
                !map.wall(end - offset) && !map.target(end - offset)) {
                result.push_back(end);
            }
        }
    }
    std::sort(result.begin(), result.end());
    result.erase(std::unique(result.begin(), result.end()), result.end());
    return result;
}

template <class Cell>
class Matching {
    struct Point { int x, y; };
    struct Stance { int from = -1, dest = 0, after = 0; };

public:
    struct Bound {
        Cost pushes = impossible, segmented_cost = impossible;
        Cost potential_cost = impossible;
        std::int64_t dx = 0, dy = 0;
    };

    struct WalkBound {
        Cost first = impossible, total = impossible;
        std::int64_t potential = std::numeric_limits<std::int64_t>::max();
    };

    explicit Matching(const Map& map, bool backwards)
        : map_(map), backwards_(backwards), weights_(map.tiles.size()), segments_(map.tiles.size()),
          adjusted_(map.tiles.size()), potential_(map.tiles.size(), -1),
          points_(map.tiles.size()), stances_(map.tiles.size()),
          walks_(map.tiles.size() <= 1024 ? map.tiles.size() * map.tiles.size() : 0,
                 std::numeric_limits<std::uint16_t>::max()),
          cache_(map.tiles.size() < 110 ? 1 << 12 : 1 << 15) {
        // Require each reverse push's support square to be open. These distances
        // strengthen Manhattan matching while still ignoring other boxes.
        std::vector<int> queue(map.tiles.size());
        for (int cell = 0; cell < static_cast<int>(map.tiles.size()); ++cell) {
            points_[cell] = {cell % map.cols, cell / map.cols};
            if (map.wall(cell)) {
                continue;
            }
            const auto offsets = map.offsets();
            for (std::size_t dir = 0; dir < offsets.size(); ++dir) {
                const int dest = cell + offsets[dir];
                if (map.dead[dest]) {
                    continue;
                }
                const int from = backwards ? dest : cell - offsets[dir];
                const int after = backwards ? dest + offsets[dir] : cell;
                if (!map.wall(from) && !map.wall(after)) {
                    stances_[cell][dir] = {from, dest, after};
                }
            }
        }
        end_cells_ = backwards ? std::vector<int>{map.player} : finishing_cells(map);
        for (const int end : end_cells_) {
            end_x_[0] = std::min(end_x_[0], end % map.cols);
            end_x_[1] = std::max(end_x_[1], end % map.cols);
            end_y_[0] = std::min(end_y_[0], end / map.cols);
            end_y_[1] = std::max(end_y_[1], end / map.cols);
        }
        for (std::size_t target = 0; target < map.targets.size(); ++target) {
            for (auto& cell : weights_) {
                cell[target] = -1;
            }
            const int start = map.targets[target];
            target_x_ += start % map.cols;
            target_y_ += start / map.cols;
            queue[0] = start;
            weights_[start][target] = 0;
            std::size_t tail = 1;
            const auto offsets = map.offsets();
            for (std::size_t head = 0; head < tail; ++head) {
                const int cell = queue[head];
                for (const int offset : offsets) {
                    const int prev = cell - offset;
                    if (!map.wall(prev) && weights_[prev][target] == -1 &&
                        !map.wall(backwards_ ? cell + offset : prev - offset)) {
                        weights_[prev][target] = weights_[cell][target] + 1;
                        queue[tail++] = prev;
                    }
                }
            }
            segment_costs(target);
        }
        potential_costs();
        if (!walks_.empty()) {
            for (int start = 0; start < static_cast<int>(map.tiles.size()); ++start) {
                if (map.wall(start)) {
                    continue;
                }
                auto* row = walks_.data() + start * map.tiles.size();
                row[start] = 0;
                queue[0] = start;
                std::size_t tail = 1;
                for (std::size_t head = 0; head < tail; ++head) {
                    const int cell = queue[head];
                    for (const int offset : map.offsets()) {
                        const int next = cell + offset;
                        if (!map.wall(next) && row[next] == std::numeric_limits<std::uint16_t>::max()) {
                            row[next] = row[cell] + 1;
                            queue[tail++] = next;
                        }
                    }
                }
            }
        }
    }

    Bound operator()(const Boxes<Cell>& boxes, std::uint64_t layout_hash) {
        auto& hit = cache_[layout_hash & (cache_.size() - 1)];
        if (hit.hash == layout_hash && hit.boxes == boxes) {
            return hit.cost;
        }
        Bound bound{assignment(boxes, weights_), assignment(boxes, segments_),
                    assignment(boxes, adjusted_),
                    target_x_, target_y_};
        for (std::size_t i = 0; i < map_.boxes.size(); ++i) {
            const auto point = points_[boxes[i]];
            bound.dx -= point.x;
            bound.dy -= point.y;
        }
        hit = {layout_hash, boxes, bound};
        return hit.cost;
    }

    WalkBound approach(const Node<Cell>& node, const Bound& bound,
                       const std::vector<std::uint8_t>& occupied) const {
        WalkBound best;
        if (end_x_[1] < 0) {
            return best;
        }
        const auto* row = walks_.empty() ? nullptr :
            walks_.data() + node.player * map_.tiles.size();
        for (std::size_t i = 0; i < map_.boxes.size(); ++i) {
            for (const auto [from, dest, after] : stances_[node.boxes[i]]) {
                if (from < 0 || occupied[from] || occupied[dest] ||
                    (backwards_ && occupied[after])) {
                    continue;
                }
                const int distance = row ? row[from] : manhattan(node.player, from, map_.cols);
                if (!row || distance != std::numeric_limits<std::uint16_t>::max()) {
                    // Pushes move the player by the boxes' total displacement.
                    // Walks must account for the remaining displacement.
                    const auto x = points_[from].x + bound.dx;
                    const auto y = points_[from].y + bound.dy;
                    const auto rest = outside(x, end_x_) + outside(y, end_y_);
                    best.first = std::min(best.first, static_cast<Cost>(distance));
                    best.total = std::min(best.total, static_cast<Cost>(distance) + rest);
                    best.potential = std::min(best.potential,
                        static_cast<std::int64_t>(distance) - potential_[from]);
                }
            }
        }
        return best;
    }

    Cost terminal_walk(int player) const {
        if (walks_.empty()) {
            return manhattan(player, map_.player, map_.cols);
        }
        const auto distance = walks_[player * map_.tiles.size() + map_.player];
        return distance == std::numeric_limits<std::uint16_t>::max()
            ? impossible : static_cast<Cost>(distance);
    }

private:
    using Matrix = std::vector<std::array<int, exact_box_limit>>;

    static Cost outside(std::int64_t cell, const std::array<int, 2>& range) {
        return static_cast<Cost>(std::max({range[0] - cell, cell - range[1], std::int64_t{0}}));
    }

    void potential_costs() {
        // Reweight each player step by the change in distance to a possible
        // finish. Adjusted walk costs are nonnegative and can be dropped.
        const auto offsets = map_.offsets();
        auto queue = end_cells_;
        for (const int end : end_cells_) {
            potential_[end] = 0;
        }
        for (std::size_t head = 0; head < queue.size(); ++head) {
            const int cell = queue[head];
            for (const int offset : offsets) {
                const int next = cell + offset;
                if (!map_.wall(next) && potential_[next] < 0) {
                    potential_[next] = potential_[cell] + 1;
                    queue.push_back(next);
                }
            }
        }
        for (int& value : potential_) {
            value = std::max(0, value);
        }
        for (std::size_t target = 0; target < map_.targets.size(); ++target) {
            for (auto& cell : adjusted_) {
                cell[target] = -1;
            }
            const int goal = map_.targets[target];
            using Link = std::pair<int, int>;
            std::priority_queue<Link, std::vector<Link>, std::greater<Link>> pending;
            adjusted_[goal][target] = 0;
            pending.emplace(0, goal);
            while (!pending.empty()) {
                const auto [cost, cell] = pending.top();
                pending.pop();
                if (adjusted_[cell][target] != cost) {
                    continue;
                }
                for (const int offset : offsets) {
                    const int prev = cell - offset;
                    if (map_.wall(prev)) {
                        continue;
                    }
                    const int from = backwards_ ? cell : prev - offset;
                    const int after = backwards_ ? cell + offset : prev;
                    if (map_.wall(from) || map_.wall(after)) {
                        continue;
                    }
                    const int candidate = cost + 3 - potential_[after] + potential_[from];
                    int& distance = adjusted_[prev][target];
                    if (distance < 0 || candidate < distance) {
                        distance = candidate;
                        pending.emplace(candidate, prev);
                    }
                }
            }
        }
    }

    void segment_costs(std::size_t target) {
        // Each new straight push run needs a walk from the preceding run.
        // Charge one per run in the relaxation; the first starts for free.
        const auto offsets = map_.offsets();
        const int goal = map_.targets[target];
        std::vector<std::array<int, 4>> dist(map_.tiles.size(), {-1, -1, -1, -1});
        using Link = std::tuple<int, int, std::size_t>;
        std::priority_queue<Link, std::vector<Link>, std::greater<Link>> pending;
        dist[goal].fill(0);
        for (std::size_t dir = 0; dir < offsets.size(); ++dir) {
            pending.emplace(0, goal, dir);
        }
        while (!pending.empty()) {
            const auto [cost, cell, dir] = pending.top();
            pending.pop();
            if (dist[cell][dir] != cost) {
                continue;
            }
            const int prev = cell - offsets[dir];
            if (map_.wall(prev) || map_.wall(backwards_ ? cell + offsets[dir] : prev - offsets[dir])) {
                continue;
            }
            for (std::size_t last = 0; last < offsets.size(); ++last) {
                const int candidate = cost + 3 + (dir != last);
                if (dist[prev][last] < 0 || candidate < dist[prev][last]) {
                    dist[prev][last] = candidate;
                    pending.emplace(candidate, prev, last);
                }
            }
        }
        for (int cell = 0; cell < static_cast<int>(map_.tiles.size()); ++cell) {
            int value = std::numeric_limits<int>::max();
            if (cell == goal) {
                value = 0;
            } else if (!map_.wall(cell)) {
                for (std::size_t dir = 0; dir < offsets.size(); ++dir) {
                    const int next = cell + offsets[dir];
                    if (!map_.wall(next) &&
                        !map_.wall(backwards_ ? next + offsets[dir] : cell - offsets[dir]) &&
                        dist[next][dir] >= 0) {
                        value = std::min(value, dist[next][dir] + 4);
                    }
                }
            }
            segments_[cell][target] = value == std::numeric_limits<int>::max() ? -1 : value;
        }
    }

    Cost assignment(const Boxes<Cell>& boxes, const Matrix& matrix) const {
        using Weight = std::int64_t;
        constexpr auto infinity = std::numeric_limits<Weight>::max() / 4;
        constexpr auto width = exact_box_limit + 1;
        const auto size = map_.targets.size();
        if (size == 4) {
            // Split four targets into two pairs and solve both 2×2 assignments.
            constexpr Cost absent = Cost{1} << 60;
            Cost weights[4][4];
            for (int i = 0; i < 4; ++i) {
                for (int j = 0; j < 4; ++j) {
                    const int value = matrix[boxes[i]][j];
                    weights[i][j] = value < 0 ? absent : static_cast<Cost>(value);
                }
            }
            const auto pair = [&](int a, int b, int c, int d) {
                return std::min(weights[0][a] + weights[1][b], weights[0][b] + weights[1][a]) +
                       std::min(weights[2][c] + weights[3][d], weights[2][d] + weights[3][c]);
            };
            const auto best = std::min({pair(0, 1, 2, 3), pair(0, 2, 1, 3), pair(0, 3, 1, 2),
                                        pair(1, 2, 0, 3), pair(1, 3, 0, 2), pair(2, 3, 0, 1)});
            return best < absent ? best : impossible;
        }
        std::array<Weight, width> row_price{}, col_price{};
        std::array<std::size_t, width> matched{}, previous{};

        for (std::size_t row = 1; row <= size; ++row) {
            std::array<Weight, width> slack;
            std::array<bool, width> used{};
            slack.fill(infinity);
            matched[0] = row;
            std::size_t col = 0;
            do {
                used[col] = true;
                const auto& weights = matrix[boxes[matched[col] - 1]];
                Weight delta = infinity;
                std::size_t next = 0;
                for (std::size_t j = 1; j <= size; ++j) {
                    if (used[j]) {
                        continue;
                    }
                    if (weights[j - 1] >= 0) {
                        const Weight reduced = weights[j - 1] -
                            row_price[matched[col]] - col_price[j];
                        if (reduced < slack[j]) {
                            slack[j] = reduced;
                            previous[j] = col;
                        }
                    }
                    if (slack[j] < delta) {
                        delta = slack[j];
                        next = j;
                    }
                }
                if (next == 0) {
                    return impossible;
                }
                for (std::size_t j = 0; j <= size; ++j) {
                    if (used[j]) {
                        row_price[matched[j]] += delta;
                        col_price[j] -= delta;
                    } else if (slack[j] != infinity) {
                        slack[j] -= delta;
                    }
                }
                col = next;
            } while (matched[col]);
            do {
                const auto prior = previous[col];
                matched[col] = matched[prior];
                col = prior;
            } while (col);
        }
        return static_cast<Cost>(-col_price[0]);
    }

    struct CacheEntry {
        std::uint64_t hash = 0;
        Boxes<Cell> boxes{};
        Bound cost;
    };

    const Map& map_;
    bool backwards_;
    Matrix weights_, segments_, adjusted_;
    std::vector<int> potential_, end_cells_;
    std::vector<Point> points_;
    std::vector<std::array<Stance, 4>> stances_;
    std::vector<std::uint16_t> walks_;
    std::vector<CacheEntry> cache_;
    std::int64_t target_x_ = 0, target_y_ = 0;
    std::array<int, 2> end_x_{std::numeric_limits<int>::max(), -1};
    std::array<int, 2> end_y_{std::numeric_limits<int>::max(), -1};
};

bool frozen(const Map& map, const std::vector<std::uint8_t>& occupied, int box) {
    for (const int top : {box - map.cols - 1, box - map.cols, box - 1, box}) {
        bool blocked = true, off_target = false;
        for (const int cell : {top, top + 1, top + map.cols, top + map.cols + 1}) {
            if (occupied[cell]) {
                off_target |= !map.target(cell);
            } else if (!map.wall(cell)) {
                blocked = false;
                break;
            }
        }
        if (blocked && off_target) {
            return true;
        }
    }
    return false;
}

template <class Cell>
void relocate(Boxes<Cell>& boxes, std::size_t size, std::size_t index, Cell dest) {
    while (index && boxes[index - 1] > dest) {
        boxes[index] = boxes[index - 1];
        --index;
    }
    while (index + 1 < size && boxes[index + 1] < dest) {
        boxes[index] = boxes[index + 1];
        ++index;
    }
    boxes[index] = dest;
}

void set_solution(Result& result, std::string route, std::size_t pushes, bool weighted) {
    result.status = Status::solved;
    result.moves = std::move(route);
    result.move_count = result.moves.size();
    result.push_count = pushes;
    result.cost = weighted ? result.weighted_cost() : result.move_count;
}

// Independent rightward dead ends on a single vertical walking corridor.
void solve_corridors(const Map& map, bool weighted, Result& result) {
    struct Branch { int box = 0, target = 0; };
    std::vector<Branch> branches(map.rows);
    const int spine = map.player % map.cols;
    const int start = map.player / map.cols;
    const auto mark = [&](const std::vector<int>& cells, auto field) {
        for (const int cell : cells) {
            auto& end = branches[cell / map.cols].*field;
            const auto col = cell % map.cols;
            if (end || col <= spine) {
                return false;
            }
            end = col;
        }
        return true;
    };
    result.status = Status::unsupported;
    if (!mark(map.boxes, &Branch::box) || !mark(map.targets, &Branch::target)) {
        return;
    }
    int low = start, high = start;
    while (low > 1 && !map.wall((low - 1) * map.cols + spine)) { --low; }
    while (high + 2 < map.rows && !map.wall((high + 1) * map.cols + spine)) { ++high; }

    int first = map.rows, last = 0;
    for (int row = 0; row < map.rows; ++row) {
        const auto [box, target] = branches[row];
        if ((box && (target < box || box < spine + 2 || row < low || row > high)) ||
            (!box && target) || (target && branches[row - 1].target)) {
            return;
        }
        for (int col = 0; col < map.cols; ++col) {
            const bool floor = (col == spine && row >= low && row <= high) ||
                (target && col > spine && col <= target);
            if (map.wall(row * map.cols + col) == floor) {
                return;
            }
        }
        if (target > box) {
            first = std::min(first, row);
            last = row;
        }
    }
    // All round trips are forced except the last branch, where the route ends.
    int end = first;
    bool low_first = true;
    auto best = std::numeric_limits<std::int64_t>::max();
    for (int row = first; row <= last; ++row) {
        const auto [box, target] = branches[row];
        if (target <= box) {
            continue;
        }
        const auto via_low = std::abs(start - first) + static_cast<std::int64_t>(last - row);
        const auto via_high = std::abs(start - last) + static_cast<std::int64_t>(row - first);
        const auto score = std::min(via_low, via_high) - (target - spine - 1);
        if (score < best) {
            best = score;
            end = row;
            low_first = via_low <= via_high;
        }
    }

    std::string route;
    std::size_t pushes = 0;
    int player = start;
    const auto visit = [&](bool final) {
        auto& [box, target] = branches[player];
        if (target <= box || (player == end && !final)) {
            return;
        }
        const auto steps = target - spine - 1;
        route.append(steps, 'R');
        if (!final) {
            route.append(steps, 'L');
        }
        pushes += target - box;
        box = target;
    };
    const auto walk_to = [&](int row) {
        visit(false);
        while (player != row) {
            const bool down = player < row;
            route.push_back(down ? 'D' : 'U');
            player += down ? 1 : -1;
            visit(false);
        }
    };
    walk_to(low_first ? first : last);
    walk_to(low_first ? last : first);
    walk_to(end);
    visit(true);
    set_solution(result, std::move(route), pushes, weighted);
}

template <class Cell>
void search(const Map& map, Algorithm algorithm, Result& result,
            const Result* upper = nullptr, std::size_t probe_limit = 0,
            const std::vector<int>* reverse_starts = nullptr, Pending* checkpoint = nullptr) {
    const bool informed = algorithm == Algorithm::astar;
    const bool weighted = algorithm != Algorithm::bfs;
    const bool backwards = reverse_starts != nullptr;
    const bool approximate = probe_limit && !checkpoint;
    const auto offsets = map.offsets();
    const auto count = map.boxes.size();
    const Zobrist keys(map.tiles.size());
    Walking walking(map);
    std::optional<Matching<Cell>> matching;
    if (informed) {
        matching.emplace(map, backwards);
    }

    Node<Cell> start;
    start.player = static_cast<Cell>(map.player);
    Boxes<Cell> targets{};
    for (std::size_t i = 0; i < count; ++i) {
        start.boxes[i] = static_cast<Cell>(map.boxes[i]);
        targets[i] = static_cast<Cell>(map.targets[i]);
        start.hash ^= keys.box(start.boxes[i]);
    }
    if (informed) {
        walking.load(start.boxes);
        if (!backwards) {
            for (const int box : map.boxes) {
                if (frozen(map, walking.occupied, box)) {
                    return;
                }
            }
        }
    }

    std::vector<Node<Cell>> nodes;
    nodes.reserve(1024);
    Visited<Cell> visited;
    Frontier heap;
    Index head = 0;
    const auto insert = [&](Node<Cell> node) {
        const auto slot = visited.find(node, nodes);
        const auto previous = visited.at(slot);
        const auto cost = node.cost(weighted);
        if (previous != no_parent) {
            const auto& old = nodes[previous];
            if (std::tuple{old.cost(weighted), old.moves} <= std::tuple{cost, node.moves}) {
                return;
            }
        }
        Cost cost_bound = 0, move_bound = 0;
        if (informed) {
            const auto bound = (*matching)(node.boxes, node.hash ^ keys.player(node.player));
            if (bound.pushes == impossible) {
                return;
            }
            if (bound.pushes) {
                const auto walk = matching->approach(node, bound, walking.occupied);
                if (walk.first == impossible) {
                    return;
                }
                const auto potential = static_cast<std::int64_t>(bound.potential_cost) + walk.potential;
                cost_bound = std::max({3 * bound.pushes + walk.total,
                                      bound.segmented_cost - 1 + walk.first,
                                      static_cast<Cost>(std::max(std::int64_t{0}, potential))});
                move_bound = std::max(bound.pushes + walk.total, (cost_bound + 2) / 3);
            } else if (backwards) {
                cost_bound = move_bound = matching->terminal_walk(node.player);
                if (cost_bound == impossible) {
                    return;
                }
            }
            const auto* best = result.status == Status::solved ? &result : upper;
            if (best && std::tuple{cost + cost_bound, node.moves + move_bound} >=
                        std::tuple{best->cost, static_cast<Cost>(best->move_count)}) {
                return;
            }
        }
        const auto index = static_cast<Index>(nodes.size());
        if (previous != no_parent) {
            nodes[previous].superseded = true;
        }
        visited.set(slot, node.hash, index);
        nodes.push_back(node);
        if (weighted) {
            const auto priority = approximate ? cost + cost_bound * 17 / 10 : cost + cost_bound;
            heap.push({priority, node.moves + move_bound, index});
        }
    };
    if (backwards) {
        for (const int player : *reverse_starts) {
            auto root = start;
            root.player = static_cast<Cell>(player);
            root.hash ^= keys.player(player);
            insert(root);
        }
    } else {
        start.hash ^= keys.player(start.player);
        insert(start);
    }
    const auto update = [&](const Node<Cell>& current, Index parent, std::uint8_t direction,
                            int player, int walk, std::size_t box, int destination) {
        Node<Cell> next = current;
        next.hash ^= keys.player(current.player) ^ keys.player(player);
        next.player = static_cast<Cell>(player);
        next.parent = parent;
        next.direction = direction;
        next.moves += static_cast<Index>(walk + 1);
        if (box != count) {
            relocate(next.boxes, count, box, static_cast<Cell>(destination));
            next.hash ^= keys.box(current.boxes[box]) ^ keys.box(destination);
            ++next.pushes;
        }
        insert(next);
    };

    while (weighted ? !heap.empty() : head < nodes.size()) {
        Index index = head;
        Pending top;
        if (weighted) {
            top = heap.top();
            if (result.status == Status::solved &&
                std::tuple{top.cost, top.moves} >=
                std::tuple{result.cost, static_cast<Cost>(result.move_count)}) {
                return;
            }
            index = top.index;
            heap.pop();
        } else {
            ++head;
        }
        const auto current = nodes[index];
        if (current.superseded) {
            continue;
        }
        if (checkpoint && result.expanded_states == probe_limit) {
            *checkpoint = top;
            return;
        }
        int terminal = -1;
        if (current.boxes == targets) {
            if (backwards) {
                walking.load(current.boxes);
                walking.flood(current.player, map.player);
                terminal = walking.distance[map.player];
            } else {
                terminal = 0;
            }
        }
        const auto* best = result.status == Status::solved ? &result : upper;
        if (terminal >= 0 &&
            (!best || std::tuple{current.cost(weighted) + terminal, Cost{current.moves} + terminal} <
                      std::tuple{best->cost, static_cast<Cost>(best->move_count)})) {
            std::string route;
            route.reserve(current.moves + terminal);
            if (backwards) {
                walking.append_reverse(route, current.player, map.player);
            }
            for (auto id = index; nodes[id].parent != no_parent; id = nodes[id].parent) {
                const auto& node = nodes[id];
                route.push_back(move_letters[node.direction]);
                if (informed) {
                    const auto& parent = nodes[node.parent];
                    walking.load(parent.boxes);
                    walking.append_reverse(route, parent.player,
                                           node.player - offsets[node.direction]);
                }
            }
            if (backwards) {
                for (char& move : route) {
                    const auto dir = std::find(move_letters.begin(), move_letters.end(), move)
                        - move_letters.begin();
                    move = move_letters[dir ^ 1];
                }
            } else {
                std::reverse(route.begin(), route.end());
            }
            set_solution(result, std::move(route), current.pushes, weighted);
            if (!backwards || approximate) {
                return;
            }
        }
        ++result.expanded_states;
        if (approximate && result.expanded_states >= probe_limit) {
            return;
        }
        const auto max_children = informed ? 4 * count : 4;
        if (nodes.size() + max_children >= no_parent) {
            throw std::length_error("Search state index capacity exceeded");
        }
        visited.prepare(max_children, nodes);
        make_room(nodes, max_children);
        if (weighted) {
            heap.prepare(max_children);
        }

        if (!informed) {
            const auto end = current.boxes.begin() + count;
            for (std::uint8_t dir = 0; dir < offsets.size(); ++dir) {
                const int offset = offsets[dir];
                const int next = current.player + offset;
                if (map.wall(next)) {
                    continue;
                }
                const auto adjacent = static_cast<Cell>(next);
                const auto box = std::lower_bound(current.boxes.begin(), end, adjacent);
                if (box == end || *box != adjacent) {
                    update(current, index, dir, next, 0, count, 0);
                } else {
                    const int dest = next + offset;
                    if (!map.dead[dest] &&
                        !std::binary_search(current.boxes.begin(), end, static_cast<Cell>(dest))) {
                        update(current, index, dir, next, 0,
                               static_cast<std::size_t>(box - current.boxes.begin()), dest);
                    }
                }
            }
            continue;
        }

        // A shortest walk to each stance preserves weighted and move optimality.
        walking.load(current.boxes);
        walking.flood(current.player);
        auto& occupied = walking.occupied;
        for (std::size_t i = 0; i < count; ++i) {
            const int box = current.boxes[i];
            for (std::uint8_t dir = 0; dir < offsets.size(); ++dir) {
                const int offset = offsets[dir];
                const int dest = box + offset;
                if (map.dead[dest] || occupied[dest]) {
                    continue;
                }
                const int stance = backwards ? dest : box - offset;
                const int player = backwards ? dest + offset : box;
                const int walk = walking.distance[stance];
                if (walk < 0 || (backwards && (map.wall(player) || occupied[player]))) {
                    continue;
                }
                occupied[box] = false;
                occupied[dest] = true;
                if (backwards || !frozen(map, occupied, dest)) {
                    update(current, index, dir, player, walk, i, dest);
                }
                occupied[dest] = false;
                occupied[box] = true;
            }
        }
    }
}

Map reverse_map(const Map& original) {
    Map map = original;
    std::swap(map.boxes, map.targets);
    for (const int cell : map.boxes) {
        map.tiles[cell] = Tile::floor;
    }
    for (const int cell : map.targets) {
        map.tiles[cell] = Tile::target;
    }
    map.dead.assign(map.tiles.size(), 1);
    auto reached = map.targets;
    for (const int cell : reached) {
        map.dead[cell] = 0;
    }
    for (std::size_t head = 0; head < reached.size(); ++head) {
        const int cell = reached[head];
        for (const int offset : map.offsets()) {
            const int next = cell + offset;
            if (map.dead[next] && !map.wall(next) && !map.wall(cell - offset)) {
                map.dead[next] = 0;
                reached.push_back(next);
            }
        }
    }
    return map;
}

template <class Cell>
void solve_search(const Map& map, Algorithm algorithm, Result& result) {
    if (algorithm != Algorithm::astar || map.tiles.size() < 110 || map.boxes.size() < 3) {
        search<Cell>(map, algorithm, result);
        return;
    }

    // A short probe supplies an upper bound. The exact passes use only
    // admissible priorities, including when proving that bound optimal.
    Result best;
    std::size_t expanded = 0;
    const auto upper = [&] { return best.status == Status::solved ? &best : nullptr; };
    const auto keep = [&](Result candidate) {
        expanded += candidate.expanded_states;
        if (candidate.status == Status::solved &&
            (!upper() || std::tie(candidate.cost, candidate.move_count) <
                         std::tie(best.cost, best.move_count))) {
            best = std::move(candidate);
        }
    };
    Result probe;
    search<Cell>(map, algorithm, probe, nullptr, 12000);
    keep(std::move(probe));

    // Compare the proven lower bounds after equal work in each direction.
    // Reverse pulling can avoid exploring many placements near clustered goals.
    constexpr std::size_t pilot_size = 24000;
    Pending forward, backward;
    Result pilot;
    search<Cell>(map, algorithm, pilot, upper(), pilot_size, nullptr, &forward);
    keep(std::move(pilot));
    if (forward.index != no_parent) {
        const auto reverse = reverse_map(map);
        const auto seeds = finishing_cells(map);
        probe = {};
        search<Cell>(reverse, algorithm, probe, upper(), 12000, &seeds);
        keep(std::move(probe));
        pilot = {};
        search<Cell>(reverse, algorithm, pilot, upper(), pilot_size, &seeds, &backward);
        keep(std::move(pilot));
        if (backward.index != no_parent) {
            Result exact;
            if (std::tie(backward.cost, backward.moves) > std::tie(forward.cost, forward.moves)) {
                search<Cell>(reverse, algorithm, exact, upper(), 0, &seeds);
            } else {
                search<Cell>(map, algorithm, exact, upper());
            }
            keep(std::move(exact));
        }
    }
    result = std::move(best);
    result.expanded_states = expanded;
}

}  // namespace

std::string_view name(Algorithm algorithm) {
    switch (algorithm) {
        case Algorithm::bfs: return "bfs";
        case Algorithm::dijkstra: return "dijkstra";
        case Algorithm::astar: return "astar";
    }
    return {};
}

std::string_view name(Status status) {
    switch (status) {
        case Status::solved: return "solved";
        case Status::unsolvable: return "unsolvable";
        case Status::invalid: return "invalid";
        case Status::unsupported: return "unsupported";
    }
    return {};
}

Result solve(const Map& map, Algorithm algorithm) {
    const auto started = std::chrono::steady_clock::now();
    Result result;
    if (!map.valid) {
        result.status = Status::invalid;
    } else if (map.boxes == map.targets) {
        result.status = Status::solved;
    } else if (std::none_of(map.boxes.begin(), map.boxes.end(),
                            [&](int box) { return map.dead[box]; })) {
        if (map.boxes.size() > exact_box_limit) {
            solve_corridors(map, algorithm != Algorithm::bfs, result);
        } else if (map.tiles.size() <= std::numeric_limits<std::uint16_t>::max() + 1U) {
            solve_search<std::uint16_t>(map, algorithm, result);
        } else {
            solve_search<std::uint32_t>(map, algorithm, result);
        }
    }
    result.elapsed_us = std::chrono::duration_cast<std::chrono::microseconds>(
        std::chrono::steady_clock::now() - started).count();
    return result;
}

}  // namespace sokoban
