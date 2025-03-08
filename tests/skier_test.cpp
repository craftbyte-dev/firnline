#include "firnline/skier.hpp"

#include <cmath>
#include <stdexcept>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "firnline/pit_reader.hpp"

using Catch::Matchers::WithinAbs;
using Catch::Matchers::WithinRel;

namespace {

firn::Profile pit() {
    return firn::parse_pit(R"([site]
hs = 100
slope = 35
[layers]
100 60 RG 1 1F 200 D
60  58 SH 4 F  120 D
58  0  FC 1 4F 250 D
[tests]
SF 0.80 down 40
SF 1.9 down 70
ECTP15 down 40
)");
}

}  // namespace

TEST_CASE("on level ground a skier's stress peaks at sixty degrees", "[skier]") {
    // The largest value of cos(a) sin(a)^3 is at tan(a)^2 = 3.
    double peak = 0.5 * std::pow(std::sqrt(3.0) / 2, 3);
    CHECK_THAT(firn::skier_shear(0.5, 0),
               WithinRel(2 * 780 * peak / (3.14159265358979 * 0.5), 1e-9));
    CHECK_THAT(firn::skier_shear(0.5, 0), WithinAbs(322.527, 1e-3));
}

TEST_CASE("a skier's stress on 38 degrees matches a brute force search", "[skier]") {
    CHECK_THAT(firn::skier_shear(0.5, 38), WithinAbs(381.881, 1e-3));
}

TEST_CASE("a skier's stress falls off with depth and grows with the load", "[skier]") {
    CHECK_THAT(firn::skier_shear(1.0, 38), WithinRel(firn::skier_shear(0.5, 38) / 2, 1e-12));
    CHECK_THAT(firn::skier_shear(0.5, 38, 1560), WithinRel(2 * firn::skier_shear(0.5, 38), 1e-12));
    CHECK(firn::skier_shear(0.5, 38) > firn::skier_shear(0.5, 25));
    CHECK_THROWS_AS(firn::skier_shear(0, 38), std::invalid_argument);
}

TEST_CASE("shear frame readings are scaled down for size", "[skier]") {
    CHECK_THAT(firn::size_corrected_strength(1.0), WithinAbs(0.65, 1e-12));
}

TEST_CASE("the skier stability index sets strength against slab and skier", "[skier]") {
    auto all = firn::skier_indices(pit(), 35);
    REQUIRE(all.size() == 2);
    const auto& i = all[0];
    CHECK(i.depth == 40);
    CHECK_THAT(i.strength, WithinAbs(520, 1e-9));
    CHECK_THAT(i.slab_shear, WithinAbs(80 * 9.81 * std::sin(38 * 3.14159265358979 / 180), 1e-6));
    CHECK_THAT(i.skier_shear, WithinRel(firn::skier_shear(0.4, 38), 1e-12));
    CHECK_THAT(i.sk38, WithinAbs(0.5414, 1e-4));
    CHECK_THAT(*i.natural_index(), WithinAbs(1.1552, 1e-4));
}

TEST_CASE("deeper and stronger layers are more stable", "[skier]") {
    auto all = firn::skier_indices(pit(), 35);
    CHECK(all[1].sk38 > all[0].sk38);
}

TEST_CASE("ski penetration brings the skier closer to the weak layer", "[skier]") {
    auto plain = firn::skier_indices(pit(), 35)[0];
    auto sunk = firn::skier_indices(pit(), 35, 15)[0];
    CHECK_THAT(sunk.skier_shear, WithinRel(firn::skier_shear(0.25, 38), 1e-12));
    CHECK(sunk.sk38 < plain.sk38);
    auto through = firn::skier_indices(pit(), 35, 80)[0];
    CHECK_THAT(through.skier_shear, WithinRel(firn::skier_shear(0.01, 38), 1e-12));
}

TEST_CASE("on level ground there is no natural stability index", "[skier]") {
    auto all = firn::skier_indices(pit(), 0);
    CHECK_FALSE(all[0].natural_index().has_value());
    CHECK(all[0].sk38 > 0);
}
