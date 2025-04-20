#include "firnline/track.hpp"

#include <cmath>

#include "firnline/lemons.hpp"

namespace firn {

namespace {

Sighting sight(const std::vector<Profile>& pits, std::size_t i, const Layer& layer) {
    const Profile& p = pits[i];
    Sighting s{i, &layer, p.depth_of(layer.top), std::nullopt, {}};
    for (const auto& face : interfaces(p)) {
        if (face.below == &layer) {
            s.lemons = face.sum();
        }
    }
    for (const auto& t : p.tests()) {
        if (t.fractured() && t.height && std::abs(*t.height - layer.top) <= 3) {
            s.failures.push_back(&t);
        }
    }
    return s;
}

}  // namespace

std::vector<Track> track_layers(const std::vector<Profile>& pits, double tolerance_cm) {
    std::vector<Track> out;
    if (pits.empty()) {
        return out;
    }
    for (const auto& start : pits[0].layers()) {
        if (!start.form.persistent()) {
            continue;
        }
        Track track;
        track.sightings.push_back(sight(pits, 0, start));
        for (std::size_t i = 1; i < pits.size(); ++i) {
            const Layer& last = *track.sightings.back().layer;
            const Layer* best = nullptr;
            double best_gap = tolerance_cm;
            for (const auto& l : pits[i].layers()) {
                double gap = std::abs(l.middle() - last.middle());
                if (l.form.main() == last.form.main() && gap <= best_gap) {
                    best = &l;
                    best_gap = gap;
                }
            }
            if (best == nullptr) {
                break;
            }
            track.sightings.push_back(sight(pits, i, *best));
        }
        out.push_back(std::move(track));
    }
    return out;
}

}  // namespace firn
