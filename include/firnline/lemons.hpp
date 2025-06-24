#pragma once

#include <optional>
#include <string_view>
#include <vector>

#include "firnline/profile.hpp"

namespace firn {

/// The six structural properties of the threshold sum approach (Schweizer and Jamieson, 2007),
/// often called lemons or yellow flags. An interface that has five or six of them is where
/// skier triggered slabs most often failed.
enum class Lemon {
    grain_size,             ///< the weak layer's grains are large
    grain_size_difference,  ///< grain sizes change sharply across the interface
    hardness,               ///< the weak layer is soft
    hardness_difference,    ///< hardness changes sharply across the interface
    persistent,             ///< the weak layer has persistent grains
    depth,                  ///< the interface lies deep enough to be loaded by a skier
};

inline constexpr int lemon_count = 6;

std::string_view lemon_name(Lemon l);

/// The critical values. The defaults are those of Schweizer and Jamieson (2007).
struct LemonThresholds {
    double grain_size = 1.25;             ///< mm, at or above
    double grain_size_difference = 0.75;  ///< mm, at or above
    double hardness = 1.3;                ///< hand hardness index, at or below
    double hardness_difference = 1.7;     ///< hand hardness steps, at or above
    double shallowest = 18;               ///< cm below the surface
    double deepest = 94;                  ///< cm below the surface
};

/// One interface between two neighbouring layers and the lemons it has.
struct Interface {
    double height;  ///< the interface, cm above ground
    double depth;   ///< the interface, cm below the surface
    const Layer* above;
    const Layer* below;
    const Layer* weak;  ///< the softer of the two, which the sum describes
    bool flags[lemon_count] = {};
    bool known[lemon_count] = {};

    bool has(Lemon l) const noexcept { return flags[static_cast<int>(l)]; }

    /// How many lemons the interface has.
    int sum() const noexcept;

    /// How many of the six could be judged from what was recorded.
    int judged() const noexcept;

    /// Five or more lemons.
    bool critical() const noexcept { return sum() >= 5; }
};

/// Every interface between touching layers, from the surface down. Layers separated by a gap
/// share no interface, since nothing says what lies between them.
std::vector<Interface> interfaces(const Profile& profile, const LemonThresholds& limits = {});
/// The result points into the profile, so a temporary profile is refused.
std::vector<Interface> interfaces(Profile&&, const LemonThresholds& = {}) = delete;

/// The interface with the most lemons, the shallower one on a tie, or nothing for a pit of one
/// layer.
std::optional<Interface> worst_interface(const Profile& profile,
                                         const LemonThresholds& limits = {});
std::optional<Interface> worst_interface(Profile&&, const LemonThresholds& = {}) = delete;

}  // namespace firn
