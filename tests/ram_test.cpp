#include "firnline/ram.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "firnline/error.hpp"
#include "firnline/hardness.hpp"
#include "firnline/pit_reader.hpp"

using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::WithinAbs;

namespace {

const char* const pit = R"([site]
hs = 80
[layers]
80 68 PP 1 F 70 D
68 0 RG 1 1F 250 D
[ram]
hammer = 1
tube = 1
0 0 12
3 20 25
5 30 31
2 30 31
)";

}  // namespace

TEST_CASE("ram profiles read from their section", "[ram]") {
    auto p = firn::parse_pit(pit);
    REQUIRE(p.ram().has_value());
    CHECK(p.ram()->hammer_kg == 1);
    CHECK(p.ram()->steps.size() == 4);
    CHECK(p.ram()->steps[1].fall_cm == 20);
    CHECK_FALSE(firn::parse_pit("[layers]\n80 0 RG 1 1F 250 D\n").ram().has_value());
}

TEST_CASE("ram resistance adds the blows to the weight of hammer and tube", "[ram]") {
    auto layers = firn::ram_layers(*firn::parse_pit(pit).ram());
    REQUIRE(layers.size() == 3);
    CHECK(layers[0].top_depth == 0);
    CHECK(layers[0].bottom_depth == 12);
    CHECK_THAT(layers[0].resistance, WithinAbs(19.62, 1e-9));
    CHECK_THAT(layers[1].resistance, WithinAbs(19.62 + 9.81 * 20 * 3 / 13.0, 1e-9));
    CHECK_THAT(layers[2].resistance, WithinAbs(19.62 + 9.81 * 30 * 5 / 6.0, 1e-9));
    CHECK(layers[2].top_depth == 25);
}

TEST_CASE("a heavier hammer reads a higher resistance", "[ram]") {
    firn::RamProfile light{1, 1, {{4, 20, 10}}};
    firn::RamProfile heavy{2, 1, {{4, 20, 10}}};
    CHECK(firn::ram_layers(heavy)[0].resistance > firn::ram_layers(light)[0].resistance);
}

TEST_CASE("ram resistance maps onto hand hardness", "[ram]") {
    CHECK_THAT(firn::hardness_from_ram(19.62), WithinAbs(0.5 + 19.62 / 50, 1e-12));
    CHECK_THAT(firn::hardness_from_ram(112.5), WithinAbs(2.0, 1e-12));
    CHECK_THAT(firn::hardness_from_ram(552.5), WithinAbs(4.0, 1e-12));
    CHECK(firn::hardness_from_ram(1500) == 6);
    CHECK(firn::hardness_from_ram(0) == 0.5);
    // The band of each code holds the resistance that maps back to it.
    for (const char* code : {"F", "4F", "1F", "P", "K"}) {
        auto band = firn::Hardness::parse(code).ram_resistance();
        double middle = (band.low + band.high) / 2;
        CHECK(firn::Hardness::nearest(firn::hardness_from_ram(middle)).code() == code);
    }
}

TEST_CASE("ram profiles that cannot be driven are refused", "[ram]") {
    std::string base = "[site]\nhs = 80\n[layers]\n80 0 RG 1 1F 250 D\n[ram]\n";
    CHECK_THROWS_WITH(firn::parse_pit(base + "3 20 30\n2 20 25\n"),
                      "the ram went from 30 cm back up to 25 cm");
    CHECK_THROWS_WITH(firn::parse_pit(base + "3 20 95\n"),
                      "the ram reached 95 cm, below the snowpack of 80 cm");
    CHECK_THROWS_WITH(firn::parse_pit(base + "3 0 30\n"),
                      "a ram step needs a count of drops and a fall above zero");
    CHECK_THROWS_WITH(firn::parse_pit(base + "hammer = 0\n"),
                      "a ram profile needs a hammer heavier than nothing");
    CHECK_THROWS_WITH(firn::parse_pit(base + "weight = 2\n"),
                      ContainsSubstring("unknown key 'weight' in [ram]"));
    CHECK_THROWS_WITH(firn::parse_pit(base + "3 20\n"), ContainsSubstring("a ram step is"));
    CHECK_THROWS_WITH(firn::parse_pit(base + "2.5 20 30\n"),
                      ContainsSubstring("drops '2.5' is not a whole number"));
}
