#pragma once

#include <cstddef>
#include <cstdint>

namespace routecore {

struct Limits {
    std::size_t maximum_nodes = 1'000'000;
    std::size_t maximum_edges = 5'000'000;
    std::size_t maximum_alternative_routes = 20;
    std::size_t maximum_import_errors = 50;
    std::uintmax_t maximum_file_bytes = 256ULL * 1024ULL * 1024ULL;
    std::size_t maximum_spur_evaluations = 10'000;
    std::size_t maximum_spur_explored_nodes = 100'000;
};

}
