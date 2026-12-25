#pragma once

#include <cstddef>
#include <string>
#include <unordered_set>
#include <vector>

#include "routecore/graph/graph.hpp"
#include "routecore/graph/scenario.hpp"
#include "routecore/routing/cost.hpp"
#include "routecore/routing/options.hpp"
#include "routecore/routing/path.hpp"

namespace routecore {

struct BlockSet {
    std::unordered_set<NodeIndex> nodes;
    std::unordered_set<EdgeIndex> edges;
};

struct SearchResult {
    bool found = false;
    Path path;
    std::size_t explored_nodes = 0;
    std::vector<NodeIndex> visited;
    std::vector<std::string> warnings;
    std::string reason;
};

[[nodiscard]] SearchResult dijkstra_search(const Graph& graph, const Scenario& scenario, NodeIndex source, NodeIndex destination, const RoutingOptions& options, const BlockSet& blocked = {});
[[nodiscard]] SearchResult astar_search(const Graph& graph, const Scenario& scenario, NodeIndex source, NodeIndex destination, const RoutingOptions& options, const BlockSet& blocked = {});
[[nodiscard]] SearchResult bidirectional_search(const Graph& graph, const Scenario& scenario, NodeIndex source, NodeIndex destination, const RoutingOptions& options, const BlockSet& blocked = {});

}
