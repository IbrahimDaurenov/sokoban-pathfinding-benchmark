#include "map.hpp"
#include "solver.hpp"

#include <fstream>
#include <iostream>
#include <optional>
#include <string_view>

namespace {

std::optional<sokoban::Algorithm> parse_algorithm(std::string_view value) {
    for (const auto algorithm : {sokoban::Algorithm::bfs, sokoban::Algorithm::dijkstra,
                                 sokoban::Algorithm::astar}) {
        if (value == sokoban::name(algorithm)) {
            return algorithm;
        }
    }
    return std::nullopt;
}

int usage() {
    std::cerr << "Usage: ./sokoban --map <file> --algo bfs|dijkstra|astar"
                 " [--export-json <path>]\n";
    return 2;
}

void write_json_string(std::ostream& out, std::string_view text) {
    constexpr std::string_view digits = "0123456789abcdef";
    out << '"';
    for (const unsigned char c : text) {
        if (c == '"' || c == '\\') {
            out << '\\' << static_cast<char>(c);
        } else if (c < 32 || c >= 127) {
            out << "\\u00" << digits[c >> 4] << digits[c & 15];
        } else {
            out << static_cast<char>(c);
        }
    }
    out << '"';
}

bool export_json(const char* path, const std::optional<sokoban::Map>& map,
                 sokoban::Algorithm algorithm, const sokoban::Result& result) {
    std::ofstream out(path);
    out << "{\"cols\":" << (map ? map->cols : 0)
        << ",\"rows\":" << (map ? map->rows : 0)
        << ",\"boxes\":" << (map ? map->boxes.size() : 0)
        << ",\"grid\":[";
    if (map) {
        for (std::size_t row = 0; row < map->grid.size(); ++row) {
            if (row > 0) {
                out << ',';
            }
            write_json_string(out, map->grid[row]);
        }
    }
    out << "],\"algorithm\":\"" << sokoban::name(algorithm)
        << "\",\"status\":\"" << sokoban::name(result.status)
        << "\",\"stats\":{\"runtime_ms\":" << result.elapsed_us / 1000
        << '.' << (result.elapsed_us / 100) % 10 << (result.elapsed_us / 10) % 10
        << result.elapsed_us % 10
        << ",\"expanded_states\":" << result.expanded_states
        << ",\"moves\":" << result.move_count << ",\"pushes\":" << result.push_count
        << ",\"weighted_cost\":" << result.weighted_cost()
        << ",\"search_cost\":" << result.cost << "},\"move_sequence\":";
    write_json_string(out, result.moves);
    out << "}\n";
    out.close();
    return static_cast<bool>(out);
}

}  // namespace

int main(int argc, char* argv[]) {
    const char* path = nullptr;
    const char* json_path = nullptr;
    std::optional<sokoban::Algorithm> algorithm;
    for (int i = 1; i < argc; i += 2) {
        if (i + 1 >= argc) {
            return usage();
        }
        const std::string_view flag = argv[i];
        if (flag == "--map" && !path) {
            path = argv[i + 1];
        } else if (flag == "--algo" && !algorithm) {
            algorithm = parse_algorithm(argv[i + 1]);
            if (!algorithm) {
                return usage();
            }
        } else if (flag == "--export-json" && !json_path) {
            json_path = argv[i + 1];
        } else {
            return usage();
        }
    }
    if (!path || !algorithm) {
        return usage();
    }

    std::ifstream input(path);
    const auto map = sokoban::parse_map(input);
    sokoban::Result result;
    if (map) {
        result = sokoban::solve(*map, *algorithm);
    } else {
        result.status = sokoban::Status::invalid;
    }
    if (json_path && !export_json(json_path, map, *algorithm, result)) {
        std::cerr << "Could not write JSON to " << json_path << '\n';
        return 1;
    }

    const bool solved = result.status == sokoban::Status::solved;
    const auto status = result.status == sokoban::Status::invalid
        ? sokoban::name(sokoban::Status::unsolvable) : sokoban::name(result.status);
    std::cout << (solved ? result.moves : "No solution!") << '\n';
    std::cerr << "status=" << status << " cost=" << result.cost
              << " moves=" << result.move_count << " pushes=" << result.push_count
              << " expanded=" << result.expanded_states
              << " elapsed_us=" << result.elapsed_us << '\n';
}
