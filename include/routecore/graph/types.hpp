#pragma once

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "routecore/routing/mode.hpp"

namespace routecore {

using NodeIndex = std::size_t;
using EdgeIndex = std::size_t;

inline constexpr std::size_t invalid_index = std::numeric_limits<std::size_t>::max();

struct Coordinates {
    double latitude = 0.0;
    double longitude = 0.0;
};

struct Node {
    std::string id;
    std::string name;
    std::optional<Coordinates> coordinates;
    nlohmann::json metadata = nlohmann::json::object();
};

struct Edge {
    std::string id;
    NodeIndex source = invalid_index;
    NodeIndex destination = invalid_index;
    double distance = 0.0;
    double free_flow_time = 0.0;
    std::string road_type = "road";
    std::uint8_t modes = 0;
    bool toll = false;
    bool bidirectional = false;
    bool enabled = true;
    double traffic_multiplier = 1.0;
    nlohmann::json metadata = nlohmann::json::object();
};

struct NetworkData {
    std::vector<Node> nodes;
    std::vector<Edge> edges;
};

struct Arc {
    NodeIndex node;
    EdgeIndex edge;
};

[[nodiscard]] inline bool allows(const Edge& edge, Mode mode) noexcept {
    return (edge.modes & static_cast<std::uint8_t>(mode)) != 0;
}

[[nodiscard]] inline bool valid_coordinates(Coordinates point) noexcept {
    return std::isfinite(point.latitude) && std::isfinite(point.longitude)
        && std::abs(point.latitude) <= 90.0 && std::abs(point.longitude) <= 180.0;
}

}
