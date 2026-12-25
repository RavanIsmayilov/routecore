#pragma once

#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "routecore/core/error.hpp"
#include "routecore/graph/types.hpp"

namespace routecore {

[[nodiscard]] double haversine_meters(Coordinates left, Coordinates right) noexcept;

class Graph {
public:
    explicit Graph(NetworkData data);

    [[nodiscard]] std::span<const Node> nodes() const noexcept;
    [[nodiscard]] std::span<const Edge> edges() const noexcept;
    [[nodiscard]] std::span<const Arc> outgoing(NodeIndex node) const;
    [[nodiscard]] std::span<const Arc> incoming(NodeIndex node) const;

    [[nodiscard]] std::optional<NodeIndex> find_node(std::string_view id) const;
    [[nodiscard]] NodeIndex require_node(std::string_view id) const;
    [[nodiscard]] std::optional<EdgeIndex> find_edge(std::string_view id) const;
    [[nodiscard]] EdgeIndex require_edge(std::string_view id) const;

    [[nodiscard]] bool has_geometric_distance_violation() const noexcept;
    [[nodiscard]] bool has_missing_coordinate_edge() const noexcept;
    [[nodiscard]] double maximum_free_flow_speed(Mode mode) const noexcept;

private:
    std::vector<Node> nodes_;
    std::vector<Edge> edges_;
    std::vector<std::vector<Arc>> forward_;
    std::vector<std::vector<Arc>> reverse_;
    std::unordered_map<std::string, NodeIndex> node_lookup_;
    std::unordered_map<std::string, EdgeIndex> edge_lookup_;
    bool geometric_distance_violation_ = false;
    bool missing_coordinate_edge_ = false;
};

}
