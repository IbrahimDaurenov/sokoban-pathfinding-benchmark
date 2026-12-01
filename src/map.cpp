#include "map.hpp"

#include <limits>
#include <sstream>
#include <utility>

using namespace std;

namespace sokoban {
namespace {

void find_dead_squares(Map& map) {
    // Reverse pushes require a free predecessor and a free support square.
    map.dead.assign(map.tiles.size(), 1);
    auto queue = map.targets;
    for (const int target : queue) {
        map.dead[target] = 0;
    }

    const auto offsets = move_offsets(map);
    for (size_t head = 0; head < queue.size(); ++head) {
        for (const int offset : offsets) {
            const int previous = queue[head] + offset;
            if (!is_wall(map, previous) && map.dead[previous] &&
                !is_wall(map, previous + offset)) {
                map.dead[previous] = 0;
                queue.push_back(previous);
            }
        }
    }
}

}  // namespace

optional<Map> parse_map(istream& input) {
    Map map;
    string line, extra;
    if (!getline(input, line)) {
        return nullopt;
    }
    istringstream header(line);
    if (!(header >> map.cols >> map.rows) || (header >> extra) ||
        map.cols < 3 || map.rows < 3 ||
        map.rows > numeric_limits<int>::max() / map.cols) {
        return nullopt;
    }

    int players = 0;
    bool valid = true;
    for (int row = 0; row < map.rows; ++row) {
        if (!getline(input, line)) {
            return nullopt;
        }
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (line.size() != static_cast<size_t>(map.cols)) {
            return nullopt;
        }
        for (int col = 0; col < map.cols; ++col) {
            const char symbol = line[col];
            const int cell = row * map.cols + col;
            const bool boundary = row == 0 || row == map.rows - 1 ||
                                  col == 0 || col == map.cols - 1;
            if (boundary && symbol != '#') {
                valid = false;
            }

            Tile tile = Tile::floor;
            switch (symbol) {
                case '#':
                    tile = Tile::wall;
                    break;
                case 'S':
                    ++players;
                    map.player = cell;
                    break;
                case 'R':
                case 'B':
                    map.boxes.push_back(cell);
                    if (symbol == 'B') {
                        break;
                    }
                    [[fallthrough]];
                case 'T':
                    map.targets.push_back(cell);
                    tile = Tile::target;
                    break;
                case '.':
                    break;
                default:
                    valid = false;
                    break;
            }
            map.tiles.push_back(tile);
        }
        map.grid.push_back(move(line));
    }

    map.valid = valid && players == 1 && map.boxes.size() == map.targets.size() &&
                !(input >> extra) && !input.bad();
    if (map.valid) {
        find_dead_squares(map);
    }
    return map;
}

}  // namespace sokoban
