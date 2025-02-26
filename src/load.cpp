#include "firnline/load.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace firn {

namespace {

constexpr double cm = 0.01;

double radians(double degrees) {
    return degrees * std::numbers::pi / 180.0;
}

/// The water above a height, in kg/m2, filling gaps as stress_at describes.
double water_above(const Profile& p, double height) {
    const auto& layers = p.layers();
    double swe = 0;
    double above = p.height();
    for (std::size_t i = 0; i < layers.size() && above > height; ++i) {
        const Layer& l = layers[i];
        if (l.top < above) {
            // A gap from `above` down to this layer's top.
            const Layer& fill = i > 0 ? layers[i - 1] : l;
            double bottom = std::max(l.top, height);
            swe += density_of(fill).kg_m3 * (above - bottom) * cm;
            above = bottom;
            if (above <= height) {
                break;
            }
        }
        double bottom = std::max(l.bottom, height);
        swe += density_of(l).kg_m3 * (above - bottom) * cm;
        above = bottom;
    }
    if (above > height && !layers.empty()) {
        // A gap between the lowest layer and the ground.
        swe += density_of(layers.back()).kg_m3 * (above - std::max(height, 0.0)) * cm;
    }
    return swe;
}

}  // namespace

Stress stress_at(const Profile& profile, double height, double slope_degrees) {
    double swe = water_above(profile, height);
    double weight = swe * gravity;
    double a = radians(slope_degrees);
    return {swe, weight * std::cos(a), weight * std::sin(a)};
}

std::vector<LayerLoad> load_table(const Profile& profile, double slope_degrees) {
    std::vector<LayerLoad> out;
    for (const auto& l : profile.layers()) {
        auto d = density_of(l);
        out.push_back(
            {&l, d, d.kg_m3 * l.thickness() * cm, stress_at(profile, l.bottom, slope_degrees)});
    }
    return out;
}

double total_swe(const Profile& profile) {
    return water_above(profile, 0);
}

double bulk_density(const Profile& profile) {
    return total_swe(profile) / (profile.height() * cm);
}

}  // namespace firn
