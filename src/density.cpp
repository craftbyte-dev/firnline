#include "firnline/density.hpp"

#include <algorithm>

namespace firn {

namespace {

struct Line {
    double a;        // kg/m3 at index 0
    double b;        // kg/m3 per step of hand hardness
    double typical;  // the hand hardness index the class usually has
};

Line line_for(GrainClass c) {
    switch (c) {
        case GrainClass::PP:
            return {45, 36, 1.0};
        case GrainClass::DF:
            return {65, 36, 2.0};
        case GrainClass::RG:
            return {91, 42, 3.0};
        case GrainClass::FC:
            return {112, 46, 2.0};
        case GrainClass::DH:
            return {185, 25, 2.0};
        case GrainClass::SH:
            return {100, 25, 1.0};
        case GrainClass::MF:
            return {150, 60, 4.0};
        case GrainClass::MM:
            return {200, 50, 4.0};
        case GrainClass::IF:
            return {700, 25, 6.0};
    }
    return {91, 42, 3.0};
}

}  // namespace

double estimate_density(const GrainForm& form, double hardness_index) {
    Line l = line_for(form.main());
    // Graupel packs denser than other new snow of the same hardness.
    if (form.main() == GrainClass::PP && form.subclass() == "gp") {
        l.a += 80;
    }
    return std::clamp(l.a + l.b * hardness_index, 30.0, ice_density);
}

double typical_hardness(const GrainForm& form) {
    return line_for(form.main()).typical;
}

LayerDensity density_of(const Layer& layer) {
    if (layer.density) {
        return {*layer.density, DensitySource::measured};
    }
    if (layer.hardness) {
        return {estimate_density(layer.form, layer.hardness->index()), DensitySource::hardness};
    }
    return {estimate_density(layer.form, typical_hardness(layer.form)), DensitySource::typical};
}

double porosity(double kg_m3) {
    return std::clamp(1.0 - kg_m3 / ice_density, 0.0, 1.0);
}

}  // namespace firn
