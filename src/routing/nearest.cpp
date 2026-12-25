#include "routecore/routing/nearest.hpp"
#include <algorithm>
#include <cmath>
#include <string>
#include <unordered_map>
#include <vector>
#include "routecore/core/numeric.hpp"

namespace routecore {

NodeIndex nearest_node(const Graph& graph, Coordinates point, Mode mode, double radius) {
    if (!valid_coordinates(point)) throw Error(ExitCode::arguments, "Nearest coordinates are invalid");
    auto compatible = [&](NodeIndex index) {
        for (const auto arc : graph.outgoing(index)) {
            if (allows(graph.edges()[arc.edge], mode)) return true;
        }
        return false;
    };
    auto consider = [&](NodeIndex index, double& best, NodeIndex& best_node) {
        const auto coordinates = graph.nodes()[index].coordinates;
        if (!coordinates || !compatible(index)) return;
        const double distance = haversine_meters(point, *coordinates);
        if (distance < best) {
            best = distance;
            best_node = index;
        }
    };
    double best = infinity;
    NodeIndex best_node = invalid_index;
    if (graph.nodes().size() > 2'048) {
        constexpr double cell = 0.01;
        std::unordered_map<std::string, std::vector<NodeIndex>> grid;
        auto key = [&](Coordinates value) {
            const auto lat_cell = static_cast<int>(std::floor((value.latitude + 90.0) / cell));
            const auto lon_cell = static_cast<int>(std::floor((value.longitude + 180.0) / cell));
            return std::to_string(lat_cell) + ":" + std::to_string(lon_cell);
        };
        for (NodeIndex index = 0; index < graph.nodes().size(); ++index) {
            if (graph.nodes()[index].coordinates) grid[key(*graph.nodes()[index].coordinates)].push_back(index);
        }
        const int radius_cells = std::max(1, static_cast<int>(std::ceil(radius / 1000.0)));
        const int center_lat = static_cast<int>(std::floor((point.latitude + 90.0) / cell));
        const int center_lon = static_cast<int>(std::floor((point.longitude + 180.0) / cell));
        for (int dlat = -radius_cells; dlat <= radius_cells; ++dlat) {
            for (int dlon = -radius_cells; dlon <= radius_cells; ++dlon) {
                const auto found = grid.find(std::to_string(center_lat + dlat) + ":" + std::to_string(center_lon + dlon));
                if (found == grid.end()) continue;
                for (const auto index : found->second) consider(index, best, best_node);
            }
        }
    }
    if (best_node == invalid_index) {
        for (NodeIndex index = 0; index < graph.nodes().size(); ++index) consider(index, best, best_node);
    }
    if (best_node == invalid_index || best > radius) throw Error(ExitCode::no_route, "No compatible node found within radius");
    return best_node;
}

}
