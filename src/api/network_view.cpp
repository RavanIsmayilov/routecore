#include "routecore/api/network_view.hpp"

namespace routecore::api {

namespace {

nlohmann::json modes_to_json(const Edge& edge) {
    auto modes = nlohmann::json::array();
    for (const auto mode : {Mode::car, Mode::bicycle, Mode::walk}) {
        if (allows(edge, mode)) modes.push_back(name(mode));
    }
    return modes;
}

nlohmann::json node_to_json(const Node& node) {
    nlohmann::json document{
        {"id", node.id},
        {"name", node.name},
        {"place", node.metadata.value("place", false)},
        {"lat", nullptr},
        {"lon", nullptr}
    };
    if (node.coordinates) {
        document["lat"] = node.coordinates->latitude;
        document["lon"] = node.coordinates->longitude;
    }
    return document;
}

nlohmann::json edge_to_json(const Graph& graph, const Edge& edge) {
    return {
        {"id", edge.id},
        {"name", edge_name(edge)},
        {"from", graph.nodes()[edge.source].id},
        {"to", graph.nodes()[edge.destination].id},
        {"distance_meters", edge.distance},
        {"free_flow_seconds", edge.free_flow_time},
        {"road_type", edge.road_type},
        {"modes", modes_to_json(edge)},
        {"toll", edge.toll},
        {"bidirectional", edge.bidirectional},
        {"enabled", edge.enabled}
    };
}

}

std::string edge_name(const Edge& edge) {
    return edge.metadata.value("name", edge.id);
}

nlohmann::json network_to_json(const Graph& graph) {
    auto nodes = nlohmann::json::array();
    auto edges = nlohmann::json::array();
    for (const auto& node : graph.nodes()) nodes.push_back(node_to_json(node));
    for (const auto& edge : graph.edges()) edges.push_back(edge_to_json(graph, edge));
    return {{"nodes", std::move(nodes)}, {"edges", std::move(edges)}};
}

}
