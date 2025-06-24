#include "firnline/wet.hpp"

#include <deque>
#include <utility>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "firnline/pit_reader.hpp"

using Catch::Matchers::WithinAbs;

namespace {

/// A wet snow analysis points into its pit, so the pits these tests read are kept for the run.
const firn::Profile& keep(firn::Profile p) {
    static std::deque<firn::Profile> pits;
    pits.push_back(std::move(p));
    return pits.back();
}

// A spring pack wet through its top 40 cm, with fine rounds on coarse melt forms below.
const firn::Profile& spring(const char* temperatures = "120 0\n60 -0.2\n0 0\n") {
    return keep(firn::parse_pit(std::string(R"([site]
hs = 120
[layers]
120 100 MF 1   1F 380 W
100 80  MF 2-3 P  400 M
80  60  RG 0.5 1F 300 D
60  30  MF 2   P  420 D
30  0   FC 2   4F 300 M
[temperatures]
)") + temperatures));
}

}  // namespace

TEST_CASE("wet layers hold the water their class stands for", "[wet]") {
    auto a = firn::analyse_wetness(spring());
    REQUIRE(a.wet.size() == 3);
    // 20 cm of wet snow at 5.5 % and 20 cm of moist at 1.5 %, then 30 cm moist at the ground.
    CHECK_THAT(a.wet[0].water_mm, WithinAbs(11, 1e-9));
    CHECK_THAT(a.wet[1].water_mm, WithinAbs(3, 1e-9));
    CHECK_THAT(a.wet[2].water_mm, WithinAbs(4.5, 1e-9));
    CHECK_THAT(a.water_mm, WithinAbs(18.5, 1e-9));
}

TEST_CASE("the wetting front runs down from the surface until a dry layer", "[wet]") {
    auto a = firn::analyse_wetness(spring());
    REQUIRE(a.wetting_front.has_value());
    CHECK(*a.wetting_front == 40);
    auto dry_top = firn::analyse_wetness(
        keep(firn::parse_pit("[layers]\n100 80 RG 1 1F 300 D\n80 0 MF 1 P 400 W\n")));
    CHECK_FALSE(dry_top.wetting_front.has_value());
    CHECK(dry_top.wet.size() == 1);
}

TEST_CASE("fine grains on coarse ones are capillary barriers", "[wet]") {
    auto a = firn::analyse_wetness(spring());
    REQUIRE(a.barriers.size() == 2);
    // Listed from the surface down: wet melt forms on coarser ones, then dry rounds on melt forms.
    CHECK(a.barriers[0].height == 100);
    CHECK(a.barriers[0].depth == 20);
    CHECK(a.barriers[0].wet_above);
    CHECK(a.barriers[1].height == 60);
    CHECK(a.barriers[1].depth == 60);
    CHECK(a.barriers[1].fine->form.code() == "RG");
    CHECK(a.barriers[1].coarse->form.code() == "MF");
    CHECK_FALSE(a.barriers[1].wet_above);
}

TEST_CASE("a pack within half a degree of freezing is isothermal", "[wet]") {
    CHECK(*firn::analyse_wetness(spring()).isothermal);
    CHECK_FALSE(*firn::analyse_wetness(spring("120 -3\n0 0\n")).isothermal);
    CHECK_FALSE(firn::analyse_wetness(keep(firn::parse_pit("[layers]\n50 0 RG 1 1F 300 D\n")))
                    .isothermal.has_value());
}

TEST_CASE("layers without grain sizes or across gaps make no barrier", "[wet]") {
    auto a = firn::analyse_wetness(keep(firn::parse_pit(
        "[layers]\n100 80 RG - 1F 300 M\n80 50 MF 3 P 400 D\n45 0 MF 4 P 400 D\n")));
    CHECK(a.barriers.empty());
    CHECK(a.wetting_front == 20.0);
}
