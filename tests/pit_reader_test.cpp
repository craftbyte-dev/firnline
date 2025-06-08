#include "firnline/pit_reader.hpp"

#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "firnline/error.hpp"

using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::WithinAbs;
using firn::parse_pit;

namespace {

const char* const marmottes = R"(# Test pit on the north east shoulder
[site]
name = Col des Marmottes
date = 2025-02-11 10:40
observer = MR
elevation = 2380
aspect = NE
slope = 36
air = -6.5
hs = 165

[layers]
# top bottom grain size hardness density wetness comment
165 158 PP     1     F    65  D
158 141 DF     0.5-1 4F   120 D
141 138 SHsu   4-6   F-   -   D   buried surface hoar   from 2 Feb
138 110 RG     0.5   1F   240 D
110 60  FC/RG  1-1.5 4F+  -   D
60  0   DHcp   2-3   1F-P 290 M

[temperatures]
165 -9.0
150 -7.4
100 -3.8
0   -0.2
)";

std::string expect_error(const std::string& text) {
    try {
        parse_pit(text);
    } catch (const firn::InputError& e) {
        return e.what();
    }
    return "no error";
}

}  // namespace

TEST_CASE("a pit file gives its site, layers and temperatures", "[reader]") {
    auto p = parse_pit(marmottes);
    CHECK(p.site().name == "Col des Marmottes");
    CHECK(p.site().date == "2025-02-11 10:40");
    CHECK(p.site().observer == "MR");
    CHECK(p.site().elevation == 2380);
    CHECK(p.site().aspect == 45);
    CHECK(p.site().slope == 36);
    CHECK(p.site().air_temperature == -6.5);
    CHECK(p.height() == 165);
    CHECK(p.layers().size() == 6);
    CHECK(p.temperatures().size() == 4);
}

TEST_CASE("layer columns read in order with dashes left unrecorded", "[reader]") {
    auto p = parse_pit(marmottes);
    const auto& sh = p.layers()[2];
    CHECK(sh.top == 141);
    CHECK(sh.bottom == 138);
    CHECK(sh.form.code() == "SHsu");
    CHECK(sh.size->largest == 6);
    CHECK(sh.hardness->code() == "F-");
    CHECK_FALSE(sh.density.has_value());
    CHECK(sh.comment == "buried surface hoar   from 2 Feb");
    const auto& mixed = p.layers()[4];
    CHECK(mixed.grain_code() == "FC/RG");
    CHECK(p.layers()[5].hardness->code() == "1F-P");
    CHECK(p.layers()[5].wetness.code() == "M");
}

TEST_CASE("without an hs line the snow height is the highest layer top", "[reader]") {
    auto p = parse_pit("[layers]\n80 40 RG 1 1F 250 D\n40 0 FC 1 4F 260 D\n");
    CHECK(p.height() == 80);
    CHECK(p.site().name.empty());
    CHECK_FALSE(p.site().slope.has_value());
}

TEST_CASE("errors name the line they were found on", "[reader]") {
    CHECK(expect_error("[site]\nname = x\n[layers]\n80 40 XX 1 1F 250 D\n") ==
          "line 4: unknown grain form 'XX'");
    CHECK(expect_error("[layers]\n80 40 RG 1 1Q 250 D\n") == "line 2: unknown hand hardness '1Q'");
    CHECK(expect_error("[site]\naspect = up\n") ==
          "line 2: aspect 'up' is neither a compass point nor degrees from 0 to 360");
    CHECK(expect_error("[layers]\n80 forty RG 1 1F 250 D\n") ==
          "line 2: bottom 'forty' is not a number");
}

TEST_CASE("the reader refuses what it does not know", "[reader]") {
    CHECK_THAT(expect_error("[snow]\n"), ContainsSubstring("unknown section [snow]"));
    CHECK_THAT(expect_error("[site]\naltitude = 2000\n"),
               ContainsSubstring("unknown key 'altitude'"));
    CHECK_THAT(expect_error("name = x\n"), ContainsSubstring("expected a section"));
    CHECK_THAT(expect_error("[site]\nname\n"), ContainsSubstring("expected 'key = value'"));
    CHECK_THAT(expect_error("[site]\nname =\n"), ContainsSubstring("'name' has no value"));
    CHECK_THAT(expect_error("[site]\nslope = 95\n"), ContainsSubstring("slope must be"));
    CHECK_THAT(expect_error("[layers]\n80 40 RG 1 1F\n"), ContainsSubstring("a layer needs"));
    CHECK_THAT(expect_error("[layers]\n80 40 RG 1 1F 950 D\n"),
               ContainsSubstring("density must lie"));
    CHECK_THAT(expect_error("[layers]\n80 40 RG/FC/DH 1 1F 250 D\n"),
               ContainsSubstring("at most a primary"));
    CHECK_THAT(expect_error("[temperatures]\n50\n"), ContainsSubstring("a height and a"));
    CHECK(expect_error("[site]\nname = empty\n") == "the pit file has no layers");
}

TEST_CASE("problems with the pit as a whole come through the profile", "[reader]") {
    CHECK_THAT(expect_error("[site]\nhs = 50\n[layers]\n80 40 RG 1 1F 250 D\n"),
               ContainsSubstring("outside the snowpack"));
}

