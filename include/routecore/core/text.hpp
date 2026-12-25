#pragma once

#include <algorithm>
#include <cctype>
#include <string>
#include <string_view>

namespace routecore {

[[nodiscard]] inline std::string lowercase(std::string_view text) {
    std::string result(text);
    std::transform(result.begin(), result.end(), result.begin(), [](unsigned char value) {
        return static_cast<char>(std::tolower(value));
    });
    return result;
}

}
