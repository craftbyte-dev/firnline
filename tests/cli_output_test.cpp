// JSON, CSV, SVG and CAAML output from the command line.

#include <filesystem>
#include <string>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "cli_support.hpp"
#include "firnline/version.hpp"

using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::StartsWith;
using firn::testing::run;
using firn::testing::small_pit;

TEST_CASE("the profile command writes JSON", "[cli]") {
    auto r = run({"profile", "--json", "-"}, small_pit);
    REQUIRE(r.status == 0);
    CHECK_THAT(r.out, StartsWith("{\n  \"site\": {\n    \"name\": \"Ridge test\",\n"));
    CHECK_THAT(r.out, ContainsSubstring("    \"observer\": null,\n"));
    CHECK_THAT(r.out, ContainsSubstring("    \"aspect\": 0,\n"));
    CHECK_THAT(r.out, ContainsSubstring(
                          "    \"hs\": 90,\n    \"measured\": \"from ground\",\n    \"sky\": "
                          "null,\n    \"precipitation\": null,\n    \"wind\": null\n  },\n"));
    CHECK_THAT(r.out, ContainsSubstring("      \"grain\": \"FC\",\n      \"secondary\": null,\n"
                                        "      \"size\": {\n        \"smallest\": 1,\n"
                                        "        \"largest\": 1.5\n      },\n"));
    CHECK_THAT(r.out, ContainsSubstring("\"code\": \"4F\",\n        \"index\": 2\n"));
    CHECK_THAT(r.out, ContainsSubstring("      \"comment\": \"new snow\"\n"));
    CHECK_THAT(r.out, ContainsSubstring("  \"summary\": {\n    \"swe\": 195,\n"));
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
    auto json = run({"temperature", "--json", "-"}, small_pit);
    CHECK(json.status == 2);
    CHECK_THAT(json.err, ContainsSubstring("--json is not offered here"));
    CHECK(run({"stability", "--csv", "-"}, small_pit).status == 2);
    CHECK(run({"pcm", "--json", "-"}, "").status == 2);
}

TEST_CASE("tests, lemons and skier indices are written as JSON", "[cli]") {
    std::string pit = std::string(small_pit) + "[tests]\nECTP11 down 40\nSF 0.9 down 40\nCTN\n";
    auto tests = run({"tests", "--json", "-"}, pit);
    REQUIRE(tests.status == 0);
    CHECK_THAT(tests.out,
               ContainsSubstring("      \"kind\": \"ECT\",\n      \"result\": \"ECTP11\",\n"
                                 "      \"height\": 50,\n      \"depth\": 40,\n"
                                 "      \"layer\": \"FC\",\n      \"rating\": \"poor\",\n"
                                 "      \"propagation\": true,\n"));
    CHECK_THAT(tests.out,
               ContainsSubstring("      \"result\": \"CTN\",\n      \"height\": null,\n"));
    CHECK_THAT(tests.out, ContainsSubstring("  \"worst\": \"poor\"\n}\n"));
    auto lemons = run({"lemons", "--json", "-"}, pit);
    CHECK_THAT(lemons.out, ContainsSubstring("\"flags\": [\n        \"soft\",\n        \"hardness "
                                             "change\",\n        \"skier depth\"\n      ]"));
    CHECK_THAT(lemons.out, ContainsSubstring("\"critical\": false,"));
    auto skier = run({"skier", "--json", "-"}, pit);
    CHECK_THAT(skier.out, ContainsSubstring("  \"slope\": 33,\n  \"penetration\": 0,\n"));
    CHECK_THAT(skier.out, ContainsSubstring("\"strength_pa\": 585"));
}

TEST_CASE("settling and heat runs are written as JSON", "[cli]") {
    auto settle = run({"settle", "--json", "--temperature", "-5", "-"}, small_pit);
    REQUIRE(settle.status == 0);
    CHECK_THAT(settle.out, ContainsSubstring("  \"hours\": 24,\n  \"start_height\": 90,\n"));
    CHECK_THAT(settle.out, ContainsSubstring("\"grain\": \"PP\",\n      \"top_before\": 90,\n"));
    std::string pit = std::string(small_pit) + "[temperatures]\n90 -4\n0 -1\n";
    auto heat = run({"thermal", "--json", "--hours", "6", "-"}, pit);
    REQUIRE(heat.status == 0);
    CHECK_THAT(heat.out,
               ContainsSubstring("  \"surface\": {\n    \"mean\": -4,\n    \"swing\": 0,\n"));
    CHECK_THAT(heat.out, ContainsSubstring(
                             "\"grid\": [\n    {\n      \"height\": 0,\n      \"start\": -1,\n"));
}

TEST_CASE("the version comes from the project", "[cli]") {
    auto r = run({"--version"});
    CHECK(r.out == std::string("firnline ") + firn::version + "\n");
    CHECK(firn::version_major == 0);
    CHECK(firn::version_minor == 2);
}
