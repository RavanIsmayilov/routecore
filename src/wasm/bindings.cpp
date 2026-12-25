#include <memory>
#include <string>
#include <emscripten/bind.h>
#include "routecore/api/routing_service.hpp"
#include "routecore/import/network_import.hpp"

namespace {

class Engine {
public:
    Engine(const std::string& network, const std::string& backdrop)
        : service_(routecore::parse_json_network(nlohmann::json::parse(network), routecore::Limits{}), nlohmann::json::parse(backdrop)) {}

    [[nodiscard]] std::string call(const std::string& operation, const std::string& body) const {
        try {
            return nlohmann::json{{"data", service_.handle(operation, nlohmann::json::parse(body))}}.dump();
        } catch (const std::exception& error) {
            return nlohmann::json{{"error", error.what()}}.dump();
        }
    }

private:
    routecore::api::RoutingService service_;
};

}

EMSCRIPTEN_BINDINGS(routecore) {
    emscripten::class_<Engine>("Engine")
        .constructor<const std::string&, const std::string&>()
        .function("call", &Engine::call);
}
