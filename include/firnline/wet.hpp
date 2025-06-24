#pragma once

#include <optional>
#include <vector>

#include "firnline/profile.hpp"

namespace firn {

/// A layer that holds liquid water, and how much.
struct WetLayer {
    const Layer* layer;
    double water_mm;  ///< the volume fraction its wetness class stands for, over its thickness
};

/// An interface where finer grains lie on coarser ones. Water moving down stops at it until the
/// fine layer above is wet through, so wet slabs often release there (Baggi and Schweizer, 2009).
struct CapillaryBarrier {
    double height;        ///< cm above ground
    double depth;         ///< cm below the surface
    const Layer* fine;    ///< the layer above
    const Layer* coarse;  ///< the layer below
    bool wet_above;       ///< water has already reached the fine layer
};

struct WetAnalysis {
    std::vector<WetLayer> wet;
    double water_mm = 0;
    /// How far down from the surface the snow is wet without a break, cm; nothing when the
    /// surface layer is dry.
    std::optional<double> wetting_front;
    std::vector<CapillaryBarrier> barriers;
    /// Every temperature reading within half a degree of freezing, so the whole pack can carry
    /// water. Nothing when no temperatures were taken.
    std::optional<bool> isothermal;
};

/// The grain size ratio at which an interface counts as a capillary barrier.
inline constexpr double barrier_ratio = 2.0;

/// Looks at the liquid water in a pit: which layers are wet, the water they hold, how deep the
/// wetting front has gone and where fine over coarse grains could stop it.
WetAnalysis analyse_wetness(const Profile& profile);
/// The result points into the profile, so a temporary profile is refused.
WetAnalysis analyse_wetness(Profile&&) = delete;

}  // namespace firn
