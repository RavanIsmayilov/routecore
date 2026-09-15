#include "routecore/algorithms/yen.hpp"
#include <algorithm>
#include <queue>
#include <set>

namespace routecore {

namespace {

struct Candidate {
    SearchResult result;
    bool operator>(const Candidate& other) const { return result.path.cost > other.result.path.cost; }
};

bool same_edges(const Path& left, const Path& right) {
    return left.edges == right.edges;
}

Path join_paths(const Path& root, const Path& spur) {
    Path joined = root;
    if (spur.nodes.empty()) return joined;
    joined.nodes.insert(joined.nodes.end(), spur.nodes.begin() + 1, spur.nodes.end());
    joined.edges.insert(joined.edges.end(), spur.edges.begin(), spur.edges.end());
    joined.cost = checked_sum(root.cost, spur.cost);
    return joined;
}

double prefix_cost(const Graph& graph, const Scenario& scenario, const RoutingOptions& options, const Path& path, std::size_t edge_count) {
    double cost = 0.0;
    for (std::size_t index = 0; index < edge_count; ++index) {
        const auto edge = path.edges.at(index);
        cost = checked_sum(cost, edge_cost(graph.edges()[edge], scenario.state(edge), options).score);
    }
    return cost;
}

}

std::vector<SearchResult> yen_alternatives(const Graph& graph, const Scenario& scenario, NodeIndex source, NodeIndex destination, RoutingOptions options) {
    options.algorithm = Algorithm::dijkstra;
    auto first = dijkstra_search(graph, scenario, source, destination, options);
    if (!first.found) return {first};
    std::vector<SearchResult> accepted{first};
    std::vector<Path> enumerated{first.path};
    std::priority_queue<Candidate, std::vector<Candidate>, std::greater<Candidate>> candidates;
    std::size_t spur_evaluations = 0;
    for (std::size_t kth = 1; kth < options.maximum_alternatives; ++kth) {
        const auto previous = accepted.back().path;
        for (std::size_t spur_index = 0; spur_index + 1 < previous.nodes.size(); ++spur_index) {
            if (++spur_evaluations > options.maximum_spur_evaluations) throw Error(ExitCode::routing, "Alternative route spur evaluation limit reached");
            BlockSet blocked;
            Path root;
            root.nodes.assign(previous.nodes.begin(), previous.nodes.begin() + static_cast<std::ptrdiff_t>(spur_index + 1));
            root.edges.assign(previous.edges.begin(), previous.edges.begin() + static_cast<std::ptrdiff_t>(spur_index));
            root.cost = prefix_cost(graph, scenario, options, previous, spur_index);
            for (const auto& path : enumerated) {
                if (path.edges.size() > spur_index && path.nodes.size() > spur_index && std::equal(root.nodes.begin(), root.nodes.end(), path.nodes.begin())) blocked.edges.insert(path.edges.at(spur_index));
            }
            for (std::size_t root_index = 0; root_index < spur_index; ++root_index) blocked.nodes.insert(previous.nodes[root_index]);
            auto spur_options = options;
            spur_options.maximum_explored_nodes = options.maximum_spur_explored_nodes;
            auto spur = dijkstra_search(graph, scenario, previous.nodes[spur_index], destination, spur_options, blocked);
            if (!spur.found) continue;
            spur.path = join_paths(root, spur.path);
            bool duplicate = false;
            for (const auto& path : enumerated) duplicate = duplicate || same_edges(path, spur.path);
            if (duplicate) continue;
            enumerated.push_back(spur.path);
            const double ratio = first.path.cost == 0.0 ? 1.0 : spur.path.cost / first.path.cost;
            const double overlap = path_overlap_distance(graph, accepted.front().path, spur.path);
            const double base_distance = std::max(1.0, path_overlap_distance(graph, accepted.front().path, accepted.front().path));
            if (ratio <= options.maximum_route_cost_ratio && overlap / base_distance <= options.maximum_overlap_ratio) candidates.push({spur});
        }
        if (candidates.empty()) break;
        auto next = candidates.top().result;
        candidates.pop();
        for (const auto& route : accepted) {
            if (same_edges(route.path, next.path)) {
                if (candidates.empty()) return accepted;
                next = candidates.top().result;
                candidates.pop();
            }
        }
        accepted.push_back(next);
    }
    return accepted;
}

}