TEST_CASE("pit files from disk may carry a byte order mark and CRLF endings", "[reader]") {
    auto path = std::filesystem::temp_directory_path() / "firnline_reader_test.pit";
    {
        std::ofstream out(path, std::ios::binary);
        out << static_cast<char>(0xEF) << static_cast<char>(0xBB) << static_cast<char>(0xBF);
        out << "[site]\r\nname = Windows pit\r\n[layers]\r\n50 0 RG 1 1F 250 D\r\n";
    }
    auto p = firn::read_pit_file(path);
    std::filesystem::remove(path);
    CHECK(p.site().name == "Windows pit");
    CHECK(p.layers().size() == 1);
    CHECK(p.layers()[0].wetness.code() == "D");
}

TEST_CASE("a missing pit file is an input error", "[reader]") {
    CHECK_THROWS_AS(firn::read_pit_file("no/such/pit/file.pit"), firn::InputError);
}

TEST_CASE("pit files read from streams", "[reader]") {
    std::istringstream in("[layers]\n30 0 MFcr 1-2 K 400 W\n");
    auto p = firn::read_pit(in);
    CHECK(p.layers()[0].form.name() == "melt freeze crust");
    CHECK(p.layers()[0].wetness.is_dry() == false);
}

TEST_CASE("pits measured from the surface read as depths", "[reader]") {
    auto p = parse_pit(R"([site]
hs = 120
measured = from surface
[layers]
0  20  PP 1 F  80  D
20 55  RG 1 1F 230 D
55 120 FC 2 4F 260 D
[temperatures]
0   -9
100 -2
[tests]
ECTP12 down 55
)");
    REQUIRE(p.layers().size() == 3);
    CHECK(p.layers()[0].top == 120);
    CHECK(p.layers()[0].bottom == 100);
    CHECK(p.layers()[2].top == 65);
    CHECK(p.layers()[2].bottom == 0);
    CHECK(p.temperatures()[0].height == 120);
    CHECK(p.temperatures()[1].height == 20);
    CHECK(p.tests()[0].height == 65.0);
    CHECK(p.layer_at(65)->form.code() == "FC");
    CHECK(p.site().measured_from_surface);
    CHECK_FALSE(parse_pit(marmottes).site().measured_from_surface);
}

TEST_CASE("a pit measured from the surface must say how deep the snow is", "[reader]") {
    CHECK(expect_error("[site]\nmeasured = from surface\n[layers]\n0 20 PP 1 F 80 D\n") ==
          "a pit measured from the surface needs its hs");
    CHECK(expect_error("[site]\nmeasured = sideways\n") ==
          "line 2: measured is 'from ground' or 'from surface'");
}

TEST_CASE("a layer written bottom first from the surface is still refused", "[reader]") {
    CHECK_THAT(
        expect_error("[site]\nhs = 50\nmeasured = from surface\n[layers]\n20 0 PP 1 F 80 D\n"),
        ContainsSubstring("has its top at or below its bottom"));
}

TEST_CASE("imperial pits are turned into metric as they are read", "[reader]") {
    auto p = parse_pit(R"([site]
units = imperial
elevation = 8000
air = 14
hs = 50
[layers]
50 40 PP 1 F 80 D
40 0 FC 2 4F 250 D
[temperatures]
50 5
0 32
[tests]
ECTP12 down 10
PST 12/40 End down 10
[ram]
0 0 4
3 8 10
)");
    CHECK_THAT(*p.site().elevation, WithinAbs(2438.4, 1e-9));
    CHECK_THAT(*p.site().air_temperature, WithinAbs(-10, 1e-9));
    CHECK_THAT(p.height(), WithinAbs(127, 1e-9));
    CHECK_THAT(p.layers()[0].bottom, WithinAbs(101.6, 1e-9));
    CHECK_THAT(p.temperatures()[0].celsius, WithinAbs(-15, 1e-9));
    CHECK_THAT(p.temperatures()[1].celsius, WithinAbs(0, 1e-9));
    CHECK_THAT(*p.tests()[0].height, WithinAbs(101.6, 1e-9));
    CHECK_THAT(*p.tests()[1].column_cm, WithinAbs(101.6, 1e-9));
    CHECK_THAT(p.ram()->steps[1].fall_cm, WithinAbs(20.32, 1e-9));
    CHECK(p.layers()[0].size->largest == 1);
    CHECK(p.layers()[1].density == 250);
}

TEST_CASE("imperial pits may also be measured from the surface", "[reader]") {
    auto p = parse_pit(
        "[site]\nunits = imperial\nmeasured = from surface\nhs = 40\n[layers]\n"
        "0 10 PP 1 F 80 D\n10 40 FC 2 4F 250 D\n");
    CHECK_THAT(p.layers()[1].top, WithinAbs(76.2, 1e-9));
    CHECK(p.layers()[1].bottom == 0);
    CHECK(expect_error("[site]\nunits = furlongs\n") == "line 2: units are 'metric' or 'imperial'");
}

TEST_CASE("the weather at the pit is read with the site", "[reader]") {
    auto p = parse_pit(
        "[site]\nsky = OVC\nprecipitation = S2\nwind = S w\n[layers]\n50 0 RG 1 1F 250 D\n");
    CHECK(p.site().sky == "OVC");
    CHECK(p.site().precipitation == "S2");
    CHECK(p.site().wind == "S W");
    CHECK(expect_error("[site]\nsky = grey\n") ==
          "line 2: sky 'grey' is not one of CLR, FEW, SCT, BKN, OVC, X");
}
