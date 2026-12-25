#include "routecore/graph/graph.hpp"
#include <algorithm>
#include <cmath>

namespace routecore {

namespace {
constexpr double earth_radius_meters = 6'371'000.0;
double radians(double degrees) noexcept { return degrees * 3.14159265358979323846 / 180.0; }
}

double haversine_meters(Coordinates left, Coordinates right) noexcept {
    const double dlat = radians(right.latitude - left.latitude);
    const double dlon = radians(right.longitude - left.longitude);
    const double a = std::sin(dlat / 2.0) * std::sin(dlat / 2.0)
        + std::cos(radians(left.latitude)) * std::cos(radians(right.latitude))
        * std::sin(dlon / 2.0) * std::sin(dlon / 2.0);
    return 2.0 * earth_radius_meters * std::asin(std::min(1.0, std::sqrt(a)));
}

Graph::Graph(NetworkData data) : nodes_(std::move(data.nodes)), edges_(std::move(data.edges)) {
    forward_.resize(nodes_.size());
    reverse_.resize(nodes_.size());
    node_lookup_.reserve(nodes_.size());
    edge_lookup_.reserve(edges_.size());
    for (NodeIndex index = 0; index < nodes_.size(); ++index) node_lookup_.emplace(nodes_[index].id, index);
    for (EdgeIndex index = 0; index < edges_.size(); ++index) {
        const auto& edge = edges_[index];
        edge_lookup_.emplace(edge.id, index);
        forward_.at(edge.source).push_back({edge.destination, index});
        reverse_.at(edge.destination).push_back({edge.source, index});
        if (edge.bidirectional) {
            forward_.at(edge.destination).push_back({edge.source, index});
            reverse_.at(edge.source).push_back({edge.destination, index});
        }
        const auto& source = nodes_.at(edge.source);
        const auto& destination = nodes_.at(edge.destination);
        if (!source.coordinates || !destination.coordinates) missing_coordinate_edge_ = true;
        if (source.coordinates && destination.coordinates && edge.distance + 0.001 < haversine_meters(*source.coordinates, *destination.coordinates)) {
            geometric_distance_violation_ = true;
        }
    }
}

std::span<const Node> Graph::nodes() const noexcept { return {nodes_.data(), nodes_.size()}; }
std::span<const Edge> Graph::edges() const noexcept { return {edges_.data(), edges_.size()}; }
std::span<const Arc> Graph::outgoing(NodeIndex node) const { return {forward_.at(node).data(), forward_.at(node).size()}; }
std::span<const Arc> Graph::incoming(NodeIndex node) const { return {reverse_.at(node).data(), reverse_.at(node).size()}; }

std::optional<NodeIndex> Graph::find_node(std::string_view id) const {
    const auto found = node_lookup_.find(std::string(id));
    if (found == node_lookup_.end()) return std::nullopt;
    return found->second;
}

NodeIndex Graph::require_node(std::string_view id) const {
    const auto found = find_node(id);
    if (!found) throw Error(ExitCode::arguments, "Unknown node id: " + std::string(id));
    return *found;
}

std::optional<EdgeIndex> Graph::find_edge(std::string_view id) const {
    const auto found = edge_lookup_.find(std::string(id));
    if (found == edge_lookup_.end()) return std::nullopt;
    return found->second;
}

EdgeIndex Graph::require_edge(std::string_view id) const {
    const auto found = find_edge(id);
    if (!found) throw Error(ExitCode::arguments, "Unknown edge id: " + std::string(id));
    return *found;
}

bool Graph::has_geometric_distance_violation() const noexcept { return geometric_distance_violation_; }
bool Graph::has_missing_coordinate_edge() const noexcept { return missing_coordinate_edge_; }

double Graph::maximum_free_flow_speed(Mode mode) const noexcept {
    double speed = 0.0;
    for (const auto& edge : edges_) {
        if (edge.enabled && allows(edge, mode) && edge.free_flow_time > 0.0) speed = std::max(speed, edge.distance / edge.free_flow_time);
    }
    const double cruising_speed = cruising_speed_mps(mode);
    return cruising_speed > 0.0 ? std::min(speed, cruising_speed) : speed;
}

}
