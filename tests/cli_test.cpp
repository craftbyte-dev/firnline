#include "firnline/cli.hpp"

#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "args.hpp"
#include "firnline/table.hpp"

using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::StartsWith;

namespace {

struct Result {
    int status;
    std::string out;
    std::string err;
};

Result run(std::vector<std::string> words, const std::string& input = "") {
    std::istringstream in(input);
    std::ostringstream out;
    std::ostringstream err;
    int status = firn::cli::run(words, in, out, err);
    return {status, out.str(), err.str()};
}

const char* const small_pit = R"([site]
name = Ridge test
date = 2025-01-30
elevation = 2105
aspect = N
slope = 33
air = -4
hs = 90
[layers]
90 70 PP 1 F 70 D new snow
70 52 RG 0.5 1F 230 D
50 0 FC 1-1.5 4F 270 D
)";

}  // namespace

TEST_CASE("tables pad columns and drop trailing spaces", "[table]") {
    firn::Table t;
    t.column("top")
        .column("grain", firn::Table::Align::left)
        .column("note", firn::Table::Align::left);
    t.row({"165", "PP"});
    t.row({"20", "DHcp", "basal"});
    std::ostringstream out;
    t.print(out);
    CHECK(out.str() ==
          "  top  grain  note\n"
          "  -----------------\n"
          "  165  PP\n"
          "   20  DHcp   basal\n");
    CHECK(t.rows() == 2);
    CHECK_THROWS_AS(t.row({"1", "2", "3", "4"}), std::logic_error);
}

TEST_CASE("fixed numbers never print a negative zero", "[table]") {
    CHECK(firn::fixed(2.345, 1) == "2.3");
    CHECK(firn::fixed(-0.04, 1) == "0.0");
    CHECK(firn::fixed(-0.4, 0) == "0");
    CHECK(firn::fixed(-1.5, 1) == "-1.5");
    CHECK(firn::fixed_or_dash(std::nullopt, 1) == "-");
    CHECK(firn::fixed_or_dash(12.0, 0) == "12");
}

TEST_CASE("options are taken by name and the rest is left", "[args]") {
    firn::cli::Args a({"pit.txt", "--slope", "38", "--json", "--depth=40"});
    CHECK(a.number("slope") == 38.0);
    CHECK(a.option("depth") == "40");
    CHECK(a.flag("json"));
    CHECK_FALSE(a.flag("csv"));
    CHECK_FALSE(a.option("missing").has_value());
    CHECK(a.finish(1, 1) == std::vector<std::string>{"pit.txt"});
}

TEST_CASE("bad options are usage errors", "[args]") {
    using firn::cli::Args;
    using firn::cli::UsageError;
    CHECK_THROWS_AS(Args({"--slope"}).option("slope"), UsageError);
    CHECK_THROWS_AS(Args({"--slope="}).option("slope"), UsageError);
    CHECK_THROWS_AS(Args({"--slope", "steep"}).number("slope"), UsageError);
    CHECK_THROWS_AS(Args({"pit", "--colour"}).finish(1, 1), UsageError);
    CHECK_THROWS_AS(Args({}).finish(1, 1), UsageError);
    CHECK_THROWS_AS(Args({"a", "b"}).finish(1, 1), UsageError);
    CHECK(Args({"-", "-12"}).finish(2, 2).size() == 2);
}

TEST_CASE("no command prints the usage and fails", "[cli]") {
    auto r = run({});
    CHECK(r.status == 2);
    CHECK_THAT(r.err, StartsWith("usage: firnline COMMAND"));
    CHECK(r.out.empty());
}

TEST_CASE("help and version go to standard output", "[cli]") {
    auto help = run({"help"});
    CHECK(help.status == 0);
    CHECK_THAT(help.out, ContainsSubstring("profile"));
    auto version = run({"--version"});
    CHECK(version.status == 0);
    CHECK_THAT(version.out, StartsWith("firnline "));
}

TEST_CASE("an unknown command is named", "[cli]") {
    auto r = run({"stabilty"});
    CHECK(r.status == 2);
    CHECK_THAT(r.err, StartsWith("firnline: unknown command 'stabilty'"));
}

TEST_CASE("every command explains itself with --help", "[cli]") {
    auto r = run({"profile", "--help"});
    CHECK(r.status == 0);
    CHECK_THAT(r.out, StartsWith("usage: firnline profile [--json | --csv] PIT"));
}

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
          "3 layers, 2 cm in 1 gap not described\n");
}

TEST_CASE("problems in the pit file exit with status 1", "[cli]") {
    auto r = run({"profile", "-"}, "[layers]\n10 0 ZZ 1 F 100 D\n");
    CHECK(r.status == 1);
    CHECK(r.err == "firnline profile: line 2: unknown grain form 'ZZ'\n");
}

