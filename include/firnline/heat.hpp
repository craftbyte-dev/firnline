#pragma once

#include <optional>
#include <vector>

#include "firnline/profile.hpp"

namespace firn {

/// The specific heat of ice near -5 C, J/(kg K). The air in the pores adds almost nothing.
inline constexpr double ice_specific_heat = 2090.0;

/// Effective thermal conductivity of snow in W/(m K) from its density in kg/m3, by the
/// regression of Sturm and others (1997) on 488 measurements: 0.023 + 0.234 rho below
/// 0.156 g/cm3 and 0.138 - 1.01 rho + 3.233 rho^2 above it.
double conductivity(double kg_m3);

/// What the snow surface does during a run: a mean temperature with an optional daily swing
/// that is coldest at dawn (06:00) and warmest twelve hours later.
struct SurfaceForcing {
    double mean_c = -10;     ///< mean surface temperature, C
    double swing_c = 0;      ///< half the difference between the warmest and coldest hour, C
    double start_hour = 12;  ///< the clock hour the run starts at

    /// The surface temperature a number of seconds into the run, never above 0 C.
    double at(double seconds) const;
};

struct HeatOptions {
    double hours = 24;
    double step_s = 600;  ///< time step
    double cell_cm = 1;   ///< grid spacing
    double span_cm = 10;  ///< the stretch gradients are measured over, as an observer would
    /// The ground temperature. Without one, a reading at the ground is used, else 0 C: the
    /// ground under a seasonal snowpack sits close to freezing.
    std::optional<double> ground_c;
};

/// The temperatures at the start and end of a run, on a grid from the ground up.
struct HeatRun {
    std::vector<double> heights;             ///< cm above ground, from 0 to the surface
    std::vector<double> start;               ///< C at each height when the run begins
    std::vector<double> end;                 ///< C at each height when it ends
    std::vector<double> strongest_gradient;  ///< the largest |dT/dz| over the span, C/m
    std::vector<double> capacity;            ///< heat capacity at each grid point, J/(m3 K)
    double hours = 0;

    /// The energy to warm the pack to 0 C at the start and at the end of the run, J/m2.
    double start_cold_content() const { return cold_content(start); }
    double end_cold_content() const { return cold_content(end); }

    /// The temperature at a height at the end of the run, interpolated on the grid.
    double end_at(double height) const;

    /// The grid point closest to a height.
    std::size_t nearest(double height) const;

  private:
    double cold_content(const std::vector<double>& t) const;
};

/// Runs heat conduction through the pit with a Crank-Nicolson scheme: each cell takes the density
/// of its layer and the conductivity that density gives, the ground is held at a fixed
/// temperature and the surface follows the forcing from the first step on. The pit's temperature
/// readings set where the run begins; without them the run begins on a straight line from the
/// forcing's mean at the surface to the ground temperature. Snow cannot warm above 0 C, so any
/// excess is taken as melt and dropped. Throws std::invalid_argument for options that cannot run.
HeatRun run_heat(const Profile& profile, const SurfaceForcing& surface,
                 const HeatOptions& options = {});

}  // namespace firn
