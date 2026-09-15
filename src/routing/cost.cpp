#include "routecore/routing/cost.hpp"
#include <algorithm>

namespace routecore {

bool edge_allowed(const Edge& edge, const EdgeState& state, const RoutingOptions& options) {
    return state.enabled && allows(edge, options.mode) && !(options.avoid_tolls && edge.toll)
        && options.avoided_road_types.find(edge.road_type) == options.avoided_road_types.end();
}

EdgeCost edge_cost(const Edge& edge, const EdgeState& state, const RoutingOptions& options) {
    const double estimated = checked_product(edge.free_flow_time, state.traffic_multiplier);
    double score = edge.distance;
    std::vector<std::string> factors;
    factors.push_back("distance=" + std::to_string(edge.distance));
    if (options.preference == Preference::fastest_time) {
        score = estimated;
        factors.push_back("traffic_time=" + std::to_string(estimated));
    } else if (options.preference == Preference::avoid_tolls) {
        score = edge.distance + (edge.toll ? 1'000'000.0 : 0.0);
        factors.push_back(edge.toll ? "toll_penalty=1000000" : "toll_penalty=0");
    } else if (options.preference == Preference::balanced) {
        score = edge.distance + estimated * 8.0 + (edge.toll ? 500.0 : 0.0);
        factors.push_back("balanced_time_weight=8");
        if (edge.toll) factors.push_back("toll_penalty=500");
    }
    if (!nonnegative_finite(score)) throw Error(ExitCode::routing, "Route edge produced an invalid cost");
    return {score, edge.distance, edge.free_flow_time, estimated, factors};
}

double path_overlap_distance(const Graph& graph, const Path& left, const Path& right) {
    double shared = 0.0;
    std::set<EdgeIndex> right_edges(right.edges.begin(), right.edges.end());
    for (const auto edge : left.edges) {
        if (right_edges.contains(edge)) shared = checked_sum(shared, graph.edges()[edge].distance);
    }
    return shared;
}

}