TEST_CASE("usage problems show the command's usage", "[cli]") {
    auto r = run({"profile"});
    CHECK(r.status == 2);
    CHECK(r.err ==
          "firnline profile: expected a file\nusage: firnline profile [--json | --csv] PIT\n");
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
    CHECK_THAT(r.out, ContainsSubstring("worst result: poor\n"));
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

TEST_CASE("help for a command describes its options", "[cli]") {
    auto r = run({"skier", "--help"});
    CHECK(r.status == 0);
    CHECK_THAT(r.out, StartsWith("usage: firnline skier [--slope DEG] [--penetration CM] PIT\n\n"));
    CHECK_THAT(r.out, ContainsSubstring("  --penetration CM"));
    for (const char* name : {"lemons", "load", "profile", "settle", "skier", "station",
                             "temperature", "tests", "thermal"}) {
        INFO(name);
        auto h = run({name, "--help"});
        CHECK(h.status == 0);
        CHECK(h.out.size() > 80);
        CHECK(h.out.back() == '\n');
    }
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

TEST_CASE("the station command sums each day", "[cli]") {
    std::string csv =
        "time,hs,ta,vw\n"
        "2025-02-10 06:00,100,-4,3\n2025-02-10 18:00,100,-3,3\n"
        "2025-02-11 06:00,112,-7,9\n2025-02-11 18:00,132,-8,10\n"
        "2025-02-12 06:00,131,-11,4\n";
    auto r = run({"station", "-"}, csv);
    REQUIRE(r.status == 0);
    CHECK_THAT(r.out, ContainsSubstring("  date         HS  HN24  density  water mm  TA min  TA "
                                        "max  wind  gust  drift h  drift kg/m  warm h\n"));
    CHECK_THAT(r.out, ContainsSubstring("  2025-02-11  132    32       71      22.6    -8.0    "
                                        "-7.0   9.5     -        6         487       0\n"));
    CHECK_THAT(r.out, ContainsSubstring("  2025-02-12  131     0        -       0.0   -11.0   "
                                        "-11.0   4.0     -        0           0       0\n"));
    CHECK_THAT(r.out, ContainsSubstring("5 records from 2025-02-10 06:00 to 2025-02-12 06:00\n"));
    CHECK_THAT(r.out, ContainsSubstring("new snow 32 cm holding 23 mm of water\n"));
    CHECK_THAT(r.out,
               ContainsSubstring("the wind could carry 487 kg of snow over each metre of ridge\n"));
    CHECK_THAT(
        r.out,
        ContainsSubstring(
            "most in three days: 32 cm up to 2025-02-11, enough to load slopes on its own\n"));
}

TEST_CASE("the station command reports a bad record and its line", "[cli]") {
    auto r = run({"station", "-"}, "time,hs\n2025-02-10 06:00,1O0\n");
    CHECK(r.status == 1);
    CHECK(r.err == "firnline station: line 2: '1O0' is not a number\n");
    CHECK(run({"station", "--drift-wind", "0", "-"}, "time\n").status == 2);
}

TEST_CASE("the runout command prints the alpha-beta reach", "[cli]") {
    std::string csv = "distance,elevation\n0,2000\n300,1790\n600,1617\n800,1583\n1500,1530\n";
    auto r = run({"runout", "-"}, csv);
    REQUIRE(r.status == 0);
    CHECK_THAT(r.out, StartsWith("beta point 600 m from the top at 1617 m, beta 32.6 deg\n"
                                 "alpha 29.8 deg by Norway (Lied and Bakkehoi, 1980)\n"));
    CHECK_THAT(r.out, ContainsSubstring("  alpha - 2 sd   25.2       900       1575        300\n"));
    CHECK_THAT(r.out, ContainsSubstring("  alpha          29.8       696       1601         96\n"));
    auto custom = run({"runout", "--fit", "1,0,1", "-"}, csv);
    CHECK_THAT(custom.out, ContainsSubstring("alpha 32.6 deg by alpha = 1 beta +0, sd 1\n"));
    CHECK(run({"runout", "--fit", "1,2", "-"}, csv).status == 2);
}

TEST_CASE("the pcm command prints speed and pressure down the path", "[cli]") {
    auto r = run({"pcm", "-"}, "distance,elevation\n0,1000\n300,790\n2000,790\n");
    REQUIRE(r.status == 0);
    CHECK_THAT(r.out, StartsWith("mu 0.25, M/D 1000 m, flow density 300 kg/m3\n\n"));
    CHECK_THAT(r.out,
               ContainsSubstring(
                   "       300        790       43.3         563.4  uproots mature forest\n"));
    CHECK_THAT(r.out, ContainsSubstring("stops 507 m from the top at 790 m\n"));
    CHECK(run({"pcm", "--mu", "2", "-"}, "").status == 2);
    CHECK(run({"pcm", "--md", "0", "-"}, "").status == 2);
    CHECK(run({"pcm", "--density", "1000", "-"}, "").status == 2);
}

TEST_CASE("the profile command writes JSON", "[cli]") {
    auto r = run({"profile", "--json", "-"}, small_pit);
    REQUIRE(r.status == 0);
    CHECK_THAT(r.out, StartsWith("{\n  \"site\": {\n    \"name\": \"Ridge test\",\n"));
    CHECK_THAT(r.out, ContainsSubstring("    \"observer\": null,\n"));
    CHECK_THAT(r.out, ContainsSubstring("    \"aspect\": 0,\n"));
    CHECK_THAT(r.out,
               ContainsSubstring("    \"hs\": 90,\n    \"measured\": \"from ground\"\n  },\n"));
    CHECK_THAT(r.out, ContainsSubstring("      \"grain\": \"FC\",\n      \"secondary\": null,\n"
                                        "      \"size\": {\n        \"smallest\": 1,\n"
                                        "        \"largest\": 1.5\n      },\n"));
    CHECK_THAT(r.out, ContainsSubstring("\"code\": \"4F\",\n        \"index\": 2\n"));
    CHECK_THAT(r.out, ContainsSubstring("      \"comment\": \"new snow\"\n"));
    CHECK_THAT(
        r.out,
        ContainsSubstring(
            "  \"gaps\": [\n    {\n      \"top\": 52,\n      \"bottom\": 50\n    }\n  ]\n}\n"));
}

TEST_CASE("the load command writes JSON", "[cli]") {
    auto r = run({"load", "--json", "-"}, small_pit);
    REQUIRE(r.status == 0);
    CHECK_THAT(r.out, ContainsSubstring("  \"slope\": 33,\n  \"swe\": 195,\n"));
    CHECK_THAT(r.out, ContainsSubstring("\"density_from\": \"weighed\""));
    CHECK_THAT(r.out, ContainsSubstring("\"swe_above_base\": 55.4"));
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

TEST_CASE("the chart command writes SVG to standard output or a file", "[cli]") {
    auto r = run({"chart", "--width", "800", "-"}, small_pit);
    REQUIRE(r.status == 0);
    CHECK_THAT(r.out, StartsWith("<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"800\""));
    auto path = (std::filesystem::temp_directory_path() / "firnline_chart_test.svg").string();
    auto f = run({"chart", "--out", path, "-"}, small_pit);
    CHECK(f.status == 0);
    CHECK(f.out == "wrote " + path + "\n");
    CHECK(std::filesystem::file_size(path) > 1000);
    std::filesystem::remove(path);
    CHECK(run({"chart", "--width", "100", "-"}, small_pit).status == 2);
    CHECK(run({"chart", "--height", "9000", "-"}, small_pit).status == 2);
}

TEST_CASE("the caaml command writes XML", "[cli]") {
    auto r = run({"caaml", "-"}, small_pit);
    REQUIRE(r.status == 0);
    CHECK_THAT(r.out, StartsWith("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"));
    CHECK_THAT(r.out, ContainsSubstring("<caaml:name>Ridge test</caaml:name>"));
    CHECK(run({"caaml", "--out", "no/such/dir/x.xml", "-"}, small_pit).status == 1);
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

TEST_CASE("tables can be written as comma separated values", "[cli]") {
    auto r = run({"profile", "--csv", "-"}, small_pit);
    REQUIRE(r.status == 0);
    CHECK(r.out ==
          "top,bottom,depth,grain,size,hand,density,water,comment\n"
          "90,70,0,PP,1,F,70,D,new snow\n"
          "70,52,20,RG,0.5,1F,230,D,\n"
          "50,0,40,FC,1-1.5,4F,270,D,\n");
    auto t = run({"temperature", "--csv", "-"},
                 std::string(small_pit) + "[temperatures]\n90 -9\n80 -7\n");
    CHECK(t.out == "height,depth,temp C,gradient C/m,note\n90,0,-9.0,,\n80,10,-7.0,20.0,strong\n");
    auto lemons = run({"lemons", "--csv", "-"}, small_pit);
    CHECK_THAT(lemons.out, StartsWith("depth,height,over,under,weak,lemons,flags\n20,70,PP,RG,over,"
                                      "3 of 6,\"soft, hardness change, skier depth\"\n"));
}

TEST_CASE("an empty table in CSV is its header alone", "[cli]") {
    auto r = run({"tests", "--csv", "-"}, small_pit);
    CHECK(r.status == 0);
    CHECK(r.out == "result,depth,height,layer,rating,why\n");
}

TEST_CASE("formats a command does not offer are refused", "[cli]") {
    auto both = run({"load", "--json", "--csv", "-"}, small_pit);
    CHECK(both.status == 2);
    CHECK_THAT(both.err, ContainsSubstring("--json and --csv cannot be given together"));
    auto json = run({"lemons", "--json", "-"}, small_pit);
    CHECK(json.status == 2);
    CHECK_THAT(json.err, ContainsSubstring("--json is not offered here"));
    CHECK(run({"stability", "--csv", "-"}, small_pit).status == 2);
}

TEST_CASE("cells that need quoting are quoted", "[table]") {
    firn::Table t;
    t.column("a").column("b");
    t.row({"say \"hi\"", " padded"});
    std::ostringstream out;
    t.print_csv(out);
    CHECK(out.str() == "a,b\n\"say \"\"hi\"\"\",\" padded\"\n");
}
