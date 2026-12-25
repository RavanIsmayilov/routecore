#pragma once

#include <cmath>
#include <limits>

#include "routecore/core/error.hpp"

namespace routecore {

inline constexpr double infinity = std::numeric_limits<double>::infinity();

[[nodiscard]] inline bool nonnegative_finite(double value) noexcept {
    return std::isfinite(value) && value >= 0.0;
}

[[nodiscard]] inline double checked_sum(double left, double right) {
    const double sum = left + right;
    if (!std::isfinite(sum)) throw Error(ExitCode::routing, "Numeric overflow while adding route values");
    return sum;
}

[[nodiscard]] inline double checked_product(double left, double right) {
    const double product = left * right;
    if (!std::isfinite(product)) throw Error(ExitCode::routing, "Numeric overflow while scaling route values");
    return product;
}

}
