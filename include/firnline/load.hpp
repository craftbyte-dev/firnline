#pragma once

#include <vector>

#include "firnline/density.hpp"
#include "firnline/profile.hpp"

namespace firn {

/// Standard gravity, m/s2.
inline constexpr double gravity = 9.81;

/// The weight of the snow above a height in the pit.
///
/// Pit heights are taken as measured normal to the slope, as observation guidelines ask, so a
/// slab of thickness D and density rho presses on the layer below with a normal stress of
/// rho g D cos(slope) and pulls it downhill with a shear stress of rho g D sin(slope).
struct Stress {
    double swe;     ///< snow water equivalent above, kg/m2, which is also mm of water
    double normal;  ///< Pa
    double shear;   ///< Pa
};

/// The stress at a height above the ground on a slope of the given angle in degrees.
///
/// A stretch the observer did not describe is given the density of the layer directly above it,
/// or of the layer below it when the gap is at the surface.
Stress stress_at(const Profile& profile, double height, double slope_degrees);

/// One layer and what it weighs.
struct LayerLoad {
    const Layer* layer;
    LayerDensity density;
    double swe;     ///< the water in the layer itself, mm
    Stress bottom;  ///< the stress at the base of the layer
};

/// Every layer from the surface down with its weight and the stress at its base.
std::vector<LayerLoad> load_table(const Profile& profile, double slope_degrees);
/// The result points into the profile, so a temporary profile is refused.
std::vector<LayerLoad> load_table(Profile&&, double) = delete;

/// The water in the whole snowpack, mm.
double total_swe(const Profile& profile);

/// The mean density of the snowpack, kg/m3.
double bulk_density(const Profile& profile);

}  // namespace firn
