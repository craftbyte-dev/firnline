// The commands that read a pit and print what it says.

#include <filesystem>
#include <fstream>
#include <string>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "cli_support.hpp"

using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::StartsWith;
using firn::testing::run;
using firn::testing::small_pit;

TEST_CASE("the profile command prints the site and every layer", "[cli]") {
    auto r = run({"profile", "-"}, small_pit);
    REQUIRE(r.status == 0);
    CHECK(r.out ==
          "Ridge test, 2025-01-30\n"
          "elevation 2105 m, aspect N, slope 33 deg, air -4.0 C, snow height 90 cm\n"
          "\n"
          "  top  bottom  depth  grain  size   hand  density  water  comment\n"
          "  ----------------------------------------------------------------\n"
          "   90      70      0  PP     1      F          70  D      new snow\n"
          "   70      52     20  RG     0.5    1F        230  D\n"
          "   50       0     40  FC     1-1.5  4F        270  D\n"
          "\n"
          "3 layers, 2 cm in 1 gap not described\n"
          "water 195 mm, bulk density 217 kg/m3, 88 cm weighed\n"
          "persistent grains 50 cm, 56% of the pack, the deepest from 40 cm; 0 crusts\n");
}

TEST_CASE("the load command weighs each layer", "[cli]") {
    auto r = run({"load", "-"}, small_pit);
    REQUIRE(r.status == 0);
    CHECK_THAT(r.out,
               ContainsSubstring(
                   "  top  bottom  density  from     swe mm  above mm  normal kPa  shear kPa\n"));
    CHECK_THAT(r.out,
               ContainsSubstring(
                   "   70      52      230  weighed    41.4      55.4        0.46       0.30\n"));
    CHECK_THAT(r.out, ContainsSubstring(
                          "water equivalent 195 mm, bulk density 217 kg/m3, slope 33 deg\n"));
}

TEST_CASE("the load command takes the slope from the command line", "[cli]") {
    auto r = run({"load", "--slope", "0", "-"}, small_pit);
    REQUIRE(r.status == 0);
    CHECK_THAT(r.out, ContainsSubstring("slope 0 deg"));
    auto bad = run({"load", "--slope", "95", "-"}, small_pit);
    CHECK(bad.status == 2);
    CHECK_THAT(bad.err, ContainsSubstring("--slope must be from 0 to below 90 degrees"));
}

TEST_CASE("the temperature command flags strong gradients", "[cli]") {
    std::string pit = std::string(small_pit) + "[temperatures]\n90 -12\n80 -9\n50 -6\n0 -1\n";
    auto r = run({"temperature", "-"}, pit);
    REQUIRE(r.status == 0);
    CHECK_THAT(r.out, ContainsSubstring("  height  depth  temp C  gradient C/m\n"));
    CHECK_THAT(r.out, ContainsSubstring("      90      0   -12.0\n"));
    CHECK_THAT(r.out, ContainsSubstring("      80     10    -9.0          30.0  strong\n"));
    CHECK_THAT(r.out, ContainsSubstring("       0     90    -1.0          10.0  strong\n"));
    CHECK_THAT(r.out, ContainsSubstring("near surface: 30.0 C/m from 90 to 80 cm, strong enough"));
    CHECK_THAT(r.out, ContainsSubstring(
                          "cold content 1865 kJ/m2, as much as 5.6 mm of meltwater refreezing\n"));
}

TEST_CASE("the temperature command says when there are no readings", "[cli]") {
    auto r = run({"temperature", "-"}, small_pit);
    REQUIRE(r.status == 0);
    CHECK_THAT(r.out, ContainsSubstring("no snow temperatures were recorded"));
}

TEST_CASE("the tests command rates each result and names the layer", "[cli]") {
    std::string pit = std::string(small_pit) + "[tests]\nECTP11 down 40\nCT14 RP down 40\nCTN\n";
    auto r = run({"tests", "-"}, pit);
    REQUIRE(r.status == 0);
    CHECK_THAT(r.out,
               ContainsSubstring("  result   depth  height  layer  rating            why\n"));
    CHECK_THAT(r.out, ContainsSubstring("  ECTP11      40      50  FC     poor, propagates  "
                                        "crossed the column within 21 taps\n"));
    CHECK_THAT(r.out,
               ContainsSubstring(
                   "  CT14 RP     40      50  FC     good              resistant fracture\n"));
    CHECK_THAT(r.out, ContainsSubstring(
                          "  CTN          -       -  -      good              no fracture\n"));
    CHECK_THAT(r.out, ContainsSubstring(
                          "worst result: poor\nfailed on FC at 40 cm deep: ECTP11, CT14 RP\n"));
}

