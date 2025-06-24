#pragma once

#include <optional>
#include <string>
#include <vector>

#include "firnline/lemons.hpp"
#include "firnline/profile.hpp"
#include "firnline/rating.hpp"

namespace firn {

/// What a pit says about stability, put together from every kind of evidence it holds.
struct Assessment {
    /// The overall rating, or nothing when the pit holds neither tests nor touching layers.
    std::optional<Rating> rating;
    /// Each piece of evidence that set or moved the rating, worst first.
    std::vector<std::string> reasons;
    std::optional<Interface> weakest;   ///< the interface with the most lemons
    std::optional<double> lowest_sk38;  ///< the lowest skier stability index from shear frames
    bool propagation = false;           ///< a test showed a fracture able to run
    bool wet_instability = false;       ///< water in an isothermal pack where it can release it
};

/// Puts the evidence together:
///
/// - the worst test rating is the starting point;
/// - a test that fails at the interface with the most lemons, when that interface has five or
///   more, makes a fair result poor, since a failure there is the one that releases slabs;
/// - an SK38 below 1 is poor and below 1.5 at best fair;
/// - without any rated test, five or more lemons rate fair and fewer good, since structure
///   alone cannot show instability, only where to look for it;
/// - in an isothermal pack, water standing above a capillary barrier is poor and a wetting
///   front that has gone deeper than 20 cm is at best fair, since that is how wet slabs and wet
///   loose avalanches start.
///
/// The slope is used for the skier stability index.
Assessment assess(const Profile& profile, double slope_degrees);
/// The result points into the profile, so a temporary profile is refused.
Assessment assess(Profile&&, double) = delete;

}  // namespace firn
