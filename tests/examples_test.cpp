// Every command over the worked examples, so the examples stay readable and the commands keep
// agreeing with them.

#include <filesystem>
#include <string>
#include <vector>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "cli_support.hpp"
#include "firnline/check.hpp"
#include "firnline/pit_reader.hpp"

using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::StartsWith;
using firn::testing::run;

namespace {

const std::filesystem::path examples = FIRNLINE_EXAMPLES;

std::string example(const char* name) {
    return (examples / name).string();
}

std::vector<std::string> pits() {
    std::vector<std::string> out;
    for (const auto& entry : std::filesystem::recursive_directory_iterator(examples)) {
        if (entry.path().extension() == ".pit") {
            out.push_back(entry.path().string());
        }
    }
    return out;
}

}  // namespace

TEST_CASE("every example pit reads and has nothing to check", "[examples]") {
    auto all = pits();
    REQUIRE(all.size() >= 6);
    for (const auto& pit : all) {
        INFO(pit);
        auto p = firn::read_pit_file(pit);
        CHECK(firn::check_profile(p).empty());
    }
}

TEST_CASE("every pit command runs over every example pit", "[examples]") {
    const std::vector<std::vector<std::string>> commands{{"profile"},
                                                         {"profile", "--json"},
                                                         {"profile", "--csv"},
                                                         {"load"},
                                                         {"temperature"},
                                                         {"tests"},
                                                         {"tests", "--json"},
                                                         {"lemons"},
                                                         {"skier"},
                                                         {"stability"},
                                                         {"settle"},
                                                         {"thermal"},
                                                         {"ram"},
                                                         {"wet"},
                                                         {"chart"},
                                                         {"caaml"},
                                                         {"check"}};
    for (const auto& pit : pits()) {
        for (auto words : commands) {
            INFO(pit << " " << words[0]);
            words.push_back(pit);
            auto r = run(words);
            CHECK(r.status == 0);
            CHECK(r.err.empty());
            CHECK_FALSE(r.out.empty());
        }
    }
}

TEST_CASE("the Combe Noire pit shows its buried surface hoar", "[examples]") {
    auto r = run({"stability", example("combe-noire.pit")});
    CHECK_THAT(r.out, ContainsSubstring("stability: poor\n"));
    CHECK_THAT(r.out,
               ContainsSubstring("weakest interface: 43 cm deep, 6 of 6 lemons, RGwp over SHsu"));
    auto size = run(
        {"size", "--depth", "43", "--width", "80", "--length", "120", example("combe-noire.pit")});
    CHECK_THAT(size.out, ContainsSubstring("size 3.0"));
}

TEST_CASE("the imperial and surface measured examples read as metric heights", "[examples]") {
    auto basin = firn::read_pit_file(example("powder-basin-imperial.pit"));
    CHECK(basin.height() > 157);
    CHECK(basin.height() < 158);
    auto lynx = firn::read_pit_file(example("lynx-ridge.pit"));
    CHECK(lynx.site().measured_from_surface);
    CHECK(lynx.layers().front().top == 118);
}

TEST_CASE("the season of pits follows the surface hoar", "[examples]") {
    auto r = run({"track", example("season/2025-02-03.pit"), example("season/2025-02-12.pit"),
                  example("season/2025-02-26.pit")});
    REQUIRE(r.status == 0);
    CHECK_THAT(r.out, ContainsSubstring("SHsu from 12 cm deep in the first pit\n"));
    CHECK_THAT(r.out, ContainsSubstring("DHcp from 80 cm deep in the first pit\n"));
}

TEST_CASE("the station and path examples run", "[examples]") {
    auto station = run({"station", example("combe-noire-station.csv")});
    CHECK(station.status == 0);
    CHECK_THAT(station.out,
               ContainsSubstring("120 records from 2025-02-10 00:00 to 2025-02-14 23:00"));
    auto runout = run({"runout", example("grand-couloir-path.csv")});
    CHECK_THAT(runout.out, ContainsSubstring("beta point 1400 m from the top"));
    auto pcm = run({"pcm", example("grand-couloir-path.csv")});
    CHECK_THAT(pcm.out, ContainsSubstring("stops "));
}

TEST_CASE("the season of pits is written as JSON", "[examples]") {
    auto r = run({"track", "--json", example("season/2025-02-03.pit"),
                  example("season/2025-02-12.pit"), example("season/2025-02-26.pit")});
    REQUIRE(r.status == 0);
    CHECK_THAT(r.out, ContainsSubstring("  \"pits\": 3,\n  \"tracks\": [\n"));
    CHECK_THAT(r.out, ContainsSubstring("\"grain\": \"SHsu\""));
    CHECK_THAT(r.out, ContainsSubstring("\"complete\": true"));
    CHECK_THAT(
        r.out,
        ContainsSubstring(
            "\"failed\": [\n            \"ECTP9\",\n            \"PST 30/100 End\"\n          ]"));
}

TEST_CASE("the Combe Noire tests gather on the buried surface hoar", "[examples]") {
    auto r = run({"tests", example("combe-noire.pit")});
    CHECK_THAT(
        r.out,
        ContainsSubstring(
            "failed on SHsu at 43 cm deep: ECTP12, CT14 SP, RB3 WB, PST 32/100 End, SF 0.62\n"));
    CHECK_THAT(r.out, ContainsSubstring("failed on FC at 85 cm deep: CT23 RP, SF 1.45\n"));
}

TEST_CASE("several pits are summed up one line each", "[examples]") {
    auto r = run({"stability", example("combe-noire.pit"), example("lynx-ridge.pit"),
                  example("powder-basin-imperial.pit")});
    REQUIRE(r.status == 0);
    CHECK_THAT(r.out,
               StartsWith("  pit                                         rating  propagation  "
                          "weakest            SK38  wet\n"));
    CHECK_THAT(r.out,
               ContainsSubstring("  Combe Noire study slope, 2025-02-11 10:40   poor    yes   "
                                 "       6 lemons at 43 cm  0.46  no\n"));
    CHECK_THAT(r.out,
               ContainsSubstring("  Lynx Ridge west shoulder, 2025-03-04 13:15  good    no    "
                                 "       4 lemons at 75 cm     -  no\n"));
    auto csv = run({"stability", "--csv", example("combe-noire.pit"), example("lynx-ridge.pit")});
    CHECK_THAT(csv.out, StartsWith("pit,rating,propagation,weakest,SK38,wet\n\"Combe Noire study "
                                   "slope, 2025-02-11 10:40\",poor,yes,"));
    CHECK(run({"stability", "--json", example("combe-noire.pit"), example("lynx-ridge.pit")})
              .status == 2);
}
