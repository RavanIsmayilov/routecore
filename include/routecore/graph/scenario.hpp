#pragma once

#include <string>
#include <string_view>
#include <vector>

#include "routecore/core/limits.hpp"
#include "routecore/graph/graph.hpp"

namespace routecore {

struct EdgeState {
    bool enabled = true;
    double traffic_multiplier = 1.0;
};

class Scenario {
public:
    explicit Scenario(const Graph& graph);

    void close(const Graph& graph, std::string_view edge_id);
    void reopen(const Graph& graph, std::string_view edge_id);
    void traffic(const Graph& graph, std::string_view edge_id, double multiplier);
    void reset();
    void load_json_file(const Graph& graph, const std::string& path, const Limits& limits);

    [[nodiscard]] const EdgeState& state(EdgeIndex edge) const;
    [[nodiscard]] std::vector<std::string> effects(const Graph& graph) const;

private:
    std::vector<EdgeState> states_;
    std::vector<EdgeState> base_;
};

}
