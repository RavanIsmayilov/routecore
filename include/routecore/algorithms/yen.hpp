#pragma once

#include <vector>

#include "routecore/algorithms/search.hpp"

namespace routecore {

[[nodiscard]] std::vector<SearchResult> yen_alternatives(const Graph& graph, const Scenario& scenario, NodeIndex source, NodeIndex destination, RoutingOptions options);

}
