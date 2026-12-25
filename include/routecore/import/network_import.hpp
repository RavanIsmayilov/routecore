#pragma once

#include <string>

#include "routecore/core/limits.hpp"
#include "routecore/core/numeric.hpp"
#include "routecore/graph/types.hpp"

namespace routecore {

[[nodiscard]] NetworkData parse_json_network(const nlohmann::json& document, const Limits& limits);
[[nodiscard]] NetworkData load_json_network(const std::string& path, const Limits& limits);
[[nodiscard]] NetworkData load_csv_network(const std::string& nodes_path, const std::string& edges_path, const Limits& limits);
void validate_network(const NetworkData& data, const Limits& limits);

}
