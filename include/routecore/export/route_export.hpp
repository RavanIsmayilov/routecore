#pragma once

#include <string>

#include <nlohmann/json.hpp>

#include "routecore/routing/router.hpp"

namespace routecore {

[[nodiscard]] nlohmann::json route_to_json(const Graph& graph, const RouteResult& result);
[[nodiscard]] nlohmann::json route_to_geojson(const Graph& graph, const RouteResult& result);
void export_route_file(const Graph& graph, const RouteResult& result, const std::string& path, const std::string& format);

}
