#include "routecore/server/http_server.hpp"
#include <array>
#include <csignal>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <iterator>
#include <httplib.h>
#include "routecore/core/error.hpp"

namespace routecore::server {

namespace {

constexpr std::size_t maximum_body_bytes = 1'048'576;
constexpr std::array operations{"plan", "compare", "nearest"};

httplib::Server* active_server = nullptr;

void stop_active_server(int) {
    if (active_server != nullptr) active_server->stop();
}

int status_for(ExitCode code) {
    switch (code) {
        case ExitCode::arguments: return 400;
        case ExitCode::no_route: return 404;
        case ExitCode::routing: return 422;
        default: return 500;
    }
}

void write_json(httplib::Response& response, int status, const nlohmann::json& document) {
    response.status = status;
    response.set_content(document.dump(), "application/json");
}

void respond(httplib::Response& response, const std::function<nlohmann::json()>& produce) {
    try {
        write_json(response, 200, produce());
    } catch (const Error& error) {
        write_json(response, status_for(error.code()), {{"error", error.what()}});
    } catch (const nlohmann::json::exception&) {
        write_json(response, 400, {{"error", "Request body is not valid"}});
    }
}

void register_api(httplib::Server& server, const api::RoutingService& service) {
    server.Get("/api/health", [](const httplib::Request&, httplib::Response& response) {
        write_json(response, 200, {{"status", "ok"}});
    });
    server.Get("/api/network", [&service](const httplib::Request&, httplib::Response& response) {
        respond(response, [&] { return service.network(); });
    });
    for (const std::string operation : operations) {
        server.Post("/api/" + operation, [&service, operation](const httplib::Request& request, httplib::Response& response) {
            respond(response, [&] { return service.handle(operation, nlohmann::json::parse(request.body)); });
        });
    }
}

void register_web(httplib::Server& server, const std::string& web_root) {
    if (!server.set_mount_point("/", web_root)) throw Error(ExitCode::arguments, "Cannot open web folder: " + web_root);
    const auto index_path = std::filesystem::path(web_root) / "index.html";
    server.Get(R"(/(?!api/|assets/).*)", [index_path](const httplib::Request&, httplib::Response& response) {
        std::ifstream input(index_path, std::ios::binary);
        response.set_content(std::string(std::istreambuf_iterator<char>(input), {}), "text/html");
    });
}

}

void run_http_server(const api::RoutingService& service, const ServerOptions& options) {
    httplib::Server server;
    server.set_payload_max_length(maximum_body_bytes);
    register_api(server, service);
    if (!options.web_root.empty()) register_web(server, options.web_root);

    active_server = &server;
    std::signal(SIGINT, stop_active_server);
    std::signal(SIGTERM, stop_active_server);
    std::cout << "RouteCore is listening on http://" << options.host << ':' << options.port << std::endl;
    const bool listening = server.listen(options.host, options.port);
    active_server = nullptr;
    if (!listening) throw Error(ExitCode::general, "Cannot listen on " + options.host + ":" + std::to_string(options.port));
}

}
