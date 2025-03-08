#pragma once

#include <optional>
#include <vector>

#include "firnline/load.hpp"
#include "firnline/profile.hpp"

namespace firn {

/// The line load of a skier, N/m, used by Föhn (1987) for a skier on two skis including the
/// dynamic part of a turn.
inline constexpr double skier_line_load = 780.0;

/// The slope angle the skier stability index is reckoned on, degrees.
inline constexpr double reference_slope = 38.0;

/// The extra slope parallel shear stress a skier adds at a slope normal depth below the snow
/// surface, in Pa. This is the largest value of Föhn's (1987) expression for a line load on an
/// elastic half space, 2 R cos(a) sin(a)^2 sin(a + slope) / (pi D), over the angle a between the
/// surface and the line from the skis to the point. Throws std::invalid_argument for a depth that
/// is not above zero.
double skier_shear(double depth_m, double slope_degrees, double line_load = skier_line_load);

/// The shear strength of an infinitely large area from a 250 cm2 shear frame reading: small
/// frames overstate strength, and the reading is scaled by 0.65 (Sommerfeld, 1980; Föhn, 1987).
double size_corrected_strength(double frame_kpa);

/// The stability indices at one shear frame test.
struct SkierIndex {
    double depth;        ///< cm below the surface
    double strength;     ///< size corrected shear strength, Pa
    double slab_shear;   ///< shear stress of the slab on the reference slope, Pa
    double skier_shear;  ///< extra shear stress from a skier on the reference slope, Pa
    double natural;      ///< strength over slab shear on the pit's own slope; none on level ground
    double sk38;         ///< strength over slab and skier shear on 38 degrees

    std::optional<double> natural_index() const;
};

/// The indices at every shear frame test with a depth. The skier's depth is cut by the ski
/// penetration, since the skis press the load into the slab (Jamieson and Johnston, 1998).
std::vector<SkierIndex> skier_indices(const Profile& profile, double slope_degrees,
                                      double penetration_cm = 0);

}  // namespace firn
