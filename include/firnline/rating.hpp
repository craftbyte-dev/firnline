#pragma once

#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "firnline/field_tests.hpp"
#include "firnline/profile.hpp"

namespace firn {

/// How unstable a single test result says the snowpack is.
enum class Rating { good, fair, poor };

std::string_view rating_name(Rating r);

struct TestRating {
    Rating rating;
    bool propagation_likely;  ///< the result shows a fracture able to run across a slope
    std::string reason;
};

/// Rates one result. The thresholds come from studies that set field tests against slopes that
/// were skier triggered or skied without failing:
///
/// - ECT: a fracture that crosses the column within 21 taps marks a likely avalanche slope
///   (Simenhois and Birkeland, 2009); one crossing later is fair, one that does not cross good.
/// - CT: taps alone say little, so a sudden fracture (SC, SP or Q1) is poor within 10 taps and
///   fair within 20; a resistant one is fair within 10 taps and otherwise good.
/// - RB: whole or most of the block within step 3 is poor, steps 4 and 5 fair, 6 and 7 good,
///   and an edge only release is a grade better (Schweizer and Jamieson, 2010).
/// - PST: a fracture running to the end of the column from a cut under half its length is poor,
///   from a longer cut fair, and one that stops is good (Gauthier and Jamieson, 2008).
///
/// A shear frame result has no rating on its own; it needs the load above it.
std::optional<TestRating> rate(const StabilityTest& test);

/// A rated result with the layer that failed.
struct RatedTest {
    const StabilityTest* test;
    std::optional<TestRating> rating;
    const Layer* layer;  ///< the layer below the failure plane, or nullptr when not known
};

/// Every test of a pit, rated, in the order recorded.
std::vector<RatedTest> rate_tests(const Profile& profile);
/// The result points into the profile, so a temporary profile is refused.
std::vector<RatedTest> rate_tests(Profile&&) = delete;

/// The worst rating among the results, or nothing when none could be rated.
std::optional<Rating> worst(const std::vector<RatedTest>& rated);

}  // namespace firn
