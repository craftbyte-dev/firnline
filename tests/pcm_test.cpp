#include "firnline/pcm.hpp"

#include <cmath>
#include <stdexcept>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

using Catch::Matchers::WithinAbs;
using Catch::Matchers::WithinRel;

namespace {

firn::Path slope_then_flat() {
    return firn::parse_path("distance,elevation\n0,1000\n300,790\n2000,790\n");
}

}  // namespace

TEST_CASE("without friction or drag the speed is that of a free fall", "[pcm]") {
    // 200 m down a 30 degree slope drops 100 m.
    double dx = 200 * std::cos(30 * 3.14159265358979 / 180);
    auto path = firn::Path({{0, 100}, {dx, 0}});
    auto run = firn::run_pcm(path, {0, 1e9, 300});
    REQUIRE(run.points.size() == 2);
    CHECK_THAT(run.points[1].speed, WithinRel(std::sqrt(2 * 9.81 * 100), 1e-6));
    CHECK_FALSE(run.stop_distance.has_value());
}

TEST_CASE("on a long even slope the speed tends to its terminal value", "[pcm]") {
    auto path = firn::Path({{0, 10000}, {20000, 0}});
    firn::PcmOptions o{0.2, 500, 300};
    auto run = firn::run_pcm(path, o);
    double theta = std::atan2(10000, 20000);
    double terminal = std::sqrt(9.81 * (std::sin(theta) - 0.2 * std::cos(theta)) * 500);
    CHECK_THAT(run.points[1].speed, WithinRel(terminal, 1e-9));
}

TEST_CASE("the avalanche stops where friction has taken its speed", "[pcm]") {
    auto run = firn::run_pcm(slope_then_flat());
    REQUIRE(run.points.size() == 2);
    CHECK_THAT(run.points[1].speed, WithinAbs(43.334, 1e-3));
    CHECK_THAT(run.peak_speed, WithinAbs(43.334, 1e-3));
    REQUIRE(run.stop_distance.has_value());
    CHECK_THAT(*run.stop_distance, WithinAbs(507.339, 1e-3));
    CHECK(run.stop_elevation == 790);
}

TEST_CASE("more friction stops the avalanche sooner", "[pcm]") {
    auto slick = firn::run_pcm(slope_then_flat(), {0.2, 1000, 300});
    auto rough = firn::run_pcm(slope_then_flat(), {0.35, 1000, 300});
    CHECK(*rough.stop_distance < *slick.stop_distance);
}

TEST_CASE("a slope too gentle for its friction never starts", "[pcm]") {
    auto run = firn::run_pcm(firn::Path({{0, 100}, {1000, 90}}), {0.3, 1000, 300});
    CHECK(run.points.size() == 1);
    CHECK(run.stop_distance == 0.0);
    CHECK(run.peak_speed == 0);
}

TEST_CASE("impact pressure is flow density times speed squared", "[pcm]") {
    auto run = firn::run_pcm(slope_then_flat(), {0.25, 1000, 300});
    const auto& p = run.points[1];
    CHECK_THAT(p.pressure, WithinRel(300 * p.speed * p.speed, 1e-12));
    CHECK(firn::damage(p.pressure) == "uproots mature forest");
}

TEST_CASE("damage follows the handbook pressures", "[pcm]") {
    CHECK(firn::damage(500).empty());
    CHECK(firn::damage(1000) == "breaks windows");
    CHECK(firn::damage(6000) == "pushes in doors");
    CHECK(firn::damage(30000) == "destroys wood frame houses");
    CHECK(firn::damage(2e6) == "moves reinforced concrete");
}

TEST_CASE("the PCM model refuses parameters it cannot use", "[pcm]") {
    CHECK_THROWS_AS(firn::run_pcm(slope_then_flat(), {-0.1, 1000, 300}), std::invalid_argument);
    CHECK_THROWS_AS(firn::run_pcm(slope_then_flat(), {0.2, 0, 300}), std::invalid_argument);
}

TEST_CASE("segments can carry their own friction", "[pcm]") {
    auto open = firn::parse_path("distance,elevation,mu,md\n0,1000,-,-\n300,790,,\n2000,790,-,-\n");
    auto forest =
        firn::parse_path("distance,elevation,mu,md\n0,1000,-,-\n300,790,0.5,400\n2000,790,-,-\n");
    auto a = firn::run_pcm(open);
    auto b = firn::run_pcm(forest);
    CHECK_THAT(*a.stop_distance, WithinAbs(507.339, 1e-3));
    CHECK(*b.stop_distance < *a.stop_distance);
    CHECK(a.points[1].speed == b.points[1].speed);
    CHECK(forest.points()[1].mu == 0.5);
    CHECK(forest.points()[1].md == 400.0);
    CHECK_FALSE(forest.points()[0].mu.has_value());
}

TEST_CASE("a path may give friction alone", "[pcm]") {
    auto p = firn::parse_path("distance,elevation,mu\n0,1000,0.3\n300,790,0.2\n2000,790,-\n");
    CHECK(p.points()[0].mu == 0.3);
    CHECK_FALSE(p.points()[0].md.has_value());
}

TEST_CASE("bad friction columns are refused", "[pcm]") {
    CHECK_THROWS_WITH(firn::parse_path("distance,elevation,md\n0,1\n"),
                      Catch::Matchers::ContainsSubstring("may add mu,md"));
    CHECK_THROWS_WITH(firn::parse_path("distance,elevation,mu\n0,1000\n"),
                      "line 2: expected 3 cells, found 2");
    CHECK_THROWS_WITH(firn::parse_path("distance,elevation,mu\n0,1000,slick\n"),
                      "line 2: mu 'slick' is not a number of zero or more");
    CHECK_THROWS_WITH(firn::parse_path("distance,elevation,mu,md\n0,1000,0.2,0\n"),
                      "line 2: md must be above zero");
}
