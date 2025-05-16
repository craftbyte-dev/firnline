#pragma once

#include <optional>
#include <vector>

#include "firnline/profile.hpp"

namespace firn {

/// A temperature gradient in degrees Celsius per metre above which dry snow grows facets
/// faster than it rounds (Armstrong, 1985; Colbeck, 1983 put the change near 10 C/m).
inline constexpr double strong_gradient = 10.0;

/// The snow temperature at a height, interpolated between the two nearest readings. Above the
/// highest reading or below the lowest the nearest reading is used. Without readings there is
/// no temperature.
std::optional<double> temperature_at(const Profile& profile, double height);

/// The temperature gradient over a stretch of the pit, in C/m. It is positive when the snow is
/// warmer below, as it is through most of the winter, so its size is what grows facets.
struct Gradient {
    double top;     ///< cm above ground
    double bottom;  ///< cm above ground
    double per_m;   ///< C/m, positive when warmer below
    bool strong() const noexcept { return per_m >= strong_gradient || per_m <= -strong_gradient; }
};

/// The gradients between each pair of neighbouring readings, from the surface down.
std::vector<Gradient> reading_gradients(const Profile& profile);

/// The gradient across each layer that the readings reach, from the surface down. Layers above
/// the highest or below the lowest reading are left out, since nothing measured them.
std::vector<Gradient> layer_gradients(const Profile& profile);

/// The strongest gradient in the top stretch of the pack, where near surface facets grow.
/// The default depth of 30 cm follows Birkeland (1998). Nothing when no readings reach it.
std::optional<Gradient> near_surface_gradient(const Profile& profile, double depth_cm = 30);

/// The latent heat of fusion of ice, J/kg.
inline constexpr double fusion_heat = 334000.0;

/// The energy it would take to warm the whole pack to 0 C.
struct ColdContent {
    double joules_m2;  ///< J per square metre of slope
    /// The meltwater whose refreezing would release as much, mm: once that much water has
    /// soaked in and frozen, the pack is isothermal.
    double melt_mm() const noexcept { return joules_m2 / fusion_heat; }
};

/// The cold content of the pack, from each layer's density and the temperature the readings
/// give at its middle, taking the specific heat of ice for the snow. Nothing without readings.
std::optional<ColdContent> cold_content(const Profile& profile);

}  // namespace firn
