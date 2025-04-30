#pragma once

#include <optional>
#include <string>
#include <vector>

#include "firnline/terrain.hpp"

namespace firn {

/// A regression of the alpha angle on the beta angle, alpha = a beta + b, with the standard
/// deviation of the residuals. Alpha is the angle from the top of the starting zone to the
/// farthest runout; beta the angle from the top to where the path first flattens to 10 degrees.
struct AlphaBetaFit {
    double a = 0.96;
    double b = -1.4;
    double sd = 2.3;
    std::string name = "Norway (Lied and Bakkehoi, 1980)";
};

/// Where a line at a given angle below the horizontal from the top of the path meets the ground.
struct Runout {
    double alpha;                     ///< degrees
    std::optional<double> distance;   ///< m from the top; nothing when past the end of the profile
    std::optional<double> elevation;  ///< m

    /// The horizontal reach past the beta point, m.
    std::optional<double> past(double beta_distance) const;
};

/// The distance from the top at which a line at alpha degrees from the top first meets the
/// ground again, searched from a given distance on. Searched from the top itself, a path that
/// starts gentler than alpha runs out where it starts.
Runout reach(const Path& path, double alpha_degrees, double from = 0);

struct AlphaBeta {
    double beta_distance;   ///< m from the top
    double beta_elevation;  ///< m
    double beta;            ///< degrees
    double alpha;           ///< degrees, from the fit
    /// The runout at alpha minus two and one standard deviations, at alpha, and at alpha plus
    /// one standard deviation, longest first.
    std::vector<Runout> runouts;
};

/// The alpha-beta estimate for a path, or nothing when the path never flattens to 10 degrees,
/// since then it has no beta point and the model does not apply.
std::optional<AlphaBeta> alpha_beta(const Path& path, const AlphaBetaFit& fit = {});

}  // namespace firn
