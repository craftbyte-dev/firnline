#pragma once

#include <optional>

#include "firnline/profile.hpp"

namespace firn {

/// The pack as a whole, in the figures a forecaster reads first.
struct PitSummary {
    double hs;                 ///< cm
    double swe;                ///< mm of water
    double bulk_density;       ///< kg/m3
    double persistent_cm = 0;  ///< thickness of faceted crystals, depth hoar and surface hoar
    int crusts = 0;            ///< melt freeze and rain crusts, ice layers and knife hard layers
    double weighed_cm = 0;     ///< thickness whose density was weighed rather than estimated
    std::optional<double> mean_celsius;        ///< over the readings' depth, when there are any
    std::optional<double> deepest_persistent;  ///< depth of the top of the deepest one, cm

    /// The share of the pack in persistent grains.
    double persistent_share() const noexcept { return persistent_cm / hs; }
};

/// Sums up a pit.
PitSummary summarise(const Profile& profile);

}  // namespace firn
