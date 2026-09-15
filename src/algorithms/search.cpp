#include "routecore/algorithms/search.hpp"
#include <algorithm>
#include <queue>
#include <unordered_map>

namespace routecore {

namespace {

struct QueueItem {
    double priority;
    double distance;
    NodeIndex node;
    bool operator>(const QueueItem& other) const { return priority > other.priority; }
};

Path reconstruct(NodeIndex source, NodeIndex destination, const std::vector<NodeIndex>& previous_node, const std::vector<EdgeIndex>& previous_edge, double cost) {
    if (source == destination) return {{source}, {}, 0.0};
    std::vector<NodeIndex> nodes;
    std::vector<EdgeIndex> edges;
    NodeIndex current = destination;
    std::size_t guard = 0;
    while (current != source) {
        if (current >= previous_node.size() || previous_node[current] == invalid_index || ++guard > previous_node.size()) {
            throw Error(ExitCode::routing, "Route reconstruction failed");
        }
        nodes.push_back(current);
        edges.push_back(previous_edge[current]);
        current = previous_node[current];
    }
    nodes.push_back(source);
    std::reverse(nodes.begin(), nodes.end());
    std::reverse(edges.begin(), edges.end());
    return {nodes, edges, cost};
}

double heuristic(const Graph& graph, NodeIndex node, NodeIndex destination, const RoutingOptions& options, std::vector<std::string>& warnings) {
    if (graph.has_geometric_distance_violation()) {
        if (warnings.empty()) warnings.push_back("A* heuristic disabled because an edge distance is shorter than haversine distance");
        return 0.0;
    }
    if (graph.has_missing_coordinate_edge()) {
        if (warnings.empty()) warnings.push_back("A* heuristic disabled because at least one edge is missing endpoint coordinates");
        return 0.0;
    }
    const auto& from = graph.nodes()[node];
    const auto& to = graph.nodes()[destination];
    if (!from.coordinates || !to.coordinates) return 0.0;
    const double distance = haversine_meters(*from.coordinates, *to.coordinates);
    if (options.preference == Preference::fastest_time || options.preference == Preference::balanced) {
        const double actual = graph.maximum_free_flow_speed(options.mode);
        if (options.maximum_speed_mps > 0.0 && options.maximum_speed_mps + 0.001 < actual) throw Error(ExitCode::arguments, "Configured maximum speed is below graph free-flow speed");
        const double speed = options.maximum_speed_mps > 0.0 ? options.maximum_speed_mps : actual;
        if (speed <= 0.0) return 0.0;
        return distance / speed;
    }
    return distance;
}

SearchResult single_source(const Graph& graph, const Scenario& scenario, NodeIndex source, NodeIndex destination, const RoutingOptions& options, const BlockSet& blocked, bool use_heuristic) {
    SearchResult result;
    if (source == destination) {
        result.found = true;
        result.path = {{source}, {}, 0.0};
        return result;
    }
    std::vector<double> best(graph.nodes().size(), infinity);
    std::vector<NodeIndex> previous_node(graph.nodes().size(), invalid_index);
    std::vector<EdgeIndex> previous_edge(graph.nodes().size(), invalid_index);
    std::priority_queue<QueueItem, std::vector<QueueItem>, std::greater<QueueItem>> queue;
    best[source] = 0.0;
    queue.push({0.0, 0.0, source});
    while (!queue.empty()) {
        const auto current = queue.top();
        queue.pop();
        if (current.distance != best[current.node]) continue;
        if (++result.explored_nodes > options.maximum_explored_nodes) {
            result.reason = "Explored-node limit reached";
            return result;
        }
        if (current.node == destination) {
            result.found = true;
            result.path = reconstruct(source, destination, previous_node, previous_edge, best[destination]);
            return result;
        }
        for (const auto arc : graph.outgoing(current.node)) {
            if (blocked.nodes.contains(arc.node) || blocked.edges.contains(arc.edge)) continue;
            const auto& edge = graph.edges()[arc.edge];
            const auto& state = scenario.state(arc.edge);
            if (!edge_allowed(edge, state, options)) continue;
            const auto cost = edge_cost(edge, state, options);
            const double next = checked_sum(current.distance, cost.score);
            if (next < best[arc.node]) {
                best[arc.node] = next;
                previous_node[arc.node] = current.node;
                previous_edge[arc.node] = arc.edge;
                const double h = use_heuristic ? heuristic(graph, arc.node, destination, options, result.warnings) : 0.0;
                queue.push({checked_sum(next, h), next, arc.node});
            }
        }
    }
    result.reason = "No route found for the selected mode and constraints";
    return result;
}

bool requires_bidirectional_fallback(const Graph& graph, const RoutingOptions& options, const BlockSet& blocked) {
    if (!blocked.edges.empty() || !blocked.nodes.empty() || options.avoid_tolls || !options.avoided_road_types.empty()) return true;
    for (const auto& edge : graph.edges()) {
        if (!edge.bidirectional || !allows(edge, options.mode)) return true;
    }
    return false;
}

}

SearchResult dijkstra_search(const Graph& graph, const Scenario& scenario, NodeIndex source, NodeIndex destination, const RoutingOptions& options, const BlockSet& blocked) {
    return single_source(graph, scenario, source, destination, options, blocked, false);
}

SearchResult astar_search(const Graph& graph, const Scenario& scenario, NodeIndex source, NodeIndex destination, const RoutingOptions& options, const BlockSet& blocked) {
    auto result = single_source(graph, scenario, source, destination, options, blocked, true);
    if (graph.has_geometric_distance_violation()) result.warnings.push_back("A* used zero heuristic due to non-geographic edge distances");
    if (graph.has_missing_coordinate_edge()) result.warnings.push_back("A* used zero heuristic due to missing edge endpoint coordinates");
    return result;
}

SearchResult bidirectional_search(const Graph& graph, const Scenario& scenario, NodeIndex source, NodeIndex destination, const RoutingOptions& options, const BlockSet& blocked) {
    if (requires_bidirectional_fallback(graph, options, blocked)) {
        auto fallback = dijkstra_search(graph, scenario, source, destination, options, blocked);
        fallback.warnings.push_back("Bidirectional search fell back to Dijkstra because reverse traversal could differ under current filters");
        return fallback;
    }
    SearchResult result;
    if (source == destination) {
        result.found = true;
        result.path = {{source}, {}, 0.0};
        return result;
    }
    const auto count = graph.nodes().size();
    std::vector<double> forward_best(count, infinity), backward_best(count, infinity);
    std::vector<NodeIndex> forward_prev(count, invalid_index), backward_next(count, invalid_index);
    std::vector<EdgeIndex> forward_edge(count, invalid_index), backward_edge(count, invalid_index);
    std::priority_queue<QueueItem, std::vector<QueueItem>, std::greater<QueueItem>> forward_queue, backward_queue;
    forward_best[source] = 0.0;
    backward_best[destination] = 0.0;
    forward_queue.push({0.0, 0.0, source});
    backward_queue.push({0.0, 0.0, destination});
    double best_total = infinity;
    NodeIndex meeting = invalid_index;
    while (!forward_queue.empty() && !backward_queue.empty()) {
        if (forward_queue.top().distance + backward_queue.top().distance >= best_total) break;
        const bool expand_forward = forward_queue.top().distance <= backward_queue.top().distance;
        auto& queue = expand_forward ? forward_queue : backward_queue;
        const auto current = queue.top();
        queue.pop();
        const auto& best = expand_forward ? forward_best : backward_best;
        if (current.distance != best[current.node]) continue;
        if (++result.explored_nodes > options.maximum_explored_nodes) {
            result.reason = "Explored-node limit reached";
            return result;
        }
        const auto arcs = expand_forward ? graph.outgoing(current.node) : graph.incoming(current.node);
        for (const auto arc : arcs) {
            const auto& edge = graph.edges()[arc.edge];
            const auto& state = scenario.state(arc.edge);
            if (!edge_allowed(edge, state, options)) continue;
            const double next = checked_sum(current.distance, edge_cost(edge, state, options).score);
            if (expand_forward) {
                if (next < forward_best[arc.node]) {
                    forward_best[arc.node] = next;
                    forward_prev[arc.node] = current.node;
                    forward_edge[arc.node] = arc.edge;
                    forward_queue.push({next, next, arc.node});
                    if (backward_best[arc.node] < infinity && checked_sum(next, backward_best[arc.node]) < best_total) {
                        best_total = next + backward_best[arc.node];
                        meeting = arc.node;
                    }
                }
            } else if (next < backward_best[arc.node]) {
                backward_best[arc.node] = next;
                backward_next[arc.node] = current.node;
                backward_edge[arc.node] = arc.edge;
                backward_queue.push({next, next, arc.node});
                if (forward_best[arc.node] < infinity && checked_sum(next, forward_best[arc.node]) < best_total) {
                    best_total = next + forward_best[arc.node];
                    meeting = arc.node;
                }
            }
        }
    }
    if (meeting == invalid_index) {
        result.reason = "No route found for the selected mode and constraints";
        return result;
    }
    auto first = reconstruct(source, meeting, forward_prev, forward_edge, forward_best[meeting]);
    NodeIndex current = meeting;
    std::size_t guard = 0;
    while (current != destination) {
        if (current >= backward_next.size() || backward_next[current] == invalid_index || ++guard > count) throw Error(ExitCode::routing, "Bidirectional route reconstruction failed");
        first.edges.push_back(backward_edge[current]);
        current = backward_next[current];
        first.nodes.push_back(current);
    }
    first.cost = best_total;
    result.path = std::move(first);
    result.found = true;
    return result;
}

}
