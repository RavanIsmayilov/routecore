#pragma once

#include <string_view>

#include <nlohmann/json.hpp>

#include "routecore/graph/graph.hpp"

namespace routecore::api {

class RoutingService {
public:
    RoutingService(NetworkData data, nlohmann::json backdrop);

    [[nodiscard]] nlohmann::json network() const;
    [[nodiscard]] nlohmann::json plan(const nlohmann::json& body) const;
    [[nodiscard]] nlohmann::json compare(const nlohmann::json& body) const;
    [[nodiscard]] nlohmann::json nearest(const nlohmann::json& body) const;
    [[nodiscard]] nlohmann::json handle(std::string_view operation, const nlohmann::json& body) const;

private:
    Graph graph_;
    nlohmann::json backdrop_;
};

}
