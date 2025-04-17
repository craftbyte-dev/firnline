#pragma once

#include <ostream>

#include "firnline/profile.hpp"

namespace firn {

/// Writes a pit as a CAAML 6 snow profile, the XML that avalanche services exchange: the time,
/// observer and location, the stratigraphy with grains, hardness and wetness, the temperature and
/// density profiles and the stability tests. Depths are measured from the surface, top down, as
/// CAAML profiles usually are. A date that is not of the form "2025-02-11 10:40" is passed on as
/// written.
void write_caaml(const Profile& profile, std::ostream& out);

}  // namespace firn
