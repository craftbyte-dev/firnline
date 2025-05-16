#include "firnline/heat.hpp"

#include <algorithm>
#include <stdexcept>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "firnline/pit_reader.hpp"

using Catch::Matchers::WithinAbs;

namespace {

firn::Profile uniform(double hs, const char* temperatures = "") {
    std::string text = "[site]\nhs = " + std::to_string(hs) + "\n[layers]\n" + std::to_string(hs) +
                       " 0 RG 1 1F 300 D\n[temperatures]\n" + temperatures;
    return firn::parse_pit(text);
}

}  // namespace

TEST_CASE("conductivity follows the two branches of Sturm's regression", "[heat]") {
    CHECK_THAT(firn::conductivity(100), WithinAbs(0.023 + 0.234 * 0.1, 1e-12));
    CHECK_THAT(firn::conductivity(300), WithinAbs(0.12597, 1e-12));
    // The branches nearly meet where they change over.
    CHECK_THAT(firn::conductivity(155.9), WithinAbs(firn::conductivity(156.1), 0.001));
    CHECK(firn::conductivity(450) > firn::conductivity(300));
}

TEST_CASE("the surface swings around its mean, coldest at dawn", "[heat]") {
    firn::SurfaceForcing f{-10, 5, 6};
    CHECK_THAT(f.at(0), WithinAbs(-15, 1e-12));
    CHECK_THAT(f.at(6 * 3600), WithinAbs(-10, 1e-12));
    CHECK_THAT(f.at(12 * 3600), WithinAbs(-5, 1e-12));
    CHECK_THAT(f.at(24 * 3600), WithinAbs(-15, 1e-12));
    firn::SurfaceForcing warm{-2, 5, 18};
    CHECK(warm.at(0) == 0);
}

TEST_CASE("a long run settles to a straight line between ground and surface", "[heat]") {
    firn::HeatOptions o;
    o.hours = 3000;
    o.step_s = 3600;
    auto run = firn::run_heat(uniform(50), {-10, 0, 12}, o);
    CHECK_THAT(run.end_at(25), WithinAbs(-5, 0.01));
    CHECK_THAT(run.end_at(10), WithinAbs(-2, 0.01));
    CHECK(run.end.front() == 0);
    CHECK(run.end.back() == -10);
}

TEST_CASE("a sudden cold surface cools the snow as the error function says", "[heat]") {
    firn::HeatOptions o;
    o.hours = 6;
    o.step_s = 60;
    auto run = firn::run_heat(uniform(200, "200 -2\n0 -2\n"), {-12, 0, 12}, o);
    CHECK_THAT(run.end_at(190), WithinAbs(-4.831, 0.05));
    CHECK_THAT(run.end_at(195), WithinAbs(-7.915, 0.05));
    // Deep in the pack nothing has happened yet.
    CHECK_THAT(run.end_at(100), WithinAbs(-2, 1e-6));
}

TEST_CASE("the run begins from the measured temperatures", "[heat]") {
    auto run = firn::run_heat(uniform(100, "100 -8\n50 -4\n0 -1\n"), {-8, 0, 12});
    REQUIRE(run.heights.size() == 101);
    CHECK_THAT(run.start[50], WithinAbs(-4, 1e-12));
    CHECK(run.start.back() == -8);
    // The reading at the ground holds the ground through the run.
    CHECK(run.start.front() == -1);
    CHECK(run.end.front() == -1);
}

TEST_CASE("a ground temperature can be given", "[heat]") {
    firn::HeatOptions o;
    o.ground_c = -0.5;
    auto run = firn::run_heat(uniform(100, "100 -8\n0 -1\n"), {-8, 0, 12}, o);
    CHECK(run.end.front() == -0.5);
    CHECK(run.nearest(49.6) == 50);
    CHECK(run.nearest(49.4) == 49);
    CHECK(run.nearest(500) == 100);
}

TEST_CASE("without readings the run begins on a straight line", "[heat]") {
    auto run = firn::run_heat(uniform(100), {-10, 0, 12});
    CHECK_THAT(run.start[50], WithinAbs(-5, 1e-12));
}

TEST_CASE("a daily swing drives stronger gradients near the surface", "[heat]") {
    auto calm = firn::run_heat(uniform(100, "100 -10\n0 0\n"), {-10, 0, 12});
    auto swing = firn::run_heat(uniform(100, "100 -10\n0 0\n"), {-10, 8, 12});
    CHECK(swing.strongest_gradient.back() > calm.strongest_gradient.back() + 50);
}

TEST_CASE("snow never warms above freezing", "[heat]") {
    auto run = firn::run_heat(uniform(60, "60 -1\n0 -0.5\n"), {-0.5, 6, 6});
    CHECK(*std::max_element(run.end.begin(), run.end.end()) <= 0);
    CHECK(*std::max_element(run.start.begin(), run.start.end()) <= 0);
}

TEST_CASE("a heat run refuses options it cannot use", "[heat]") {
    firn::HeatOptions o;
    o.hours = 0;
    CHECK_THROWS_AS(firn::run_heat(uniform(50), {}, o), std::invalid_argument);
    o.hours = 5;
    o.cell_cm = -1;
    CHECK_THROWS_AS(firn::run_heat(uniform(50), {}, o), std::invalid_argument);
    o.cell_cm = 1;
    o.span_cm = 0;
    CHECK_THROWS_AS(firn::run_heat(uniform(50), {}, o), std::invalid_argument);
}

TEST_CASE("a heat run reports its cold content at the start and the end", "[heat]") {
    // 100 cm at 300 kg/m3 starting at -5 C throughout, then cooled from the surface.
    auto run = firn::run_heat(uniform(100, "100 -5\n0 -5\n"), {-15, 0, 12});
    // The ground is held at the reading, so the grid starts at -5 C everywhere.
    CHECK_THAT(run.start_cold_content(), WithinAbs(300 * 2090 * 5 * 1.0, 1.0));
    CHECK(run.end_cold_content() > run.start_cold_content());
    auto warm = firn::run_heat(uniform(100, "100 -5\n0 -5\n"), {0, 0, 12});
    CHECK(warm.end_cold_content() < warm.start_cold_content());
}
