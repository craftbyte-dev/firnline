#include "firnline/thermal.hpp"

#include <algorithm>
#include <cmath>

#include "firnline/density.hpp"
#include "firnline/heat.hpp"

namespace firn {

namespace {

Gradient between(double top, double t_top, double bottom, double t_bottom) {
    return {top, bottom, (t_bottom - t_top) / ((top - bottom) / 100.0)};
}

}  // namespace

std::optional<double> temperature_at(const Profile& profile, double height) {
    const auto& t = profile.temperatures();
    if (t.empty()) {
        return std::nullopt;
    }
    // Readings run from the surface down.
    if (height >= t.front().height) {
        return t.front().celsius;
    }
    if (height <= t.back().height) {
        return t.back().celsius;
    }
    for (std::size_t i = 1; i < t.size(); ++i) {
        if (height >= t[i].height) {
            const auto& a = t[i - 1];
            const auto& b = t[i];
            double f = (height - b.height) / (a.height - b.height);
            return b.celsius + f * (a.celsius - b.celsius);
        }
    }
    return t.back().celsius;
}

std::vector<Gradient> reading_gradients(const Profile& profile) {
    std::vector<Gradient> out;
    const auto& t = profile.temperatures();
    for (std::size_t i = 1; i < t.size(); ++i) {
        out.push_back(between(t[i - 1].height, t[i - 1].celsius, t[i].height, t[i].celsius));
    }
    return out;
}

std::vector<Gradient> layer_gradients(const Profile& profile) {
    std::vector<Gradient> out;
    const auto& t = profile.temperatures();
    if (t.size() < 2) {
        return out;
    }
    double highest = t.front().height;
    double lowest = t.back().height;
    for (const auto& l : profile.layers()) {
        double top = std::min(l.top, highest);
        double bottom = std::max(l.bottom, lowest);
        if (top <= bottom) {
            continue;
        }
        out.push_back(
            between(top, *temperature_at(profile, top), bottom, *temperature_at(profile, bottom)));
    }
    return out;
}

std::optional<Gradient> near_surface_gradient(const Profile& profile, double depth_cm) {
    double floor = profile.height() - depth_cm;
    std::optional<Gradient> best;
    for (const auto& g : reading_gradients(profile)) {
        if (g.bottom < floor) {
            continue;
        }
        if (!best || std::abs(g.per_m) > std::abs(best->per_m)) {
            best = g;
        }
    }
    return best;
}

std::optional<ColdContent> cold_content(const Profile& profile) {
    if (profile.temperatures().empty()) {
        return std::nullopt;
    }
    double joules = 0;
    for (const auto& l : profile.layers()) {
        double t = std::min(*temperature_at(profile, l.middle()), 0.0);
        joules += density_of(l).kg_m3 * ice_specific_heat * -t * l.thickness() / 100.0;
    }
    return ColdContent{joules};
}

}  // namespace firn
