#pragma once

#include <nlohmann/json.hpp>

#include "routecore/routing/router.hpp"

namespace routecore::api {

[[nodiscard]] nlohmann::json route_with_segments(const Graph& graph, const Scenario& scenario, const RouteResult& result);
[[nodiscard]] nlohmann::json visited_to_json(const Graph& graph, const RouteResult& result);

}