TEST_CASE("the tests command says when there are none", "[cli]") {
    auto r = run({"tests", "-"}, small_pit);
    REQUIRE(r.status == 0);
    CHECK_THAT(r.out, ContainsSubstring("no stability tests were recorded"));
}

TEST_CASE("the lemons command marks critical interfaces", "[cli]") {
    auto r = run({"lemons", "-"}, R"([layers]
120 95 PP 1 F 80 D
95 70 RG 0.5 1F 220 D
70 68 SHsu 3-5 F 150 D
68 0 FC 1-1.5 4F 250 D
)");
    REQUIRE(r.status == 0);
    CHECK_THAT(r.out, ContainsSubstring("  depth  height  over  under  weak   lemons    flags\n"));
    CHECK_THAT(
        r.out,
        ContainsSubstring(
            "     25      95  PP    RG     over   3 of 6    soft, hardness change, skier depth\n"));
    CHECK_THAT(r.out, ContainsSubstring("     50      70  RG    SHsu   under  6 of 6 !"));
    CHECK_THAT(r.out, ContainsSubstring(
                          "most lemons: 6 at 50 cm deep, a structural weakness worth testing\n"));
}

TEST_CASE("the lemons command needs touching layers", "[cli]") {
    auto r = run({"lemons", "-"}, "[layers]\n100 60 RG 1 1F 220 D\n55 0 FC 2 4F 250 D\n");
    REQUIRE(r.status == 0);
    CHECK_THAT(r.out, ContainsSubstring("no two layers touch"));
}

TEST_CASE("the skier command prints SK38 at each shear frame test", "[cli]") {
    auto r = run({"skier", "-"}, R"([site]
slope = 35
hs = 100
[layers]
100 60 RG 1 1F 200 D
60 0 FC 1 4F 250 D
[tests]
SF 0.80 down 40
)");
    REQUIRE(r.status == 0);
    CHECK_THAT(r.out,
               ContainsSubstring("  depth  strength kPa  slab kPa  skier kPa  natural  SK38\n"));
    CHECK_THAT(r.out, ContainsSubstring("     40          0.52      0.48       0.48     1.16  0.54 "
                                        " a skier can overload it\n"));
    CHECK_THAT(r.out, ContainsSubstring("natural is on 35 deg"));
}

TEST_CASE("the skier command refuses a negative penetration", "[cli]") {
    auto r = run({"skier", "--penetration", "-5", "-"}, small_pit);
    CHECK(r.status == 2);
    CHECK_THAT(r.err, ContainsSubstring("--penetration cannot be negative"));
    auto none = run({"skier", "-"}, small_pit);
    CHECK_THAT(none.out, ContainsSubstring("no shear frame tests"));
}

TEST_CASE("the thermal command runs a day of cooling", "[cli]") {
    std::string pit = std::string(small_pit) + "[temperatures]\n90 -4\n0 -1\n";
    auto r = run({"thermal", "--surface", "-16", "--swing", "6", "-"}, pit);
    REQUIRE(r.status == 0);
    CHECK_THAT(r.out, ContainsSubstring(
                          "surface -16.0 C with a daily swing of 6.0 C for 24 hours from 12:00"));
    CHECK_THAT(r.out, ContainsSubstring("  height  depth  start C  end C  strongest C/m\n"));
    CHECK_THAT(r.out, ContainsSubstring("      90      0     -4.0  -16.0"));
    CHECK_THAT(r.out, ContainsSubstring("facets"));
    CHECK_THAT(r.out, ContainsSubstring("       0     90     -1.0   -1.0"));
    CHECK_THAT(r.out, ContainsSubstring("at the end, cooled by the surface\n"));
}

TEST_CASE("the thermal command checks its options", "[cli]") {
    CHECK(run({"thermal", "--swing", "-1", "-"}, small_pit).status == 2);
    CHECK(run({"thermal", "--hours", "0", "-"}, small_pit).status == 2);
    CHECK(run({"thermal", "--start", "24", "-"}, small_pit).status == 2);
    auto warm = run({"thermal", "--surface", "2", "-"}, small_pit);
    CHECK(warm.status == 2);
    CHECK_THAT(warm.err, ContainsSubstring("--surface must be at or below 0 C"));
}

