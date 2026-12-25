#include "routecore/api/routing_service.hpp"
#include <algorithm>
#include <array>
#include <string>
#include <utility>
#include <vector>
#include "routecore/api/network_view.hpp"
#include "routecore/api/requests.hpp"
#include "routecore/api/route_view.hpp"
#include "routecore/routing/nearest.hpp"
#include "routecore/routing/router.hpp"

namespace routecore::api {

namespace {

struct RouteKind {
    std::string_view label;
    Preference preference;
    bool avoid_tolls;
};

constexpr std::array route_kinds{
    RouteKind{"fastest", Preference::fastest_time, false},
    RouteKind{"no_tolls", Preference::fastest_time, true},
    RouteKind{"shortest", Preference::shortest_distance, false}
};

constexpr std::array compared_algorithms{Algorithm::dijkstra, Algorithm::astar, Algorithm::bidirectional};

constexpr double default_nearest_radius = 1'000.0;

struct PlannedRoute {
    RouteResult result;
    std::vector<std::string_view> kinds;
};

RoutingOptions options_for(const RouteKind& kind, Mode mode) {
    RoutingOptions options;
    options.mode = mode;
    options.preference = kind.preference;
    options.avoid_tolls = kind.avoid_tolls;
    return options;
}

void merge(std::vector<PlannedRoute>& planned, RouteResult result, std::string_view kind) {
    const auto same_path = std::find_if(planned.begin(), planned.end(), [&](const PlannedRoute& item) {
        return item.result.path.edges == result.path.edges;
    });
    if (same_path == planned.end()) planned.push_back({std::move(result), {kind}});
    else same_path->kinds.push_back(kind);
}

}

RoutingService::RoutingService(NetworkData data, nlohmann::json backdrop) : graph_(std::move(data)), backdrop_(std::move(backdrop)) {}

nlohmann::json RoutingService::network() const {
    auto document = network_to_json(graph_);
    document["backdrop"] = backdrop_;
    return document;
}

nlohmann::json RoutingService::plan(const nlohmann::json& body) const {
    const auto request = parse_route_request(graph_, body);
    const auto scenario = parse_scenario(graph_, body);
    const Scenario original(graph_);
    const auto before = route(graph_, original, request.source, request.destination, options_for(route_kinds.front(), request.mode));

    std::vector<PlannedRoute> planned;
    std::string reason;
    for (const auto& kind : route_kinds) {
        auto result = route(graph_, scenario, request.source, request.destination, options_for(kind, request.mode));
        if (result.found) merge(planned, std::move(result), kind.label);
        else if (reason.empty()) reason = result.no_route_reason;
    }

    auto routes = nlohmann::json::array();
    for (const auto& item : planned) {
        auto document = route_with_segments(graph_, scenario, item.result);
        document["kinds"] = item.kinds;
        routes.push_back(std::move(document));
    }
    return {
        {"before", before.found ? route_with_segments(graph_, original, before) : nlohmann::json(nullptr)},
        {"routes", std::move(routes)},
        {"no_route_reason", planned.empty() ? reason : std::string()}
    };
}

nlohmann::json RoutingService::compare(const nlohmann::json& body) const {
    const auto request = parse_route_request(graph_, body);
    const auto scenario = parse_scenario(graph_, body);
    RoutingOptions options;
    options.mode = request.mode;
    options.preference = parse_preference_or(body, Preference::shortest_distance);
    options.record_visited = true;

    auto results = nlohmann::json::array();
    for (const auto algorithm : compared_algorithms) {
        options.algorithm = algorithm;
        const auto result = route(graph_, scenario, request.source, request.destination, options);
        auto document = route_with_segments(graph_, scenario, result);
        document["visited"] = visited_to_json(graph_, result);
        results.push_back(std::move(document));
    }
    return {{"results", std::move(results)}, {"node_count", graph_.nodes().size()}};
}

nlohmann::json RoutingService::nearest(const nlohmann::json& body) const {
    const Coordinates point{body.at("lat").get<double>(), body.at("lon").get<double>()};
    const auto mode = parse_mode(body.value("mode", std::string("car")));
    const auto index = nearest_node(graph_, point, mode, body.value("radius", default_nearest_radius));
    return {{"id", graph_.nodes()[index].id}};
}

nlohmann::json RoutingService::handle(std::string_view operation, const nlohmann::json& body) const {
    if (operation == "network") return network();
    if (operation == "plan") return plan(body);
    if (operation == "compare") return compare(body);
    if (operation == "nearest") return nearest(body);
    throw Error(ExitCode::arguments, "Unknown operation: " + std::string(operation));
}

}
