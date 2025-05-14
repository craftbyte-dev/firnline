#include "firnline/wet.hpp"

namespace firn {

WetAnalysis analyse_wetness(const Profile& profile) {
    WetAnalysis a;
    const auto& layers = profile.layers();
    for (const auto& l : layers) {
        if (l.wetness.is_dry()) {
            continue;
        }
        double mm = l.wetness.water_percent() / 100.0 * l.thickness() * 10.0;
        a.wet.push_back({&l, mm});
        a.water_mm += mm;
    }
    if (!layers.empty() && !layers.front().wetness.is_dry() &&
        layers.front().top == profile.height()) {
        double front = layers.front().bottom;
        for (std::size_t i = 1; i < layers.size(); ++i) {
            if (layers[i].wetness.is_dry() || layers[i].top != layers[i - 1].bottom) {
                break;
            }
            front = layers[i].bottom;
        }
        a.wetting_front = profile.depth_of(front);
    }
    for (std::size_t i = 1; i < layers.size(); ++i) {
        const Layer& above = layers[i - 1];
        const Layer& below = layers[i];
        if (below.top != above.bottom || !above.size || !below.size) {
            continue;
        }
        if (below.size->average() >= barrier_ratio * above.size->average()) {
            a.barriers.push_back(
                {below.top, profile.depth_of(below.top), &above, &below, !above.wetness.is_dry()});
        }
    }
    if (!profile.temperatures().empty()) {
        bool all = true;
        for (const auto& t : profile.temperatures()) {
            all = all && t.celsius >= -0.5;
        }
        a.isothermal = all;
    }
    return a;
}

}  // namespace firn
