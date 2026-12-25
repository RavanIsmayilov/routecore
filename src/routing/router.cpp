#include "routecore/routing/router.hpp"
#include "routecore/algorithms/yen.hpp"
#include "routecore/routing/cost.hpp"

namespace routecore {

RouteResult make_route_result(const Graph& graph, const Scenario& scenario, SearchResult search, const RoutingOptions& options, std::string algorithm) {
    RouteResult result;
    result.mode = options.mode;
    result.preference = options.preference;
    result.algorithm = std::move(algorithm);
    result.explored_nodes = search.explored_nodes;
    result.visited = std::move(search.visited);
    result.warnings = std::move(search.warnings);
    result.no_route_reason = std::move(search.reason);
    result.found = search.found;
    result.path = std::move(search.path);
    if (!result.found) return result;
    if (result.path.nodes.size() > graph.nodes().size() + 1) throw Error(ExitCode::routing, "Route reconstruction exceeded graph size");
    for (const auto node : result.path.nodes) {
        if (const auto coordinates = graph.nodes()[node].coordinates) result.geometry.push_back(*coordinates);
    }
    for (const auto edge_index : result.path.edges) {
        const auto& edge = graph.edges()[edge_index];
        const auto& state = scenario.state(edge_index);
        result.distance = checked_sum(result.distance, edge.distance);
        result.free_flow_time = checked_sum(result.free_flow_time, free_flow_seconds(edge, options.mode));
        result.estimated_time = checked_sum(result.estimated_time, estimated_seconds(edge, state, options.mode));
    }
    return result;
}

RouteResult route(const Graph& graph, const Scenario& scenario, NodeIndex source, NodeIndex destination, RoutingOptions options) {
    SearchResult search;
    std::string algorithm = std::string(name(options.algorithm));
    if (options.algorithm == Algorithm::astar) search = astar_search(graph, scenario, source, destination, options);
    else if (options.algorithm == Algorithm::bidirectional) search = bidirectional_search(graph, scenario, source, destination, options);
    else search = dijkstra_search(graph, scenario, source, destination, options);
    return make_route_result(graph, scenario, std::move(search), options, std::move(algorithm));
}

std::vector<RouteResult> alternatives(const Graph& graph, const Scenario& scenario, NodeIndex source, NodeIndex destination, RoutingOptions options) {
    const auto searches = yen_alternatives(graph, scenario, source, destination, options);
    std::vector<RouteResult> results;
    results.reserve(searches.size());
    for (auto search : searches) results.push_back(make_route_result(graph, scenario, std::move(search), options, "yen+dijkstra"));
    return results;
}

}
