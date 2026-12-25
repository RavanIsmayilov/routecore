#pragma once

#include "routecore/core/limits.hpp"

namespace CLI {
class App;
}

namespace routecore {

void register_serve_command(CLI::App& app, const Limits& limits);

}
