#include "firnline/check.hpp"

#include <cmath>
#include <format>

#include "firnline/density.hpp"
#include "firnline/ram.hpp"
#include "firnline/thermal.hpp"

namespace firn {

namespace {

std::string range(const Layer& l) {
    return std::format("{:g} to {:g} cm", l.top, l.bottom);
}

}  // namespace

std::vector<Finding> check_profile(const Profile& profile) {
    std::vector<Finding> out;
    for (const auto& t : profile.temperatures()) {
        if (t.celsius > 0) {
            out.push_back({t.height, std::format("a snow temperature of {:g} C at {:g} cm is above "
                                                 "freezing",
                                                 t.celsius, t.height)});
        }
    }
    const auto& readings = profile.temperatures();
    for (std::size_t i = 1; i < readings.size(); ++i) {
        const auto& a = readings[i - 1];
        const auto& b = readings[i];
        double per_m = std::abs(a.celsius - b.celsius) / ((a.height - b.height) / 100.0);
        // Below the top 10 cm the pack cannot hold such a gradient; a reading is likely wrong.
        if (profile.depth_of(a.height) >= 10 && per_m > 100) {
            out.push_back({b.height, std::format("snow temperatures change by {:.0f} C/m between "
                                                 "{:g} and {:g} cm, more than snow below the "
                                                 "surface can hold",
                                                 per_m, a.height, b.height)});
        }
    }
    for (const auto& l : profile.layers()) {
        if (!l.wetness.is_dry() && l.wetness.index() >= 2) {
            auto t = temperature_at(profile, l.middle());
            if (t && *t < -0.5) {
                out.push_back(
                    {l.middle(), std::format("the {} layer from {} is {} but {:.1f} C; "
                                             "liquid water freezes below 0 C",
                                             l.grain_code(), range(l), l.wetness.code(), *t)});
            }
        }
        if (l.density && l.hardness) {
            double guess = estimate_density(l.form, l.hardness->index());
            if (std::abs(*l.density - guess) > 150) {
                out.push_back(
                    {l.middle(),
                     std::format("the {} layer from {} weighs {:g} kg/m3, far "
                                 "from the {:.0f} its hardness {} suggests",
                                 l.grain_code(), range(l), *l.density, guess, l.hardness->code())});
            }
        }
        if (l.size && l.size->largest > 10 && l.form.main() != GrainClass::SH &&
            l.form.main() != GrainClass::DH) {
            out.push_back({l.middle(), std::format("{:g} mm grains in the {} layer from {} are "
                                                   "unusually large",
                                                   l.size->largest, l.grain_code(), range(l))});
        }
        if (l.hardness && l.hardness->index() >= 6 && l.form.main() != GrainClass::IF &&
            l.form.main() != GrainClass::MF) {
            out.push_back({l.middle(), std::format("the {} layer from {} is as hard as ice but "
                                                   "is not an ice or melt form",
                                                   l.grain_code(), range(l))});
        }
    }
    for (const auto& t : profile.tests()) {
        if (t.kind == TestKind::propagation_saw && t.column_cm && *t.column_cm < 100) {
            out.push_back({t.height, std::format("the {} column is shorter than the 100 cm a "
                                                 "propagation saw test needs",
                                                 t.code())});
        } else if (t.kind == TestKind::propagation_saw && t.column_cm && t.height &&
                   *t.column_cm < profile.depth_of(*t.height)) {
            out.push_back({t.height, std::format("the {} column is shorter than the {:g} cm the "
                                                 "failure lies deep; it should be at least as long",
                                                 t.code(), profile.depth_of(*t.height))});
        }
        if (t.fractured() && !t.height) {
            out.push_back({std::nullopt,
                           std::format("the {} result has no depth for its failure", t.code())});
        } else if (t.height && profile.layer_at(*t.height) == nullptr) {
            out.push_back({t.height, std::format("the {} failure at {:g} cm lies where no layer "
                                                 "was described",
                                                 t.code(), *t.height)});
        }
    }
    if (profile.ram()) {
        for (const auto& r : ram_layers(*profile.ram())) {
            double middle = profile.height() - (r.top_depth + r.bottom_depth) / 2;
            const Layer* l = profile.layer_at(middle);
            if (l == nullptr || !l->hardness) {
                continue;
            }
            double ram = hardness_from_ram(r.resistance);
            if (std::abs(ram - l->hardness->index()) > 1.5) {
                out.push_back(
                    {middle, std::format("the ram reads {:.0f} N from {:g} to {:g} cm deep, "
                                         "nearer {} than the {} recorded for the {} layer",
                                         r.resistance, r.top_depth, r.bottom_depth,
                                         Hardness::nearest(ram).code(), l->hardness->code(),
                                         l->grain_code())});
            }
        }
    }
    for (const auto& g : profile.gaps()) {
        out.push_back({g.top, std::format("no layer describes {:g} to {:g} cm", g.top, g.bottom)});
    }
    return out;
}

}  // namespace firn