TEST_CASE("the settle command shows each layer before and after", "[cli]") {
    auto r = run({"settle", "--hours", "24", "--temperature", "-5", "-"}, small_pit);
    REQUIRE(r.status == 0);
    CHECK_THAT(r.out,
               ContainsSubstring("  grain  top  after  thick  after  density  after  settled\n"));
    CHECK_THAT(r.out,
               ContainsSubstring("  PP      90   80.0   20.0   13.7       70    103      32%\n"));
    CHECK_THAT(r.out, ContainsSubstring("after 24 hours the surface falls"));
    CHECK(run({"settle", "--temperature", "3", "-"}, small_pit).status == 2);
    CHECK(run({"settle", "--hours", "-1", "-"}, small_pit).status == 2);
}

TEST_CASE("the check command exits with 3 when it finds something", "[cli]") {
    auto r = run({"check", "-"}, small_pit);
    CHECK(r.status == 3);
    CHECK(r.out == "-: no layer describes 52 to 50 cm\n1 thing to look at\n");
    auto clean = run({"check", "-"}, "[layers]\n50 0 RG 1 1F 250 D\n");
    CHECK(clean.status == 0);
    CHECK(clean.out == "-: ok\n");
}

TEST_CASE("the check command reports a pit it cannot read and goes on", "[cli]") {
    auto r = run({"check", "no/such/pit.pit", "-"}, "[layers]\n50 0 RG 1 1F 250 D\n");
    CHECK(r.status == 1);
    CHECK(r.out == "no/such/pit.pit: cannot be read: cannot open no/such/pit.pit\n-: ok\n");
}

TEST_CASE("the ram command sets ram hardness beside the recorded one", "[cli]") {
    std::string pit = std::string(small_pit) + "[ram]\n0 0 10\n3 20 22\n6 40 40\n";
    auto r = run({"ram", "-"}, pit);
    REQUIRE(r.status == 0);
    CHECK_THAT(r.out, ContainsSubstring("  from  to  resistance N  hand  recorded\n"));
    CHECK_THAT(r.out, ContainsSubstring("     0  10            20  F     F PP\n"));
    CHECK_THAT(r.out, ContainsSubstring("    10  22            69  4F-   F PP\n"
                                        "    22  40           150  4F+   1F RG\n"));
    auto none = run({"ram", "-"}, small_pit);
    CHECK_THAT(none.out, ContainsSubstring("no ram profile was recorded"));
}

TEST_CASE("the stability command gives one rating with its reasons", "[cli]") {
    std::string pit = std::string(small_pit) + "[tests]\nECTP11 down 40\n";
    auto r = run({"stability", "-"}, pit);
    REQUIRE(r.status == 0);
    CHECK_THAT(r.out,
               ContainsSubstring(
                   "stability: poor\n  ECTP11 is poor: crossed the column within 21 taps\n"));
    CHECK_THAT(r.out,
               ContainsSubstring("weakest interface: 20 cm deep, 3 of 6 lemons, PP over RG\n"));
    CHECK_THAT(r.out, ContainsSubstring("propagation: a test showed a fracture able to run\n"));
    auto j = run({"stability", "--json", "-"}, pit);
    CHECK_THAT(j.out, ContainsSubstring("  \"rating\": \"poor\",\n  \"propagation\": true,\n"));
    CHECK_THAT(j.out, ContainsSubstring("\"lemons\": 3,"));
}

TEST_CASE("the track command follows a layer through pits on disk", "[cli]") {
    auto dir = std::filesystem::temp_directory_path();
    auto write = [&](const char* name, const char* text) {
        auto path = (dir / name).string();
        std::ofstream(path, std::ios::binary) << text;
        return path;
    };
    auto a = write("firnline_track_a.pit",
                   "[site]\ndate = 2025-02-03\n[layers]\n100 90 PP 1 F 80 D\n90 88 SH 5 F - D\n"
                   "88 0 RG 1 1F 250 D\n");
    auto b = write("firnline_track_b.pit",
                   "[site]\ndate = 2025-02-10\n[layers]\n130 89 RG 1 4F 150 D\n89 87 SH 5 F - D\n"
                   "87 0 RG 1 1F 250 D\n[tests]\nECTP14 down 41\n");
    auto r = run({"track", a, b});
    std::filesystem::remove(a);
    std::filesystem::remove(b);
    REQUIRE(r.status == 0);
    CHECK_THAT(r.out, StartsWith("SH from 10 cm deep in the first pit\n"));
    CHECK_THAT(r.out, ContainsSubstring(
                          "  2025-02-10     41      89  SH     5     F          5  ECTP14\n"));
    CHECK(run({"track", a}).status == 2);
}

