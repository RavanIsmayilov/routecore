#pragma once

#include <cstdint>
#include <string>
#include <string_view>

#include "routecore/core/error.hpp"
#include "routecore/core/text.hpp"

namespace routecore {

enum class Mode : std::uint8_t {
    car = 1U << 0U,
    bicycle = 1U << 1U,
    walk = 1U << 2U
};

[[nodiscard]] constexpr std::string_view name(Mode mode) noexcept {
    switch (mode) {
        case Mode::bicycle: return "bicycle";
        case Mode::walk: return "walk";
        case Mode::car: break;
    }
    return "car";
}

[[nodiscard]] constexpr double cruising_speed_mps(Mode mode) noexcept {
    switch (mode) {
        case Mode::bicycle: return 4.4;
        case Mode::walk: return 1.35;
        case Mode::car: break;
    }
    return 0.0;
}

[[nodiscard]] inline Mode parse_mode(std::string_view text) {
    const auto value = lowercase(text);
    for (const auto mode : {Mode::car, Mode::bicycle, Mode::walk}) {
        if (value == name(mode)) return mode;
    }
    throw Error(ExitCode::arguments, "Unknown mode: " + std::string(text));
}

}
