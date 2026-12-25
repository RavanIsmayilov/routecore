#pragma once

#include <set>
#include <string>
#include <vector>

#include "routecore/core/numeric.hpp"
#include "routecore/graph/graph.hpp"
#include "routecore/graph/scenario.hpp"
#include "routecore/routing/options.hpp"
#include "routecore/routing/path.hpp"

namespace routecore {

struct EdgeCost {
    double score = 0.0;
    double distance = 0.0;
    double free_flow_time = 0.0;
    double estimated_time = 0.0;
    std::vector<std::string> factors;
};

[[nodiscard]] double free_flow_seconds(const Edge& edge, Mode mode) noexcept;
[[nodiscard]] double estimated_seconds(const Edge& edge, const EdgeState& state, Mode mode);
[[nodiscard]] bool edge_allowed(const Edge& edge, const EdgeState& state, const RoutingOptions& options);
[[nodiscard]] EdgeCost edge_cost(const Edge& edge, const EdgeState& state, const RoutingOptions& options);
[[nodiscard]] double path_overlap_distance(const Graph& graph, const Path& left, const Path& right);

}
