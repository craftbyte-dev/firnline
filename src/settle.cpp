#include "firnline/settle.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

#include "firnline/density.hpp"
#include "firnline/load.hpp"
#include "firnline/thermal.hpp"

namespace firn {

// Both rates are written for the temperature below melting, 273.15 K - T, which is -celsius.
double viscosity(double kg_m3, double celsius) {
    double below_melt = std::max(0.0, -celsius);
    return 3.6e6 * std::exp(0.08 * below_melt + 0.021 * kg_m3);
}

double metamorphism_rate(double kg_m3, double celsius, bool wet) {
    double below_melt = std::max(0.0, -celsius);
    double rate =
        2.777e-6 * std::exp(-0.04 * below_melt) * std::exp(-0.046 * std::max(0.0, kg_m3 - 150.0));
    return wet ? 2 * rate : rate;
}

Settlement settle(const Profile& profile, const SettleOptions& options) {
    if (!(options.hours > 0) || !(options.step_s > 0)) {
        throw std::invalid_argument("a settlement run needs positive hours and step");
    }
    const auto& layers = profile.layers();
    std::size_t n = layers.size();
    std::vector<double> thickness(n);
    std::vector<double> mass(n);  // kg/m2
    std::vector<double> celsius(n);
    Settlement out{{}, profile.height(), profile.height()};
    for (std::size_t i = 0; i < n; ++i) {
        thickness[i] = layers[i].thickness() / 100.0;
        double rho = density_of(layers[i]).kg_m3;
        mass[i] = rho * thickness[i];
        celsius[i] = std::min(
            options.celsius.value_or(temperature_at(profile, layers[i].middle()).value_or(-5)),
            0.0);
        out.layers.push_back({&layers[i], 0, 0, rho, rho});
    }
    // Gaps keep their thickness and add the weight of the layer above them, as the load does.
    double gap_above = profile.height() - layers.front().top;
    std::vector<double> gap_below(n);
    for (std::size_t i = 0; i < n; ++i) {
        gap_below[i] = layers[i].bottom - (i + 1 < n ? layers[i + 1].top : 0.0);
    }

    auto steps = static_cast<long>(std::ceil(options.hours * 3600.0 / options.step_s));
    double dt = options.hours * 3600.0 / static_cast<double>(steps);
    for (long s = 0; s < steps; ++s) {
        double above = gap_above / 100.0 * (mass[0] / thickness[0]);
        for (std::size_t i = 0; i < n; ++i) {
            double rho = std::min(mass[i] / thickness[i], ice_density);
            double sigma = (above + mass[i] / 2) * gravity;
            double rate = sigma / viscosity(rho, celsius[i]) +
                          metamorphism_rate(rho, celsius[i], !layers[i].wetness.is_dry());
            thickness[i] = std::max(thickness[i] * std::exp(-rate * dt), mass[i] / ice_density);
            above += mass[i] + gap_below[i] / 100.0 * rho;
        }
    }

    double bottom = 0;
    for (std::size_t i = n; i-- > 0;) {
        bottom += gap_below[i];
        auto& l = out.layers[i];
        l.bottom = bottom;
        l.top = bottom + thickness[i] * 100.0;
        l.density = mass[i] / thickness[i];
        bottom = l.top;
    }
    out.height = bottom + gap_above;
    return out;
}

}  // namespace firn
