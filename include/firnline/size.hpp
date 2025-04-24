#pragma once

#include <string_view>

#include "firnline/profile.hpp"

namespace firn {

/// The destructive size of an avalanche on the Canadian scale from its mass in tonnes. Each size
/// is ten times the typical mass of the one below, from 10 t for size 1 to 100,000 t for size 5
/// (McClung and Schaerer, 2006), so the size is the base ten logarithm of the mass, given to the
/// nearest half and kept from 1 to 5.
double avalanche_size(double tonnes);

/// What an avalanche of a size can do, as the scale describes it.
std::string_view size_description(double size);

/// A slab that would release on a weak layer at a depth.
struct Release {
    double depth;   ///< cm from the surface to the failure plane
    double swe;     ///< kg/m2 of slab above it
    double area;    ///< m2 of slope that releases
    double tonnes;  ///< the slab's mass
    double size;    ///< on the Canadian scale
};

/// The slab above a failure depth over a released area of width by length along the slope. The
/// pit's heights are slope normal, so its water per square metre of slope is the slab's mass per
/// square metre of the released area. Throws std::invalid_argument for a depth outside the pit
/// or an area that is not positive.
Release release(const Profile& profile, double depth_cm, double width_m, double length_m);

}  // namespace firn
