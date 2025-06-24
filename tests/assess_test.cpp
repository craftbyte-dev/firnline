#include "firnline/assess.hpp"

#include <deque>
#include <string>
#include <utility>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "firnline/pit_reader.hpp"

using Catch::Matchers::ContainsSubstring;
using firn::Rating;

namespace {

// Buried surface hoar under a stiff slab: six lemons at 50 cm deep.
std::string pit(const char* tests) {
    return std::string(R"([site]
hs = 120
slope = 35
[layers]
120 95 PP 1 F 80 D
95 70 RG 0.5 1F 220 D
70 68 SHsu 3-5 F 150 D
68 0 FC 1-1.5 4F 250 D
[tests]
)") + tests;
}

/// An assessment points into its pit, so the pits these tests assess are kept for the run.
const firn::Profile& keep(firn::Profile p) {
    static std::deque<firn::Profile> pits;
    pits.push_back(std::move(p));
    return pits.back();
}

firn::Assessment assess_pit(const std::string& text, double slope) {
    return firn::assess(keep(firn::parse_pit(text)), slope);
}

firn::Assessment of(const std::string& text) {
    return assess_pit(text, 35);
}

}  // namespace

TEST_CASE("a poor test makes the pit poor", "[assess]") {
    auto a = of(pit("ECTP8 down 50\n"));
    CHECK(a.rating == Rating::poor);
    CHECK(a.propagation);
    CHECK(a.reasons[0] == "ECTP8 is poor: crossed the column within 21 taps");
}

TEST_CASE("a fair failure at the worst interface becomes poor", "[assess]") {
    auto a = of(pit("ECTP25 down 50\n"));
    CHECK(a.rating == Rating::poor);
    REQUIRE(a.reasons.size() == 2);
    CHECK(a.reasons[1] == "a test failed at the interface 50 cm deep that has 6 lemons");
}

TEST_CASE("a fair failure elsewhere stays fair", "[assess]") {
    auto a = of(pit("ECTP25 down 25\n"));
    CHECK(a.rating == Rating::fair);
    CHECK(a.reasons.size() == 1);
}

TEST_CASE("good tests keep the pit good despite its structure", "[assess]") {
    auto a = of(pit("ECTX\nCT28 RP down 50\n"));
    CHECK(a.rating == Rating::good);
    CHECK_FALSE(a.propagation);
    CHECK(a.reasons.empty());
    REQUIRE(a.weakest.has_value());
    CHECK(a.weakest->sum() == 6);
}

TEST_CASE("without tests structure alone rates fair or good", "[assess]") {
    auto a = of(pit(""));
    CHECK(a.rating == Rating::fair);
    CHECK(a.reasons[0] == "no tests, but the interface 50 cm deep has 6 lemons");
    auto b = assess_pit("[layers]\n100 50 RG 1 1F 250 D\n50 0 RG 1 P 300 D\n", 0);
    CHECK(b.rating == Rating::good);
    CHECK_THAT(b.reasons[0], ContainsSubstring("no interface has more than"));
}

TEST_CASE("a low skier stability index lowers the rating", "[assess]") {
    auto a = of(pit("ECTX\nSF 0.5 down 50\n"));
    REQUIRE(a.lowest_sk38.has_value());
    CHECK(*a.lowest_sk38 < 1);
    CHECK(a.rating == Rating::poor);
    CHECK_THAT(a.reasons.back(), ContainsSubstring(": a skier can overload the weak layer"));
    auto b = of(pit("ECTX\nSF 4.5 down 50\n"));
    CHECK(*b.lowest_sk38 > 1.5);
    CHECK(b.rating == Rating::good);
}

TEST_CASE("a pit of one layer and no tests has no rating", "[assess]") {
    auto a = assess_pit("[layers]\n100 0 RG 1 1F 250 D\n", 30);
    CHECK_FALSE(a.rating.has_value());
    CHECK(a.reasons.empty());
}

TEST_CASE("water above a capillary barrier in an isothermal pack is poor", "[assess]") {
    auto a = assess_pit(R"([layers]
100 70 RG 0.5 1F 350 W
70 0 MF 2 P 400 M
[temperatures]
100 0
0 0
[tests]
ECTX
)",
                        30);
    CHECK(a.rating == Rating::poor);
    CHECK(a.wet_instability);
    CHECK(a.reasons.back() ==
          "the pack is isothermal and water stands above a capillary barrier 30 cm deep");
}

TEST_CASE("a deep wetting front in an isothermal pack is at best fair", "[assess]") {
    auto a = assess_pit(R"([layers]
100 60 MF 1 P 380 W
60 0 MF 1.5 P 400 M
[temperatures]
100 0
0 -0.3
[tests]
ECTX
)",
                        30);
    CHECK(a.rating == Rating::fair);
    CHECK(a.reasons.back() == "the pack is isothermal and wet from the surface down to 100 cm");
}

TEST_CASE("a cold pack with a wet surface raises no wet snow concern", "[assess]") {
    auto a = assess_pit(R"([layers]
100 90 MF 0.5 1F 350 M
90 0 RG 2 P 300 D
[temperatures]
100 0
50 -4
0 -1
[tests]
ECTX
)",
                        30);
    CHECK_FALSE(a.wet_instability);
    CHECK(a.rating == Rating::good);
}
