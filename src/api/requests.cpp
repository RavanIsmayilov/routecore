#include "routecore/api/requests.hpp"
#include <string>

namespace routecore::api {

RouteRequest parse_route_request(const Graph& graph, const nlohmann::json& body) {
    return {
        graph.require_node(body.at("from").get<std::string>()),
        graph.require_node(body.at("to").get<std::string>()),
        parse_mode(body.value("mode", std::string("car")))
    };
}

Scenario parse_scenario(const Graph& graph, const nlohmann::json& body) {
    Scenario scenario(graph);
    for (const auto& edge : body.value("closed", nlohmann::json::array())) {
        scenario.close(graph, edge.get<std::string>());
    }
    for (const auto& item : body.value("traffic", nlohmann::json::array())) {
        scenario.traffic(graph, item.at("edge").get<std::string>(), item.at("multiplier").get<double>());
    }
    return scenario;
}

Preference parse_preference_or(const nlohmann::json& body, Preference fallback) {
    return parse_preference(body.value("preference", std::string(name(fallback))));
}

}
