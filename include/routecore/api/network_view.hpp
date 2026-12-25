#pragma once

#include <string>

#include <nlohmann/json.hpp>

#include "routecore/graph/graph.hpp"

namespace routecore::api {

[[nodiscard]] std::string edge_name(const Edge& edge);
[[nodiscard]] nlohmann::json network_to_json(const Graph& graph);

}
