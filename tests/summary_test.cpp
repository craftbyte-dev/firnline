#include "firnline/summary.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "firnline/pit_reader.hpp"

using Catch::Matchers::WithinAbs;

namespace {

firn::Profile pit() {
    return firn::parse_pit(R"([site]
hs = 150
[layers]
150 120 PP 1 F 80 D
120 118 SHsu 4 F - D
118 80 RG 0.5 1F 250 D
80 78 MFcr 1 K - D
78 60 FC 1.5 4F 260 D
60 59 IF - I - D
59 0 DH 3 1F 300 D
[temperatures]
150 -10
100 -4
0 0
)");
}

}  // namespace

TEST_CASE("the summary adds up water and density", "[summary]") {
    auto s = firn::summarise(pit());
    CHECK(s.hs == 150);
    CHECK(s.swe > 0);
    CHECK_THAT(s.bulk_density, WithinAbs(s.swe / 1.5, 1e-9));
}

TEST_CASE("persistent grains are measured and the deepest is found", "[summary]") {
    auto s = firn::summarise(pit());
    CHECK(s.persistent_cm == 2 + 18 + 59);
    CHECK_THAT(s.persistent_share(), WithinAbs(79.0 / 150, 1e-12));
    CHECK(s.deepest_persistent == 91.0);
}

TEST_CASE("crusts, ice and knife hard layers are counted", "[summary]") {
    CHECK(firn::summarise(pit()).crusts == 2);
    auto hard = firn::parse_pit("[layers]\n50 30 RG 1 K 400 D\n30 0 RG 1 1F 250 D\n");
    CHECK(firn::summarise(hard).crusts == 1);
}

TEST_CASE("the share of weighed snow is kept", "[summary]") {
    auto s = firn::summarise(pit());
    CHECK(s.weighed_cm == 30 + 38 + 18 + 59);
}

TEST_CASE("the mean temperature is taken over depth", "[summary]") {
    auto s = firn::summarise(pit());
    // 50 cm averaging -7 and 100 cm averaging -2.
    CHECK_THAT(*s.mean_celsius, WithinAbs((50 * -7.0 + 100 * -2.0) / 150, 1e-12));
    auto none = firn::summarise(firn::parse_pit("[layers]\n50 0 RG 1 1F 250 D\n"));
    CHECK_FALSE(none.mean_celsius.has_value());
    CHECK_FALSE(none.deepest_persistent.has_value());
    auto one =
        firn::summarise(firn::parse_pit("[layers]\n50 0 RG 1 1F 250 D\n[temperatures]\n20 -3\n"));
    CHECK(one.mean_celsius == -3.0);
}
