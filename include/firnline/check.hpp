#pragma once

#include <optional>
#include <string>
#include <vector>

#include "firnline/profile.hpp"

namespace firn {

/// Something in a pit that is unlikely to be what the observer saw.
struct Finding {
    std::optional<double> height;  ///< cm above ground, when the finding has a place
    std::string message;
};

/// Looks over a pit for readings that contradict each other or the physics of snow:
///
/// - a snow temperature above 0 C, or a wet layer colder than -0.5 C;
/// - temperatures that change by more than 100 C/m below the top 10 cm;
/// - a weighed density more than 150 kg/m3 from what its hardness and grains suggest;
/// - grains over 10 mm in anything but surface hoar or depth hoar;
/// - ice hardness in snow that is not an ice or melt form;
/// - a propagation saw column shorter than 100 cm, or than the failure is deep;
/// - a test failure with no depth, or one placed where no layer was described;
/// - a ram step whose resistance is more than a step and a half of hand hardness from the
///   hardness recorded for the layer it went through;
/// - stretches of the pit that no layer describes.
std::vector<Finding> check_profile(const Profile& profile);

}  // namespace firn
