#pragma once

#include <filesystem>
#include <istream>
#include <string_view>

#include "firnline/profile.hpp"

namespace firn {

/// Reads a pit file. The format is plain text in sections:
///
///     [site]
///     name = Col des Marmottes
///     date = 2025-02-11 10:40
///     elevation = 2380
///     aspect = NE
///     slope = 36
///     air = -6.5
///     hs = 165
///
///     [layers]
///     # top bottom grain size hardness density wetness comment
///     165 158 PP   1     F   65 D
///     141 138 SHsu 4-6   F-  -  D  buried surface hoar
///
///     [temperatures]
///     165 -9.0
///     150 -7.4
///
///     [tests]
///     ECTP12 down 27
///     CT14 SP down 27
///     PST 35/100 End down 27
///
///     [ram]
///     hammer = 1
///     tube = 1
///     # drops fall depth
///     0 0 12
///     3 20 25
///
/// Heights are in cm above the ground. A pit with "measured = from surface" in [site] gives
/// depths below the surface instead, for its layers and temperatures, and needs an hs line;
/// each layer then runs from the depth of its top to the depth of its bottom. A '-' marks a
/// value that was not recorded. A pit with "units = imperial" gives heights, depths and saw
/// lengths in inches, the elevation in feet and temperatures in degrees Fahrenheit; they are
/// turned into centimetres, metres and degrees Celsius as the pit is read. Anything after a '#' is
/// a comment. Without an hs line the snow height is the top of the highest layer. Throws InputError
/// naming the line of the first problem.
Profile parse_pit(std::string_view text);

/// Reads a whole stream as a pit file.
Profile read_pit(std::istream& in);

/// Reads a pit file from disk. A byte order mark and Windows line endings are accepted.
Profile read_pit_file(const std::filesystem::path& path);

}  // namespace firn
