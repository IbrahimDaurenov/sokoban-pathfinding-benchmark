#pragma once

#include <array>
#include <cstdint>
#include <istream>
#include <optional>
#include <string>
#include <vector>

namespace sokoban {

inline constexpr int exact_box_limit = 12;
inline constexpr std::array<char, 4> move_letters{'U', 'D', 'L', 'R'};

enum Tile : std::uint8_t { wall, floor, target };

struct Map {
    int cols = 0;
    int rows = 0;
    int player = -1;
    bool valid = false;
    std::vector<int> boxes;
    std::vector<int> targets;
    std::vector<Tile> tiles;
    std::vector<std::uint8_t> dead;
    std::vector<std::string> grid;
};

inline std::array<int, 4> move_offsets(const Map& map) {
    return {-map.cols, map.cols, -1, 1};
}

inline bool is_wall(const Map& map, int cell) { return map.tiles[cell] == Tile::wall; }
inline bool is_target(const Map& map, int cell) { return map.tiles[cell] == Tile::target; }

std::optional<Map> parse_map(std::istream& input);

}  // namespace sokoban
