#include "routecore/api/route_view.hpp"
#include "routecore/api/network_view.hpp"
#include "routecore/export/route_export.hpp"
#include "routecore/routing/cost.hpp"

namespace routecore::api {

nlohmann::json route_with_segments(const Graph& graph, const Scenario& scenario, const RouteResult& result) {
    auto document = route_to_json(graph, result);
    auto segments = nlohmann::json::array();
    for (const auto index : result.path.edges) {
        const auto& edge = graph.edges()[index];
        segments.push_back({
            {"edge", edge.id},
            {"name", edge_name(edge)},
            {"road_type", edge.road_type},
            {"toll", edge.toll},
            {"distance_meters", edge.distance},
            {"seconds", estimated_seconds(edge, scenario.state(index), result.mode)}
        });
    }
    document["segments"] = std::move(segments);
    return document;
}

nlohmann::json visited_to_json(const Graph& graph, const RouteResult& result) {
    auto visited = nlohmann::json::array();
    for (const auto node : result.visited) visited.push_back(graph.nodes()[node].id);
    return visited;
}

}
