#include "firnline/check.hpp"

#include <string>

#include <catch2/catch_test_macros.hpp>

#include "firnline/pit_reader.hpp"

namespace {

std::vector<std::string> messages(const char* pit) {
    std::vector<std::string> out;
    for (const auto& f : firn::check_profile(firn::parse_pit(pit))) {
        out.push_back(f.message);
    }
    return out;
}

}  // namespace

TEST_CASE("a careful pit has nothing to report", "[check]") {
    CHECK(messages("[layers]\n100 60 RG 1 1F 250 D\n60 0 FC 1.5 4F 230 D\n[temperatures]\n"
                   "100 -6\n0 -1\n[tests]\nECTP14 down 40\nPST 30/100 End down 40\n")
              .empty());
}

TEST_CASE("snow warmer than freezing is reported", "[check]") {
    auto m = messages("[layers]\n50 0 RG 1 1F 250 D\n[temperatures]\n50 0.5\n0 -1\n");
    REQUIRE(m.size() == 1);
    CHECK(m[0] == "a snow temperature of 0.5 C at 50 cm is above freezing");
}

TEST_CASE("a wet layer in cold snow is reported", "[check]") {
    auto m = messages("[layers]\n50 0 MF 1 1F 350 W\n[temperatures]\n50 -4\n0 -2\n");
    REQUIRE(m.size() == 1);
    CHECK(m[0] == "the MF layer from 50 to 0 cm is W but -3.0 C; liquid water freezes below 0 C");
    CHECK(messages("[layers]\n50 0 MF 1 1F 350 W\n[temperatures]\n50 -0.2\n0 0\n").empty());
}

TEST_CASE("a density that does not fit the hardness is reported", "[check]") {
    auto m = messages("[layers]\n50 0 PP 1 F 400 D\n");
    REQUIRE(m.size() == 1);
    CHECK(m[0] ==
          "the PP layer from 50 to 0 cm weighs 400 kg/m3, far from the 81 its hardness F "
          "suggests");
}

TEST_CASE("odd grains and hardness are reported", "[check]") {
    auto m = messages("[layers]\n50 20 RG 12 1F 250 D\n20 0 FC 1 I 300 D\n");
    REQUIRE(m.size() == 2);
    CHECK(m[0] == "12 mm grains in the RG layer from 50 to 20 cm are unusually large");
    CHECK(m[1] == "the FC layer from 20 to 0 cm is as hard as ice but is not an ice or melt form");
    CHECK(messages("[layers]\n50 0 SHsu 15 F 120 D\n").empty());
}

TEST_CASE("test results that cannot be used as recorded are reported", "[check]") {
    auto m = messages(
        "[layers]\n100 60 RG 1 1F 250 D\n55 0 FC 1.5 4F 230 D\n[tests]\n"
        "PST 40/80 End down 50\nECTP12\nCT12 SP at 57\n");
    REQUIRE(m.size() == 4);
    CHECK(m[0] ==
          "the PST 40/80 End column is shorter than the 100 cm a propagation saw test "
          "needs");
    CHECK(m[1] == "the ECTP12 result has no depth for its failure");
    CHECK(m[2] == "the CT12 SP failure at 57 cm lies where no layer was described");
    CHECK(m[3] == "no layer describes 60 to 55 cm");
}

TEST_CASE("findings carry their height", "[check]") {
    auto f =
        firn::check_profile(firn::parse_pit("[site]\nhs = 60\n[layers]\n50 0 RG 1 1F 250 D\n"));
    REQUIRE(f.size() == 1);
    CHECK(f[0].height == 60.0);
    CHECK(f[0].message == "no layer describes 60 to 50 cm");
}

TEST_CASE("a ram profile that disagrees with hand hardness is reported", "[check]") {
    // Two drops from 20 cm take the tip to 10 cm through four finger snow, then five from 40 cm
    // meet 9.81 * 40 * 5 / 4 + 19.62 = 510 N to 14 cm, pencil hard where four fingers were noted.
    auto m =
        messages("[layers]\n100 90 RG 1 4F 200 D\n90 0 RG 1 4F 250 D\n[ram]\n2 20 10\n5 40 14\n");
    REQUIRE(m.size() == 1);
    CHECK(m[0] ==
          "the ram reads 510 N from 10 to 14 cm deep, nearer P than the 4F recorded for the "
          "RG layer");
    CHECK(messages("[layers]\n100 90 RG 1 4F 200 D\n90 0 RG 1 P 300 D\n[ram]\n2 20 10\n5 40 14\n")
              .empty());
}

TEST_CASE("a saw column shorter than the failure is deep is reported", "[check]") {
    auto m = messages("[layers]\n200 0 RG 1 1F 250 D\n[tests]\nPST 40/110 End down 130\n");
    REQUIRE(m.size() == 1);
    CHECK(m[0] ==
          "the PST 40/110 End column is shorter than the 130 cm the failure lies deep; it "
          "should be at least as long");
    CHECK(messages("[layers]\n200 0 RG 1 1F 250 D\n[tests]\nPST 40/140 End down 130\n").empty());
}

TEST_CASE("a temperature jump deep in the pack is reported", "[check]") {
    // A jump of 6 C over the top 5 cm is the surface; 9 C over 5 cm at 40 cm deep is a misread.
    auto m = messages(
        "[layers]\n100 0 RG 1 1F 250 D\n[temperatures]\n100 -10\n95 -4\n60 -12\n"
        "55 -3\n0 -1\n");
    REQUIRE(m.size() == 1);
    CHECK(m[0] ==
          "snow temperatures change by 180 C/m between 60 and 55 cm, more than snow below "
          "the surface can hold");
}
