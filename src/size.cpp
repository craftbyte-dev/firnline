#include "firnline/size.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

#include "firnline/load.hpp"

namespace firn {

double avalanche_size(double tonnes) {
    if (!(tonnes > 0)) {
        return 1;
    }
    double size = std::round(std::log10(tonnes) * 2) / 2;
    return std::clamp(size, 1.0, 5.0);
}

std::string_view size_description(double size) {
    if (size < 1.5) {
        return "relatively harmless to people";
    }
    if (size < 2.5) {
        return "could bury, injure or kill a person";
    }
    if (size < 3.5) {
        return "could bury and destroy a car or a wood frame house";
    }
    if (size < 4.5) {
        return "could destroy a railway car, several buildings or 4 ha of forest";
    }
    return "could destroy a village or 40 ha of forest";
}

Release release(const Profile& profile, double depth_cm, double width_m, double length_m) {
    if (!(depth_cm > 0) || depth_cm > profile.height()) {
        throw std::invalid_argument("the failure depth must lie within the snowpack");
    }
    if (!(width_m > 0) || !(length_m > 0)) {
        throw std::invalid_argument("a released area needs a width and a length above zero");
    }
    double swe = stress_at(profile, profile.height() - depth_cm, 0).swe;
    double area = width_m * length_m;
    double tonnes = swe * area / 1000.0;
    return {depth_cm, swe, area, tonnes, avalanche_size(tonnes)};
}

}  // namespace firn
