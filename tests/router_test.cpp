#include <doctest/doctest.h>
#include "routecore/routing/router.hpp"
#include "support.hpp"

using namespace routecore;

namespace {

RouteResult find(const Graph& graph, const Scenario& scenario, RoutingOptions options) {
    return route(graph, scenario, graph.require_node("n82"), graph.require_node("n421"), options);
}

}

TEST_CASE("every algorithm finds a route of the same cost") {
    const Graph graph(example_network("harbor-city.json"));
    const Scenario scenario(graph);
    for (const auto mode : {Mode::car, Mode::bicycle, Mode::walk}) {
        for (const auto preference : {Preference::shortest_distance, Preference::fastest_time, Preference::balanced}) {
            RoutingOptions options;
            options.mode = mode;
            options.preference = preference;
            const auto dijkstra = find(graph, scenario, options);
            REQUIRE(dijkstra.found);
            for (const auto algorithm : {Algorithm::astar, Algorithm::bidirectional}) {
                options.algorithm = algorithm;
                CHECK(find(graph, scenario, options).path.cost == doctest::Approx(dijkstra.path.cost));
            }
        }
    }
}

TEST_CASE("travel time depends on the mode") {
    const Graph graph(example_network("harbor-city.json"));
    const Scenario scenario(graph);
    RoutingOptions options;
    options.preference = Preference::fastest_time;
    const auto car = find(graph, scenario, options);
    options.mode = Mode::bicycle;
    const auto bicycle = find(graph, scenario, options);
    options.mode = Mode::walk;
    const auto walk = find(graph, scenario, options);
    CHECK(car.estimated_time < bicycle.estimated_time);
    CHECK(bicycle.estimated_time < walk.estimated_time);
}

TEST_CASE("traffic slows cars but not walkers") {
    const Graph graph(example_network("city-grid.json"));
    Scenario scenario(graph);
    scenario.traffic(graph, "BC", 2.0);
    const auto from = graph.require_node("B");
    const auto to = graph.require_node("C");
    CHECK(route(graph, scenario, from, to, {}).estimated_time == doctest::Approx(160.0));
    RoutingOptions walking;
    walking.mode = Mode::walk;
    const auto walk = route(graph, scenario, from, to, walking);
    CHECK(walk.estimated_time == doctest::Approx(walk.free_flow_time));
}

TEST_CASE("bidirectional search respects one-way roads and toll filters") {
    const Graph graph(example_network("city-grid.json"));
    const Scenario scenario(graph);
    RoutingOptions options;
    options.algorithm = Algorithm::bidirectional;
    const auto from = graph.require_node("D");
    const auto to = graph.require_node("A");
    CHECK(route(graph, scenario, from, to, options).distance == doctest::Approx(2108.0));
    CHECK(route(graph, scenario, to, from, options).distance == doctest::Approx(1200.0));
    options.avoid_tolls = true;
    const auto toll_free = route(graph, scenario, to, from, options);
    CHECK(toll_free.distance == doctest::Approx(2108.0));
    CHECK(toll_free.warnings.empty());
}
