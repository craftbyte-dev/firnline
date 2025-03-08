#include "firnline/skier.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <numbers>
#include <stdexcept>

namespace firn {

namespace {

constexpr double pi = std::numbers::pi;

double radians(double degrees) {
    return degrees * pi / 180.0;
}

double shape(double a, double slope) {
    double s = std::sin(a);
    return std::cos(a) * s * s * std::sin(a + slope);
}

/// The largest value of the shape over angles from 0 to pi, found on a grid and then refined by
/// golden section search on the bracket around the best grid point.
double largest_shape(double slope) {
    constexpr int steps = 360;
    int best = 0;
    double best_value = -std::numeric_limits<double>::infinity();
    for (int k = 0; k <= steps; ++k) {
        double v = shape(pi * k / steps, slope);
        if (v > best_value) {
            best_value = v;
            best = k;
        }
    }
    double lo = pi * std::max(best - 1, 0) / steps;
    double hi = pi * std::min(best + 1, steps) / steps;
    const double g = (std::sqrt(5.0) - 1) / 2;
    double c = hi - g * (hi - lo);
    double d = lo + g * (hi - lo);
    for (int k = 0; k < 60; ++k) {
        if (shape(c, slope) > shape(d, slope)) {
            hi = d;
        } else {
            lo = c;
        }
        c = hi - g * (hi - lo);
        d = lo + g * (hi - lo);
    }
    return std::max(best_value, shape((lo + hi) / 2, slope));
}

}  // namespace

double skier_shear(double depth_m, double slope_degrees, double line_load) {
    if (!(depth_m > 0)) {
        throw std::invalid_argument("skier_shear needs a depth above zero");
    }
    return 2 * line_load * largest_shape(radians(slope_degrees)) / (pi * depth_m);
}

double size_corrected_strength(double frame_kpa) {
    return 0.65 * frame_kpa;
}

std::optional<double> SkierIndex::natural_index() const {
    if (!std::isfinite(natural)) {
        return std::nullopt;
    }
    return natural;
}

std::vector<SkierIndex> skier_indices(const Profile& profile, double slope_degrees,
                                      double penetration_cm) {
    std::vector<SkierIndex> out;
    for (const auto& t : profile.tests()) {
        if (t.kind != TestKind::shear_frame || !t.height) {
            continue;
        }
        double depth = profile.depth_of(*t.height);
        double strength = size_corrected_strength(*t.strength) * 1000.0;
        Stress reference = stress_at(profile, *t.height, reference_slope);
        Stress own = stress_at(profile, *t.height, slope_degrees);
        // The skis cannot reach below the failure plane; keep a centimetre of slab under them.
        double loaded = std::max(depth - penetration_cm, 1.0) / 100.0;
        double skier = skier_shear(loaded, reference_slope);
        double natural =
            own.shear > 0 ? strength / own.shear : std::numeric_limits<double>::infinity();
        out.push_back({depth, strength, reference.shear, skier, natural,
                       strength / (reference.shear + skier)});
    }
    return out;
}

}  // namespace firn
