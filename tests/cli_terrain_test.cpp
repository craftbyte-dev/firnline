// The commands that read avalanche paths and weather station records.

#include <string>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "cli_support.hpp"

using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::StartsWith;
using firn::testing::run;
using firn::testing::small_pit;

TEST_CASE("the station command sums each day", "[cli]") {
    std::string csv =
        "time,hs,ta,vw\n"
        "2025-02-10 06:00,100,-4,3\n2025-02-10 18:00,100,-3,3\n"
        "2025-02-11 06:00,112,-7,9\n2025-02-11 18:00,132,-8,10\n"
        "2025-02-12 06:00,131,-11,4\n";
    auto r = run({"station", "-"}, csv);
    REQUIRE(r.status == 0);
    CHECK_THAT(r.out,
               ContainsSubstring("  date         HS  HN24  density  water mm  TA min  TA "
                                 "max  wind  gust  drift h  drift kg/m  warm h       settled\n"));
    CHECK_THAT(r.out,
               ContainsSubstring("  2025-02-11  132    32       71      22.6    -8.0    "
                                 "-7.0   9.5     -        6         487       0             -\n"));
    CHECK_THAT(r.out,
               ContainsSubstring("  2025-02-12  131     0        -       0.0   -11.0   "
                                 "-11.0   4.0     -        0           0       0             -\n"));
    CHECK_THAT(r.out,
               ContainsSubstring("-3.0   3.0     -        0           0       0  0.0 cm, 0.0%\n"));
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

TEST_CASE("the station command cleans spikes, reports outages and writes JSON", "[cli]") {
    std::string csv =
        "time,hs\n2025-02-10 06:00,100\n2025-02-10 07:00,140\n2025-02-10 08:00,100\n"
        "2025-02-10 09:00,100\n2025-02-10 18:00,104\n2025-02-10 19:00,104\n";
    auto r = run({"station", "-"}, csv);
    REQUIRE(r.status == 0);
    CHECK_THAT(r.out, ContainsSubstring(
                          "took out 1 snow height reading that jumped and came straight back\n"));
    CHECK_THAT(r.out, ContainsSubstring("no records from 2025-02-10 09:00 to 2025-02-10 18:00\n"));
    CHECK_THAT(r.out, ContainsSubstring("new snow 4 cm"));
    auto j = run({"station", "--json", "-"}, csv);
    CHECK_THAT(j.out, ContainsSubstring("  \"records\": 6,\n  \"spikes_removed\": 1,\n"));
    CHECK_THAT(
        j.out,
        ContainsSubstring(
            "      \"date\": \"2025-02-10\",\n      \"hs\": 104,\n      \"new_snow\": 4,\n"));
    CHECK_THAT(j.out, ContainsSubstring("\"from\": \"2025-02-10 09:00\""));
    CHECK(run({"station", "--spike", "0", "-"}, csv).status == 2);
}

TEST_CASE("the station command names the day the pack settled most", "[cli]") {
    auto r = run({"station", "-"},
                 "time,hs\n2025-02-10 06:00,100\n2025-02-10 18:00,98\n2025-02-11 06:00,98\n"
                 "2025-02-11 18:00,95\n");
    CHECK_THAT(r.out, ContainsSubstring(
                          "the pack settled most on 2025-02-11: 3.0 cm, 3.1% of its height\n"));
    auto flat = run({"station", "-"}, "time,hs\n2025-02-10 06:00,100\n2025-02-10 18:00,100\n");
    CHECK_FALSE(flat.out.find("settled most") != std::string::npos);
}
