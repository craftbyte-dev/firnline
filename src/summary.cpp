#include "firnline/summary.hpp"

#include "firnline/load.hpp"

namespace firn {

namespace {

bool crust(const Layer& l) {
    if (l.form.main() == GrainClass::IF) {
        return true;
    }
    if (l.form.main() == GrainClass::MF && l.form.subclass() == "cr") {
        return true;
    }
    return l.hardness && l.hardness->index() >= 5;
}

}  // namespace

PitSummary summarise(const Profile& profile) {
    PitSummary s{};
    s.hs = profile.height();
    s.swe = total_swe(profile);
    s.bulk_density = bulk_density(profile);
    for (const auto& l : profile.layers()) {
        if (l.form.persistent()) {
            s.persistent_cm += l.thickness();
            s.deepest_persistent = profile.depth_of(l.top);
        }
        s.crusts += crust(l) ? 1 : 0;
        if (l.density) {
            s.weighed_cm += l.thickness();
        }
    }
    const auto& t = profile.temperatures();
    if (t.size() == 1) {
        s.mean_celsius = t.front().celsius;
    } else if (t.size() > 1) {
        // The mean over depth, by the trapezoid rule between readings.
        double sum = 0;
        for (std::size_t i = 1; i < t.size(); ++i) {
            sum += (t[i - 1].celsius + t[i].celsius) / 2 * (t[i - 1].height - t[i].height);
        }
        s.mean_celsius = sum / (t.front().height - t.back().height);
    }
    return s;
}

}  // namespace firn
