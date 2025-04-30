#include "firnline/runout.hpp"

#include <algorithm>
#include <cmath>

#include "firnline/angles.hpp"

namespace firn {

namespace {

constexpr double beta_slope = 10.0;

}  // namespace

std::optional<double> Runout::past(double beta_distance) const {
    if (!distance) {
        return std::nullopt;
    }
    return *distance - beta_distance;
}

Runout reach(const Path& path, double alpha_degrees, double from) {
    const auto& p = path.points();
    double x0 = path.top().distance;
    double z0 = path.top().elevation;
    double t = std::tan(radians(alpha_degrees));
    auto gap = [&](double x, double z) { return z - (z0 - (x - x0) * t); };
    double xa = std::max(from, x0);
    double fa = gap(xa, path.elevation_at(xa));
    // The line starts on the ground at the top; only a meeting further down is a runout.
    if (fa >= 0 && xa > x0) {
        return {alpha_degrees, xa, path.elevation_at(xa)};
    }
    fa = std::min(fa, 0.0);
    for (const auto& b : p) {
        if (b.distance <= xa) {
            continue;
        }
        double fb = gap(b.distance, b.elevation);
        if (fb >= 0) {
            double x = xa + (-fa) / (fb - fa) * (b.distance - xa);
            return {alpha_degrees, x, path.elevation_at(x)};
        }
        xa = b.distance;
        fa = fb;
    }
    return {alpha_degrees, std::nullopt, std::nullopt};
}

std::optional<AlphaBeta> alpha_beta(const Path& path, const AlphaBetaFit& fit) {
    auto beta_x = path.first_flattening(beta_slope);
    if (!beta_x || *beta_x <= path.top().distance) {
        return std::nullopt;
    }
    AlphaBeta out{};
    out.beta_distance = *beta_x;
    out.beta_elevation = path.elevation_at(*beta_x);
    out.beta = degrees(
        std::atan2(path.top().elevation - out.beta_elevation, *beta_x - path.top().distance));
    out.alpha = fit.a * out.beta + fit.b;
    for (int k : {-2, -1, 0, 1}) {
        out.runouts.push_back(reach(path, out.alpha + k * fit.sd, *beta_x));
    }
    return out;
}

}  // namespace firn
