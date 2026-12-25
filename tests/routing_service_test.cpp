#include <doctest/doctest.h>
#include "routecore/api/routing_service.hpp"
#include "support.hpp"

using routecore::api::RoutingService;
using nlohmann::json;

namespace {

RoutingService small_service() {
    return RoutingService(example_network("city-grid.json"), nullptr);
}

}

TEST_CASE("plan merges options that share a path") {
    const auto plan = small_service().plan({{"from", "A"}, {"to", "D"}});
    REQUIRE(plan.at("routes").size() == 2);
    CHECK(plan.at("routes")[0].at("kinds") == json{"fastest", "shortest"});
    CHECK(plan.at("routes")[1].at("kinds") == json{"no_tolls"});
}

TEST_CASE("plan keeps the original route when a road closes") {
    const auto plan = small_service().plan({{"from", "A"}, {"to", "D"}, {"closed", {"AD"}}});
    CHECK(plan.at("before").at("edges") == json{"AD"});
    CHECK(plan.at("routes")[0].at("edges") == json{"AB", "BC", "CD"});
}

TEST_CASE("plan explains why no route exists") {
    const auto plan = small_service().plan({{"from", "A"}, {"to", "Z"}});
    CHECK(plan.at("routes").empty());
    CHECK(plan.at("before").is_null());
    CHECK_FALSE(plan.at("no_route_reason").get<std::string>().empty());
}

TEST_CASE("compare reports visited junctions for every algorithm") {
    const RoutingService service(example_network("harbor-city.json"), nullptr);
    const auto comparison = service.compare({{"from", "n82"}, {"to", "n421"}});
    REQUIRE(comparison.at("results").size() == 3);
    for (const auto& result : comparison.at("results")) {
        CHECK(result.at("visited").size() == result.at("explored_nodes").get<std::size_t>());
    }
    CHECK(comparison.at("results")[1].at("explored_nodes") < comparison.at("results")[0].at("explored_nodes"));
}

TEST_CASE("nearest finds the closest junction") {
    CHECK(small_service().nearest({{"lat", 40.1}, {"lon", 49.8001}}).at("id") == "A");
}

TEST_CASE("unknown junctions and operations are rejected") {
    const auto service = small_service();
    CHECK_THROWS_AS((void)service.plan({{"from", "A"}, {"to", "nowhere"}}), routecore::Error);
    CHECK_THROWS_AS((void)service.handle("delete", json::object()), routecore::Error);
}
