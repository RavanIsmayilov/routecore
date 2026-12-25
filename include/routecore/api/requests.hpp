#pragma once

#include <nlohmann/json.hpp>

#include "routecore/graph/graph.hpp"
#include "routecore/graph/scenario.hpp"
#include "routecore/routing/options.hpp"

namespace routecore::api {

struct RouteRequest {
    NodeIndex source;
    NodeIndex destination;
    Mode mode;
};

[[nodiscard]] RouteRequest parse_route_request(const Graph& graph, const nlohmann::json& body);
[[nodiscard]] Scenario parse_scenario(const Graph& graph, const nlohmann::json& body);
[[nodiscard]] Preference parse_preference_or(const nlohmann::json& body, Preference fallback);

}
