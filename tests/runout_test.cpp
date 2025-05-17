#include "firnline/runout.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "firnline/error.hpp"

using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::WithinAbs;

namespace {

// A starting zone of 35 degrees, a track of 30, then a runout that flattens below 10.
firn::Path path() {
    return firn::parse_path(
        "distance,elevation\n0,2000\n300,1790\n600,1617\n800,1583\n1500,1530\n");
}

}  // namespace

TEST_CASE("path profiles read distances and elevations", "[runout]") {
    auto p = path();
    REQUIRE(p.points().size() == 5);
    CHECK(p.top().elevation == 2000);
    CHECK(p.end().distance == 1500);
    CHECK_THAT(p.elevation_at(150), WithinAbs(1895, 1e-9));
    CHECK(p.elevation_at(-5) == 2000);
    CHECK(p.elevation_at(9999) == 1530);
    CHECK_THAT(p.segment_slope(0), WithinAbs(34.99202, 1e-4));
}

TEST_CASE("bad path files are refused", "[runout]") {
    CHECK_THROWS_WITH(
        firn::parse_path("x,y\n0,1\n"),
        "line 1: a path file starts with the header distance,elevation and may add mu,md");
    CHECK_THROWS_WITH(firn::parse_path("distance,elevation\n0,2000\n0,1900\n"),
                      "line 3: path distances must grow from the top down");
    CHECK_THROWS_WITH(firn::parse_path("distance,elevation\n0,2000\nfar,1900\n"),
                      "line 3: expected a distance and an elevation in metres");
    CHECK_THROWS_WITH(firn::parse_path("distance,elevation\n0,2000\n"),
                      "a path needs at least two points");
    CHECK_THROWS_WITH(firn::Path({{0, 10}, {5, 8}, {3, 7}}),
                      ContainsSubstring("but 3 m follows 5 m"));
}

TEST_CASE("the beta point is where the path first flattens to 10 degrees", "[runout]") {
    CHECK(path().first_flattening(10) == 600.0);
    CHECK_FALSE(firn::parse_path("distance,elevation\n0,100\n100,0\n").first_flattening(10));
}

TEST_CASE("alpha follows beta by the Norwegian regression", "[runout]") {
    auto ab = firn::alpha_beta(path());
    REQUIRE(ab.has_value());
    CHECK_THAT(ab->beta, WithinAbs(32.55145, 1e-4));
    CHECK_THAT(ab->alpha, WithinAbs(0.96 * ab->beta - 1.4, 1e-12));
    CHECK(ab->beta_distance == 600);
    CHECK(ab->beta_elevation == 1617);
}

TEST_CASE("runouts reach farther for smaller alpha angles", "[runout]") {
    auto ab = *firn::alpha_beta(path());
    REQUIRE(ab.runouts.size() == 4);
    CHECK_THAT(*ab.runouts[0].distance, WithinAbs(900.292, 1e-3));
    CHECK_THAT(*ab.runouts[1].distance, WithinAbs(799.060, 1e-3));
    CHECK_THAT(*ab.runouts[2].distance, WithinAbs(695.802, 1e-3));
    CHECK_THAT(*ab.runouts[3].distance, WithinAbs(612.867, 1e-3));
    CHECK_THAT(*ab.runouts[2].elevation, WithinAbs(1600.714, 1e-3));
    CHECK_THAT(*ab.runouts[2].past(ab.beta_distance), WithinAbs(95.802, 1e-3));
}

TEST_CASE("a runout past the end of the profile has no distance", "[runout]") {
    auto r = firn::reach(path(), 2, 600);
    CHECK_FALSE(r.distance.has_value());
    CHECK_FALSE(r.past(600).has_value());
}

TEST_CASE("a path that never flattens has no alpha-beta estimate", "[runout]") {
    CHECK_FALSE(firn::alpha_beta(firn::parse_path("distance,elevation\n0,100\n100,0\n")));
    CHECK_FALSE(firn::alpha_beta(firn::parse_path("distance,elevation\n0,100\n100,99\n")));
}

TEST_CASE("another regression can be given", "[runout]") {
    firn::AlphaBetaFit steep{1.0, 0.0, 1.0, "test"};
    auto ab = *firn::alpha_beta(path(), steep);
    CHECK_THAT(ab.alpha, WithinAbs(ab.beta, 1e-12));
    // A line at beta from the top meets the ground at the beta point itself.
    CHECK_THAT(*ab.runouts[2].distance, WithinAbs(600, 1e-6));
}

TEST_CASE("a reach searched from the top looks past the start", "[runout]") {
    auto r = firn::reach(path(), 29.85);
    REQUIRE(r.distance.has_value());
    CHECK_THAT(*r.distance, WithinAbs(695.8, 0.1));
    auto gentle = firn::reach(path(), 60);
    CHECK(gentle.distance == 0.0);
}
