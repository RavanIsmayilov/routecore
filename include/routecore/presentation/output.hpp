#pragma once

#include <string>
#include <vector>

#include "routecore/export/route_export.hpp"
#include "routecore/routing/router.hpp"

namespace routecore {

[[nodiscard]] std::string render_route_human(const Graph& graph, const RouteResult& result, bool detail);
[[nodiscard]] std::string render_alternatives_human(const Graph& graph, const std::vector<RouteResult>& results);
[[nodiscard]] std::string inspect_graph(const Graph& graph, Mode mode);
[[nodiscard]] std::string algorithms_text();

}
