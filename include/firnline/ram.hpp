#pragma once

#include <vector>

namespace firn {

/// One step of a ram penetrometer profile: a number of drops of the hammer from a height, and
/// the depth below the surface the tip reached after them. A first step of no drops records how
/// far the tubes sank under their own weight.
struct RamStep {
    int drops;
    double fall_cm;
    double depth_cm;
};

/// A ram profile with the masses that drive it. The Swiss ram has a 1 kg hammer and a first
/// tube with its cone of about 1 kg.
struct RamProfile {
    double hammer_kg = 1.0;
    double tube_kg = 1.0;
    std::vector<RamStep> steps;
};

/// The ram resistance over one step, newtons.
struct RamLayer {
    double top_depth;     ///< cm below the surface
    double bottom_depth;  ///< cm below the surface
    double resistance;    ///< N
};

/// The ram resistance of each step, R = W h n / x + W + Q, with W the hammer's weight, Q that of
/// the tubes, h the fall, n the drops and x how far the tip went. Steps that gained no depth are
/// skipped, since they say only that the snow held.
std::vector<RamLayer> ram_layers(const RamProfile& ram);

/// The hand hardness index a ram resistance suggests, placing it within the step whose band of
/// resistance holds it: halfway through a band is the whole step, its edges half a step either
/// side. Ice, above 1200 N, is 6.
double hardness_from_ram(double newtons);

}  // namespace firn
