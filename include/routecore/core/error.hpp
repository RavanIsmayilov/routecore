#pragma once

#include <stdexcept>
#include <string>

namespace routecore {

enum class ExitCode : int {
    success = 0,
    general = 1,
    arguments = 2,
    import = 3,
    routing = 4,
    no_route = 5,
    export_error = 6
};

class Error : public std::runtime_error {
public:
    Error(ExitCode code, const std::string& message) : std::runtime_error(message), code_(code) {}

    [[nodiscard]] ExitCode code() const noexcept { return code_; }

private:
    ExitCode code_;
};

}
