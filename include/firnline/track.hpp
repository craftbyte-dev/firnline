#pragma once

#include <optional>
#include <vector>

#include "firnline/profile.hpp"

namespace firn {

/// A weak layer as found in one pit of a series.
struct Sighting {
    std::size_t pit;  ///< which pit of the series
    const Layer* layer;
    double depth;                                ///< cm from the surface to the layer's top
    std::optional<int> lemons;                   ///< at the interface on top of it, if it touches
    std::vector<const StabilityTest*> failures;  ///< tests that failed within 3 cm of its top
};

/// One persistent weak layer followed from pit to pit.
struct Track {
    std::vector<Sighting> sightings;

    /// Whether it was found in every pit from the first to the last.
    bool complete(std::size_t pits) const noexcept { return sightings.size() == pits; }
};

/// Follows each layer of persistent grains in the first pit through the others, which should be
/// dug on the same slope and given in the order they were dug. In each later pit the layer is
/// the one of the same grain class whose middle lies nearest the last sighting, within the
/// tolerance; heights above the ground change slowly as the pack settles, while depths grow with
/// every storm. A track ends at the first pit where the layer cannot be found.
std::vector<Track> track_layers(const std::vector<Profile>& pits, double tolerance_cm = 15);
/// The tracks point into the pits, so a temporary series is refused.
std::vector<Track> track_layers(std::vector<Profile>&&, double = 15) = delete;

}  // namespace firn
