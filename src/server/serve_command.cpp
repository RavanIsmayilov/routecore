#include "routecore/server/serve_command.hpp"
#include <fstream>
#include <memory>
#include <string>
#include <CLI/CLI.hpp>
#include "routecore/import/network_import.hpp"
#include "routecore/server/http_server.hpp"

namespace routecore {

namespace {

struct ServeOptions {
    std::string graph_path;
    std::string backdrop_path;
    server::ServerOptions server;
};

nlohmann::json load_backdrop(const std::string& path) {
    if (path.empty()) return nullptr;
    std::ifstream input(path);
    if (!input) throw Error(ExitCode::arguments, "Cannot open backdrop file: " + path);
    return nlohmann::json::parse(input);
}

}

void register_serve_command(CLI::App& app, const Limits& limits) {
    auto options = std::make_shared<ServeOptions>();
    auto* command = app.add_subcommand("serve", "Serve the HTTP API and web console");
    command->add_option("--graph", options->graph_path, "JSON network file")->required();
    command->add_option("--backdrop", options->backdrop_path, "GeoJSON drawn under the roads");
    command->add_option("--host", options->server.host, "Address to listen on");
    command->add_option("--port", options->server.port, "Port to listen on");
    command->add_option("--web", options->server.web_root, "Folder with the built web console");
    command->callback([options, &limits] {
        const api::RoutingService service(load_json_network(options->graph_path, limits), load_backdrop(options->backdrop_path));
        server::run_http_server(service, options->server);
    });
}

}
