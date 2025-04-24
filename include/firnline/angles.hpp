#pragma once

#include <numbers>

namespace firn {

/// Degrees to radians.
constexpr double radians(double degrees) noexcept {
    return degrees * std::numbers::pi / 180.0;
}

/// Radians to degrees.
constexpr double degrees(double radians) noexcept {
    return radians * 180.0 / std::numbers::pi;
}

}  // namespace firn
