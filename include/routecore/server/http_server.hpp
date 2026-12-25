#pragma once

#include <string>

#include "routecore/api/routing_service.hpp"

namespace routecore::server {

struct ServerOptions {
    std::string host = "127.0.0.1";
    int port = 8080;
    std::string web_root;
};

void run_http_server(const api::RoutingService& service, const ServerOptions& options);

}
