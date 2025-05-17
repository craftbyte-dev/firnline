#pragma once

#include <optional>
#include <string_view>
#include <vector>

#include "firnline/terrain.hpp"

namespace firn {

/// The two parameters of the Perla, Cheng and McClung (1980) model and the flow density used to
/// turn speed into impact pressure.
struct PcmOptions {
    double mu = 0.25;           ///< sliding friction coefficient
    double md = 1000;           ///< mass to drag ratio, m; larger avalanches have larger ratios
    double flow_density = 300;  ///< kg/m3, typical of a dense flowing avalanche
};

/// The avalanche at one point of the path.
struct PcmPoint {
    double distance;   ///< m from the top, horizontal
    double elevation;  ///< m
    double speed;      ///< m/s
    double pressure;   ///< impact pressure on a wide obstacle, Pa: flow density times speed squared
};

struct PcmRun {
    std::vector<PcmPoint> points;         ///< every path point the avalanche reached
    std::optional<double> stop_distance;  ///< m from the top; nothing if it runs off the profile
    std::optional<double> stop_elevation;
    double peak_speed = 0;  ///< m/s
};

/// Runs the centre of mass of an avalanche down the path from rest at the top. On each segment of
/// slope theta and length L the square of the speed tends to g (sin theta - mu cos theta) M/D:
///
///     v^2 = a M/D (1 - exp(-2 L / (M/D))) + v0^2 exp(-2 L / (M/D))
///
/// and where the path bends to a gentler slope the speed entering the next segment is cut by
/// the cosine of the bend. A segment that gives its own mu or M/D uses it in place of the
/// options. Throws std::invalid_argument for a friction that is negative or a mass
/// to drag ratio that is not positive.
PcmRun run_pcm(const Path& path, const PcmOptions& options = {});

/// What an impact pressure does, from the table of McClung and Schaerer's Avalanche Handbook.
std::string_view damage(double pressure_pa);

}  // namespace firn
