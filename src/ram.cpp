#include "firnline/ram.hpp"

#include <algorithm>
#include <array>

#include "firnline/load.hpp"

namespace firn {

std::vector<RamLayer> ram_layers(const RamProfile& ram) {
    std::vector<RamLayer> out;
    double w = ram.hammer_kg * gravity;
    double q = ram.tube_kg * gravity;
    double above = 0;
    for (const auto& s : ram.steps) {
        double x = s.depth_cm - above;
        if (x > 0) {
            double r = w + q + (s.drops > 0 ? w * s.fall_cm * s.drops / x : 0.0);
            out.push_back({above, s.depth_cm, r});
        }
        above = std::max(above, s.depth_cm);
    }
    return out;
}

double hardness_from_ram(double newtons) {
    // The bands of Fierz and others (2009), the same ones Hardness::ram_resistance gives.
    constexpr std::array<double, 6> edges{0, 50, 175, 390, 715, 1200};
    if (newtons >= edges.back()) {
        return 6;
    }
    for (std::size_t k = edges.size() - 1; k-- > 0;) {
        if (newtons >= edges[k]) {
            double f = (newtons - edges[k]) / (edges[k + 1] - edges[k]);
            return static_cast<double>(k) + 0.5 + f;
        }
    }
    return 0.5;
}

}  // namespace firn
