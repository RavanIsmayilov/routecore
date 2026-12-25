#pragma once

#include <vector>

#include "routecore/graph/types.hpp"

namespace routecore {

struct Path {
    std::vector<NodeIndex> nodes;
    std::vector<EdgeIndex> edges;
    double cost = 0.0;
};

}
