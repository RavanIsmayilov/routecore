#include "routecore/presentation/output.hpp"
#include <algorithm>
#include <fmt/format.h>
#include <queue>

namespace routecore {

std::string render_route_human(const Graph& graph, const RouteResult& result, bool detail) {
    if (!result.found) return fmt::format("No route: {}\nExplored nodes: {}\n", result.no_route_reason, result.explored_nodes);
    std::string text = fmt::format("Route {} -> {}\nAlgorithm: {}\nMode: {}\nPreference: {}\nDistance: {:.1f} m\nFree-flow: {:.1f} s\nEstimated: {:.1f} s\nExplored: {}\n",
        graph.nodes()[result.path.nodes.front()].id, graph.nodes()[result.path.nodes.back()].id, result.algorithm, name(result.mode), name(result.preference), result.distance, result.free_flow_time, result.estimated_time, result.explored_nodes);
    if (!result.warnings.empty()) {
        text += "Warnings:\n";
        for (const auto& warning : result.warnings) text += "  " + warning + "\n";
    }
    text += "Steps:\n";
    for (std::size_t index = 0; index < result.path.nodes.size(); ++index) {
        text += fmt::format("  {}", graph.nodes()[result.path.nodes[index]].id);
        if (index < result.path.edges.size()) text += fmt::format(" --{}--> ", graph.edges()[result.path.edges[index]].id);
        text += "\n";
        if (detail && index < result.path.edges.size()) {
            const auto& edge = graph.edges()[result.path.edges[index]];
            text += fmt::format("    {:.1f} m, {:.1f} s free-flow, road={}, toll={}\n", edge.distance, edge.free_flow_time, edge.road_type, edge.toll ? "yes" : "no");
        }
    }
    return text;
}

std::string render_alternatives_human(const Graph& graph, const std::vector<RouteResult>& results) {
    if (results.empty() || !results.front().found) return results.empty() ? "No route\n" : render_route_human(graph, results.front(), false);
    std::string text = "Alternatives\n";
    for (std::size_t index = 0; index < results.size(); ++index) {
        text += fmt::format("{}: distance={:.1f} m estimated={:.1f} s edges={}\n", index + 1, results[index].distance, results[index].estimated_time, results[index].path.edges.size());
    }
    return text;
}

std::string inspect_graph(const Graph& graph, Mode mode) {
    std::size_t enabled = 0, bidirectional = 0, compatible = 0, isolated = 0;
    double distance = 0.0;
    std::vector<std::size_t> degree(graph.nodes().size(), 0);
    std::vector<std::vector<NodeIndex>> weak(graph.nodes().size());
    bool has_bbox = false;
    Coordinates minimum{90.0, 180.0};
    Coordinates maximum{-90.0, -180.0};
    for (const auto& edge : graph.edges()) {
        enabled += edge.enabled ? 1U : 0U;
        bidirectional += edge.bidirectional ? 1U : 0U;
        compatible += allows(edge, mode) ? 1U : 0U;
        distance = checked_sum(distance, edge.distance);
        ++degree[edge.source];
        ++degree[edge.destination];
        if (allows(edge, mode)) {
            weak[edge.source].push_back(edge.destination);
            weak[edge.destination].push_back(edge.source);
        }
    }
    for (const auto& node : graph.nodes()) {
        if (!node.coordinates) continue;
        has_bbox = true;
        minimum.latitude = std::min(minimum.latitude, node.coordinates->latitude);
        minimum.longitude = std::min(minimum.longitude, node.coordinates->longitude);
        maximum.latitude = std::max(maximum.latitude, node.coordinates->latitude);
        maximum.longitude = std::max(maximum.longitude, node.coordinates->longitude);
    }
    for (const auto item : degree) isolated += item == 0 ? 1U : 0U;
    std::vector<bool> seen(graph.nodes().size(), false);
    std::size_t components = 0;
    for (NodeIndex start = 0; start < graph.nodes().size(); ++start) {
        if (seen[start]) continue;
        ++components;
        std::vector<NodeIndex> stack{start};
        seen[start] = true;
        while (!stack.empty()) {
            const auto current = stack.back();
            stack.pop_back();
            for (const auto next : weak[current]) {
                if (seen[next]) continue;
                seen[next] = true;
                stack.push_back(next);
            }
        }
    }
    const auto bbox = has_bbox ? fmt::format("{:.6f},{:.6f} to {:.6f},{:.6f}", minimum.latitude, minimum.longitude, maximum.latitude, maximum.longitude) : std::string("unavailable");
    return fmt::format("Nodes: {}\nEdges: {}\nEnabled edges: {}\nBidirectional edges: {}\n{} compatible edges: {}\nTotal distance: {:.1f} m\nBounding box: {}\nIsolated nodes: {}\nWeak components for mode: {}\nAverage degree: {:.2f}\nMaximum degree: {}\n",
        graph.nodes().size(), graph.edges().size(), enabled, bidirectional, name(mode), compatible, distance, bbox,
        isolated, components,
        graph.nodes().empty() ? 0.0 : static_cast<double>(graph.edges().size() * 2) / static_cast<double>(graph.nodes().size()),
        degree.empty() ? 0 : *std::max_element(degree.begin(), degree.end()));
}

std::string algorithms_text() {
    return "dijkstra: nonnegative shortest path with stale priority queue entries and early destination exit\nastar: haversine heuristic for shortest or fastest routes, zeroed when coordinates or admissibility are unsafe\nbidirectional: two-frontier Dijkstra with conservative fallback under asymmetric filters\nyen: loopless K-shortest alternatives over Dijkstra spur searches\n";
}

}
