#pragma once

#include <cstddef>
#include <cstdint>
#include <set>
#include <string>
#include <string_view>

#include "routecore/core/error.hpp"
#include "routecore/core/text.hpp"
#include "routecore/routing/mode.hpp"

namespace routecore {

enum class Preference : std::uint8_t { shortest_distance, fastest_time, avoid_tolls, balanced };

enum class Algorithm : std::uint8_t { dijkstra, astar, bidirectional };

[[nodiscard]] constexpr std::string_view name(Preference preference) noexcept {
    switch (preference) {
        case Preference::fastest_time: return "fastest";
        case Preference::avoid_tolls: return "avoid-tolls";
        case Preference::balanced: return "balanced";
        case Preference::shortest_distance: break;
    }
    return "shortest";
}

[[nodiscard]] constexpr std::string_view name(Algorithm algorithm) noexcept {
    switch (algorithm) {
        case Algorithm::astar: return "astar";
        case Algorithm::bidirectional: return "bidirectional";
        case Algorithm::dijkstra: break;
    }
    return "dijkstra";
}

[[nodiscard]] inline Preference parse_preference(std::string_view text) {
    const auto value = lowercase(text);
    for (const auto preference : {Preference::shortest_distance, Preference::fastest_time, Preference::avoid_tolls, Preference::balanced}) {
        if (value == name(preference)) return preference;
    }
    throw Error(ExitCode::arguments, "Unknown preference: " + std::string(text));
}

[[nodiscard]] inline Algorithm parse_algorithm(std::string_view text) {
    const auto value = lowercase(text);
    for (const auto algorithm : {Algorithm::dijkstra, Algorithm::astar, Algorithm::bidirectional}) {
        if (value == name(algorithm)) return algorithm;
    }
    throw Error(ExitCode::arguments, "Unknown algorithm: " + std::string(text));
}

struct RoutingOptions {
    Mode mode = Mode::car;
    Preference preference = Preference::shortest_distance;
    Algorithm algorithm = Algorithm::dijkstra;
    bool avoid_tolls = false;
    bool record_visited = false;
    std::set<std::string> avoided_road_types;
    std::size_t maximum_explored_nodes = 2'000'000;
    std::size_t maximum_spur_explored_nodes = 100'000;
    std::size_t maximum_spur_evaluations = 10'000;
    double maximum_speed_mps = 0.0;
    std::size_t maximum_alternatives = 3;
    double maximum_route_cost_ratio = 2.0;
    double maximum_overlap_ratio = 0.85;
};

}
