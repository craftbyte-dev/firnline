#pragma once

#include <ostream>
#include <string>
#include <string_view>

#include "firnline/profile.hpp"

namespace firn {

struct ChartOptions {
    int width = 640;
    int height = 720;
};

/// The colour the international classification gives a grain class, as #rrggbb.
std::string_view grain_colour(GrainClass c);

/// Text with the five XML special characters escaped.
std::string xml_escape(std::string_view s);

/// Draws a pit as an SVG snow profile the way field books do: height up the left, each layer a
/// bar reaching left from the right edge as far as its hand hardness, coloured by grain class
/// and labelled with its grains, the snow temperature as a line against a scale along the top
/// with 0 C at the right, each stability test marked at its failure, the ram profile as a dashed
/// line on the hardness scale and each interface with five or more lemons marked. Throws
/// std::invalid_argument for a chart too small to draw.
void write_chart(const Profile& profile, std::ostream& out, const ChartOptions& options = {});

}  // namespace firn
