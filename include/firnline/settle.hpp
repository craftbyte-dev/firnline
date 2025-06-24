#pragma once

#include <optional>
#include <vector>

#include "firnline/profile.hpp"

namespace firn {

/// The compactive viscosity of snow, N s/m2, from Anderson (1976) as used in SNTHERM:
/// eta = 3.6e6 exp(0.08 (273.15 - T) + 0.021 rho). Colder and denser snow is stiffer.
double viscosity(double kg_m3, double celsius);

/// The strain rate of destructive metamorphism, 1/s, which collapses new snow as its branches
/// sublimate: 2.777e-6 exp(-0.04 (273.15 - T)) exp(-0.046 max(0, rho - 150)), doubled in wet
/// snow. It fades once the snow is denser than 150 kg/m3.
double metamorphism_rate(double kg_m3, double celsius, bool wet);

struct SettleOptions {
    double hours = 24;
    double step_s = 900;
    /// One snow temperature for the whole run. Without it each layer takes the temperature the
    /// readings give at its middle, or -5 C when there are none.
    std::optional<double> celsius;
};

/// A layer once the run is over.
struct SettledLayer {
    const Layer* layer;
    double top;            ///< cm above ground after settling
    double bottom;         ///< cm above ground after settling
    double density;        ///< kg/m3 after settling
    double start_density;  ///< kg/m3 at the start, measured or estimated
};

struct Settlement {
    std::vector<SettledLayer> layers;  ///< from the surface down
    double start_height;
    double height;

    /// How far the surface fell, cm.
    double drop() const noexcept { return start_height - height; }
};

/// Settles each layer under the weight of the snow above it. The mass of every layer is kept, so
/// its density rises as it thins. Stretches no layer describes keep their thickness. Throws
/// std::invalid_argument for a run that is not positive.
Settlement settle(const Profile& profile, const SettleOptions& options = {});
/// The result points into the profile, so a temporary profile is refused.
Settlement settle(Profile&&, const SettleOptions& = {}) = delete;

}  // namespace firn
