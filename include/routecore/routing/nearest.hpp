#pragma once

#include "routecore/graph/graph.hpp"

namespace routecore {

[[nodiscard]] NodeIndex nearest_node(const Graph& graph, Coordinates point, Mode mode, double radius);

}
