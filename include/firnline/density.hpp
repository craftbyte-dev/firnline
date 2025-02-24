#pragma once

#include <optional>

#include "firnline/layer.hpp"

namespace firn {

/// The density of ice, kg/m3.
inline constexpr double ice_density = 917.0;

/// Where a layer's density came from.
enum class DensitySource {
    measured,  ///< weighed with a density cutter
    hardness,  ///< estimated from hand hardness and grain class
    typical,   ///< no hardness either: a typical value for the grain class
};

struct LayerDensity {
    double kg_m3;
    DensitySource source;
};

/// Estimates dry snow density from grain class and hand hardness with one straight line per
/// class, rho = a + b * index. The lines follow the shape of the fits by Geldsetzer and
/// Jamieson (2000): harder snow is denser, depth hoar is dense even when soft, and new snow is
/// light at any hardness. Individual layers scatter 50 kg/m3 or more around them, so a measured
/// density is always used when there is one. The result is clamped to 30 to 917 kg/m3.
double estimate_density(const GrainForm& form, double hardness_index);

/// The hardness index a layer of the class most often has, used when none was recorded.
double typical_hardness(const GrainForm& form);

/// The layer's measured density, or an estimate saying how it was made.
LayerDensity density_of(const Layer& layer);

/// Porosity, the fraction of a layer that is not ice.
double porosity(double kg_m3);

}  // namespace firn
