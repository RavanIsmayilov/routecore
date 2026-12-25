#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "routecore/algorithms/search.hpp"
#include "routecore/graph/graph.hpp"
#include "routecore/graph/scenario.hpp"
#include "routecore/routing/options.hpp"
#include "routecore/routing/path.hpp"

namespace routecore {

struct RouteResult {
    bool found = false;
    Path path;
    double distance = 0.0;
    double free_flow_time = 0.0;
    double estimated_time = 0.0;
    Mode mode = Mode::car;
    Preference preference = Preference::shortest_distance;
    std::string algorithm;
    std::size_t explored_nodes = 0;
    std::vector<NodeIndex> visited;
    std::vector<Coordinates> geometry;
    std::vector<std::string> warnings;
    std::string no_route_reason;
};

[[nodiscard]] RouteResult make_route_result(const Graph& graph, const Scenario& scenario, SearchResult search, const RoutingOptions& options, std::string algorithm);
[[nodiscard]] RouteResult route(const Graph& graph, const Scenario& scenario, NodeIndex source, NodeIndex destination, RoutingOptions options);
[[nodiscard]] std::vector<RouteResult> alternatives(const Graph& graph, const Scenario& scenario, NodeIndex source, NodeIndex destination, RoutingOptions options);

}
