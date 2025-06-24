#include "firnline/settle.hpp"

#include <cmath>
#include <deque>
#include <stdexcept>
#include <utility>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "firnline/pit_reader.hpp"

using Catch::Matchers::WithinAbs;
using Catch::Matchers::WithinRel;

namespace {

/// A settlement points into its pit, so the pits these tests settle are kept for the run.
const firn::Profile& keep(firn::Profile p) {
    static std::deque<firn::Profile> pits;
    pits.push_back(std::move(p));
    return pits.back();
}

const firn::Profile& pit(const char* extra = "") {
    std::string text = std::string("[site]\nhs = 130\n[layers]\n") +
                       "130 100 PP 1 F 80 D\n100 60 RG 0.5 1F 250 D\n55 0 FC 1 4F 300 D\n" + extra;
    return keep(firn::parse_pit(text));
}

double water(const firn::Settlement& s) {
    double w = 0;
    for (const auto& l : s.layers) {
        w += l.density * (l.top - l.bottom) / 100.0;
    }
    return w;
}

}  // namespace

TEST_CASE("viscosity rises with cold and density as Anderson gives it", "[settle]") {
    CHECK_THAT(firn::viscosity(100, -5), WithinRel(3.6e6 * std::exp(0.4 + 2.1), 1e-12));
    CHECK(firn::viscosity(100, -10) > firn::viscosity(100, -5));
    CHECK(firn::viscosity(200, -5) > firn::viscosity(100, -5));
    // Above freezing the snow is no softer than at 0 C.
    CHECK(firn::viscosity(100, 2) == firn::viscosity(100, 0));
}

TEST_CASE("destructive metamorphism fades in dense and cold snow", "[settle]") {
    CHECK_THAT(firn::metamorphism_rate(100, 0, false), WithinRel(2.777e-6, 1e-12));
    CHECK_THAT(firn::metamorphism_rate(250, 0, false), WithinRel(2.777e-6 * std::exp(-4.6), 1e-12));
    CHECK(firn::metamorphism_rate(100, -10, false) < firn::metamorphism_rate(100, -2, false));
    CHECK(firn::metamorphism_rate(100, -2, true) == 2 * firn::metamorphism_rate(100, -2, false));
}

TEST_CASE("settling keeps the mass of every layer", "[settle]") {
    auto p = pit();
    auto s = firn::settle(p, {48, 900, -5});
    double before = 80 * 0.3 + 250 * 0.4 + 300 * 0.55;
    CHECK_THAT(water(s), WithinRel(before, 1e-9));
    for (const auto& l : s.layers) {
        CHECK(l.density >= l.start_density);
    }
}

TEST_CASE("new snow settles much more than old snow", "[settle]") {
    auto s = firn::settle(pit(), {24, 900, -5});
    double fresh = (s.layers[0].top - s.layers[0].bottom) / 30.0;
    double old = (s.layers[2].top - s.layers[2].bottom) / 55.0;
    CHECK(fresh < 0.85);
    CHECK(fresh > 0.6);
    CHECK(old > 0.85);
    CHECK(s.drop() > 4);
    CHECK_THAT(s.height, WithinAbs(s.layers[0].top, 1e-9));
}

TEST_CASE("cold snow settles more slowly", "[settle]") {
    auto warm = firn::settle(pit(), {24, 900, -2});
    auto cold = firn::settle(pit(), {24, 900, -15});
    CHECK(cold.drop() < warm.drop());
}

TEST_CASE("wet snow settles faster than dry snow", "[settle]") {
    auto dry = firn::settle(keep(firn::parse_pit("[layers]\n40 0 PP 1 F 90 D\n")), {24, 900, 0});
    auto wet = firn::settle(keep(firn::parse_pit("[layers]\n40 0 PP 1 F 90 M\n")), {24, 900, 0});
    CHECK(wet.drop() > dry.drop());
}

TEST_CASE("gaps keep their thickness while the layers settle", "[settle]") {
    auto s = firn::settle(pit(), {24, 900, -5});
    CHECK_THAT(s.layers[2].bottom, WithinAbs(0, 1e-12));
    CHECK_THAT(s.layers[1].bottom - s.layers[2].top, WithinAbs(5, 1e-9));
    CHECK_THAT(s.layers[0].bottom, WithinAbs(s.layers[1].top, 1e-9));
}

TEST_CASE("without a temperature the readings are used", "[settle]") {
    auto cold = firn::settle(pit("[temperatures]\n130 -20\n0 -15\n"));
    auto mild = firn::settle(pit("[temperatures]\n130 -2\n0 -1\n"));
    CHECK(cold.drop() < mild.drop());
}

TEST_CASE("a settlement run must be positive", "[settle]") {
    CHECK_THROWS_AS(firn::settle(pit(), {0, 900, -5}), std::invalid_argument);
    CHECK_THROWS_AS(firn::settle(pit(), {24, 0, -5}), std::invalid_argument);
}
