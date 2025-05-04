#pragma once

// What the command line tests share: a way to run the program on words and input, and a small
// pit to run it on.

#include <sstream>
#include <string>
#include <vector>

#include "firnline/cli.hpp"

namespace firn::testing {

struct Result {
    int status;
    std::string out;
    std::string err;
};

inline Result run(std::vector<std::string> words, const std::string& input = "") {
    std::istringstream in(input);
    std::ostringstream out;
    std::ostringstream err;
    int status = firn::cli::run(words, in, out, err);
    return {status, out.str(), err.str()};
}

/// 90 cm of snow: new snow over rounds, a 2 cm gap and facets to the ground.
inline const char* const small_pit = R"([site]
name = Ridge test
date = 2025-01-30
elevation = 2105
aspect = N
slope = 33
air = -4
hs = 90
[layers]
90 70 PP 1 F 70 D new snow
70 52 RG 0.5 1F 230 D
50 0 FC 1-1.5 4F 270 D
)";

}  // namespace firn::testing
