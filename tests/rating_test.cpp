#include "firnline/rating.hpp"

#include <catch2/catch_test_macros.hpp>

#include "firnline/pit_reader.hpp"

using firn::Rating;
using firn::StabilityTest;

namespace {

firn::TestRating rated(const char* result) {
    auto r = firn::rate(StabilityTest::parse(result));
    REQUIRE(r.has_value());
    return *r;
}

}  // namespace

TEST_CASE("an ECT that crosses within 21 taps is poor", "[rating]") {
    CHECK(rated("ECTPV down 20").rating == Rating::poor);
    CHECK(rated("ECTP21 down 20").rating == Rating::poor);
    CHECK(rated("ECTP21 down 20").propagation_likely);
    CHECK(rated("ECTP22 down 20").rating == Rating::fair);
    CHECK(rated("ECTP22 down 20").propagation_likely);
}

TEST_CASE("an ECT that does not cross is good", "[rating]") {
    CHECK(rated("ECTN3 down 20").rating == Rating::good);
    CHECK_FALSE(rated("ECTN3 down 20").propagation_likely);
    CHECK(rated("ECTX").rating == Rating::good);
}

TEST_CASE("compression tests weigh taps by the fracture character", "[rating]") {
    CHECK(rated("CT8 SC down 30").rating == Rating::poor);
    CHECK(rated("CT8 SC down 30").propagation_likely);
    CHECK(rated("CT18 Q1 down 30").rating == Rating::fair);
    CHECK(rated("CT25 SP down 30").rating == Rating::good);
    CHECK(rated("CT8 RP down 30").rating == Rating::fair);
    CHECK(rated("CT15 PC down 30").rating == Rating::good);
    CHECK_FALSE(rated("CT8 BRK down 30").propagation_likely);
    CHECK(rated("CTN").rating == Rating::good);
}

TEST_CASE("compression tests without a character are rated on taps", "[rating]") {
    CHECK(rated("CTV down 10").rating == Rating::poor);
    CHECK(rated("CT15 down 10").rating == Rating::fair);
    CHECK(rated("CT28 down 10").rating == Rating::good);
    CHECK(rated("CT28 down 10").reason == "fracture character not recorded, rated on taps alone");
}

TEST_CASE("rutschblock steps grade the block and an edge release is better", "[rating]") {
    CHECK(rated("RB2 WB down 40").rating == Rating::poor);
    CHECK(rated("RB2 WB down 40").propagation_likely);
    CHECK(rated("RB4 MB down 40").rating == Rating::fair);
    CHECK(rated("RB6 WB down 40").rating == Rating::good);
    CHECK(rated("RB2 EB down 40").rating == Rating::fair);
    CHECK_FALSE(rated("RB2 EB down 40").propagation_likely);
    CHECK(rated("RB5 EB down 40").rating == Rating::good);
    CHECK(rated("RB7").rating == Rating::good);
    CHECK(rated("RB3 down 40").reason == "failed at step 3");
    CHECK(rated("RB3 WB down 40").reason == "failed at step 3, whole block");
}

TEST_CASE("a saw cut under half the column that runs to the end is poor", "[rating]") {
    CHECK(rated("PST 35/100 End down 50").rating == Rating::poor);
    CHECK(rated("PST 35/100 End down 50").reason == "ran to the end from a cut of 35%");
    CHECK(rated("PST 60/100 End down 50").rating == Rating::fair);
    CHECK(rated("PST 30/100 SF down 50").rating == Rating::good);
    CHECK(rated("PST 30/100 Arr down 50").reason == "fracture arrested");
}

TEST_CASE("shear frame results are not rated alone", "[rating]") {
    CHECK_FALSE(firn::rate(StabilityTest::parse("SF 0.9 down 50")).has_value());
}

TEST_CASE("rated tests name the layer below the failure plane", "[rating]") {
    auto p = firn::parse_pit(
        "[site]\nhs = 100\n[layers]\n100 60 RG 1 1F 250 D\n60 0 FC 2 4F 260 D\n[tests]\n"
        "ECTP12 down 40\nRB5 WB at 70\nSF 1.1 down 40\nECTX\n");
    auto rated = firn::rate_tests(p);
    REQUIRE(rated.size() == 4);
    CHECK(rated[0].layer->form.code() == "FC");
    CHECK(rated[1].layer->form.code() == "RG");
    CHECK_FALSE(rated[2].rating.has_value());
    CHECK(rated[3].layer == nullptr);
    CHECK(firn::worst(rated) == Rating::poor);
}

TEST_CASE("the worst rating ignores results that were not rated", "[rating]") {
    auto p = firn::parse_pit("[layers]\n100 0 RG 1 1F 250 D\n[tests]\nSF 1.1 down 40\n");
    CHECK_FALSE(firn::worst(firn::rate_tests(p)).has_value());
    auto q = firn::parse_pit(
        "[layers]\n100 0 RG 1 1F 250 D\n[tests]\nCT25 RP down 40\nRB4 WB down 40\n");
    CHECK(firn::worst(firn::rate_tests(q)) == Rating::fair);
    CHECK(firn::rating_name(Rating::fair) == "fair");
}