TEST_CASE("the size command weighs the slab and names its size", "[cli]") {
    auto r = run({"size", "--depth", "40", "--width", "50", "--length", "80", "-"}, small_pit);
    REQUIRE(r.status == 0);
    CHECK_THAT(r.out, ContainsSubstring("slab above 40 cm: 60 kg/m2 of snow\n"));
    CHECK_THAT(r.out, ContainsSubstring("released area 50 by 80 m: 4000 m2\n"));
    CHECK_THAT(r.out, ContainsSubstring("mass 240 t, size 2.5: could bury and destroy a car"));
    CHECK(run({"size", "--depth", "40", "-"}, small_pit).status == 2);
    CHECK(run({"size", "--depth", "400", "--width", "5", "--length", "5", "-"}, small_pit).status ==
          2);
    CHECK(run({"size", "--depth", "40", "--width", "0", "--length", "5", "-"}, small_pit).status ==
          2);
}

TEST_CASE("the wet command finds water and barriers", "[cli]") {
    auto r =
        run({"wet", "-"},
            "[layers]\n100 80 RG 0.5 1F 300 W\n80 0 MF 2 P 400 D\n[temperatures]\n100 0\n0 0\n");
    REQUIRE(r.status == 0);
    CHECK_THAT(r.out, ContainsSubstring("  top  bottom  grain  water    mm\n"));
    CHECK_THAT(r.out, ContainsSubstring("  100      80  RG     W      11.0\n"));
    CHECK_THAT(r.out, ContainsSubstring("wet from the surface down to 20 cm\n"));
    CHECK_THAT(r.out,
               ContainsSubstring(
                   "capillary barrier 20 cm deep: RG over MF, with water already above it\n"));
    CHECK_THAT(r.out, ContainsSubstring("the pack is isothermal"));
    auto dry = run({"wet", "-"}, small_pit);
    CHECK_THAT(dry.out, ContainsSubstring("every layer is dry\n"));
}

TEST_CASE("the wet command says how much meltwater the pack could still freeze", "[cli]") {
    auto r = run({"wet", "-"}, "[layers]\n100 0 RG 0.5 1F 300 M\n[temperatures]\n100 -4\n0 0\n");
    CHECK_THAT(r.out, ContainsSubstring("the pack is still below freezing in places\n"));
    CHECK_THAT(r.out, ContainsSubstring(
                          "3.8 mm of meltwater would have to refreeze before it is all at 0 C\n"));
}

TEST_CASE("the heading carries the weather at the pit", "[cli]") {
    auto r = run({"profile", "-"},
                 "[site]\nsky = CLR\nwind = L N\nhs = 50\n[layers]\n50 0 RG 1 1F 250 D\n");
    CHECK_THAT(r.out, ContainsSubstring("snow height 50 cm, sky CLR, wind L N\n"));
}

TEST_CASE("the ram command marks steps that disagree with the hardness", "[cli]") {
    std::string pit =
        "[layers]\n100 90 RG 1 4F 200 D\n90 0 RG 1 4F 250 D\n[ram]\n2 20 10\n5 40 14\n";
    auto r = run({"ram", "-"}, pit);
    CHECK_THAT(r.out, ContainsSubstring("    10  14           510  P     4F RG     disagrees\n"));
    auto j = run({"ram", "--json", "-"}, pit);
    CHECK_THAT(j.out, ContainsSubstring("      \"hand\": \"P\",\n      \"recorded\": \"4F\",\n"
                                        "      \"disagrees\": true\n"));
    auto none = run({"ram", "--json", "-"}, small_pit);
    CHECK_THAT(none.out, ContainsSubstring("  \"steps\": []\n"));
}

TEST_CASE("the check command reports short saw columns and temperature jumps", "[cli]") {
    auto r = run({"check", "-"},
                 "[layers]\n200 0 RG 1 1F 250 D\n[temperatures]\n200 -8\n150 -6\n"
                 "145 -0.5\n0 -1\n[tests]\nPST 40/110 End down 130\n");
    CHECK(r.status == 3);
    CHECK_THAT(r.out, ContainsSubstring("-: snow temperatures change by 110 C/m"));
    CHECK_THAT(r.out, ContainsSubstring(
                          "-: the PST 40/110 End column is shorter than the 130 cm the failure"));
    CHECK_THAT(r.out, ContainsSubstring("2 things to look at\n"));
}
