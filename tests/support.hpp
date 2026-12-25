#pragma once

#include <string>

#include "routecore/import/network_import.hpp"

inline routecore::NetworkData example_network(const std::string& name) {
    return routecore::load_json_network(std::string(ROUTECORE_EXAMPLES) + "/networks/" + name, routecore::Limits{});
}
