#include "firnline/field_tests.hpp"

#include <string>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "firnline/error.hpp"
#include "firnline/pit_reader.hpp"

using Catch::Matchers::ContainsSubstring;
using firn::Propagation;
using firn::StabilityTest;
using firn::TestKind;

namespace {

std::string error_of(const char* s) {
    try {
        StabilityTest::parse(s);
    } catch (const firn::InputError& e) {
        return e.what();
    }
    return "no error";
}

}  // namespace

TEST_CASE("extended column results read propagation and taps", "[tests]") {
    auto t = StabilityTest::parse("ECTP12 down 45");
    CHECK(t.kind == TestKind::extended_column);
    CHECK(t.propagation == Propagation::across);
    CHECK(t.score == 12);
    CHECK(t.depth == 45.0);
    CHECK_FALSE(t.height.has_value());
    CHECK(t.fractured());
    CHECK(t.code() == "ECTP12");
    CHECK(StabilityTest::parse("ectn4 at 80").code() == "ECTN4");
    CHECK(StabilityTest::parse("ECTPV down 30").score == 0);
    CHECK(StabilityTest::parse("ECTPV down 30").code() == "ECTPV");
}

TEST_CASE("an ECTX found nothing", "[tests]") {
    auto t = StabilityTest::parse("ECTX");
    CHECK_FALSE(t.fractured());
    CHECK_FALSE(t.score.has_value());
    CHECK(t.code() == "ECTX");
}

TEST_CASE("compression tests keep the fracture character", "[tests]") {
    auto t = StabilityTest::parse("CT13 SP down 45");
    CHECK(t.kind == TestKind::compression);
    CHECK(t.score == 13);
    CHECK(t.character == "SP");
    CHECK(t.code() == "CT13 SP");
    CHECK(StabilityTest::parse("CTV down 20").code() == "CTV");
    CHECK(StabilityTest::parse("CT22 q2 down 60").character == "Q2");
    CHECK_FALSE(StabilityTest::parse("CTN").fractured());
    CHECK(StabilityTest::parse("CTN").code() == "CTN");
}

TEST_CASE("rutschblock steps run from one to seven", "[tests]") {
    auto t = StabilityTest::parse("RB4 WB at 120");
    CHECK(t.kind == TestKind::rutschblock);
    CHECK(t.score == 4);
    CHECK(t.character == "WB");
    CHECK(t.height == 120.0);
    CHECK(t.code() == "RB4 WB");
    CHECK_FALSE(StabilityTest::parse("RB7").fractured());
    CHECK_THROWS_AS(StabilityTest::parse("RB8"), firn::InputError);
    CHECK_THROWS_AS(StabilityTest::parse("RB0"), firn::InputError);
}

TEST_CASE("propagation saw tests read the cut, column and result", "[tests]") {
    auto t = StabilityTest::parse("PST 35/100 End down 45");
    CHECK(t.kind == TestKind::propagation_saw);
    CHECK(t.cut_cm == 35.0);
    CHECK(t.column_cm == 100.0);
    CHECK(t.propagation == Propagation::to_end);
    CHECK(t.code() == "PST 35/100 End");
    CHECK(StabilityTest::parse("PST 60/120 sf down 45").propagation == Propagation::slab_fracture);
    CHECK(StabilityTest::parse("PST 60/120 Arr down 45").code() == "PST 60/120 Arr");
}

TEST_CASE("shear frame tests read a strength in kPa", "[tests]") {
    auto t = StabilityTest::parse("SF 0.85 down 45");
    CHECK(t.kind == TestKind::shear_frame);
    CHECK(t.strength == 0.85);
    CHECK(t.code() == "SF 0.85");
}

TEST_CASE("test results that cannot be read say why", "[tests]") {
    CHECK(error_of("XT12") == "unknown stability test 'XT12'");
    CHECK(error_of("ECT12") == "'ECT12' is not an ECT result such as ECTP12, ECTN4 or ECTX");
    CHECK(error_of("CT31") == "'CT31' needs a score from 1 to 30");
    CHECK(error_of("CT12 XX") == "unknown fracture character 'XX'");
    CHECK(error_of("RB3 AB") == "unknown release type 'AB'");
    CHECK(error_of("ECTP12 SP") == "unexpected 'SP' after ECTP12");
    CHECK(error_of("PST 100/35 End") ==
          "a PST needs the cut and column lengths in cm, such as 35/100");
    CHECK(error_of("PST 35/100 Far") == "a PST ends with End, SF or Arr, not 'Far'");
    CHECK(error_of("PST down 10") == "a PST is written as PST 35/100 End");
    CHECK(error_of("SF strong") == "a shear frame test needs its strength in kPa, such as SF 0.85");
    CHECK(error_of("CT12 down") == "'down' needs a number of cm");
    CHECK(error_of("CT12 down deep") == "'deep' is not a number of cm");
    CHECK(error_of("CT12 down 40 again") == "unexpected 'again' after the location");
    CHECK(error_of("ECTX down 40") == "ECTX found no failure, so it has no depth");
}

TEST_CASE("kinds have their short names", "[tests]") {
    CHECK(firn::kind_code(TestKind::extended_column) == "ECT");
    CHECK(firn::kind_code(TestKind::propagation_saw) == "PST");
    CHECK(firn::kind_code(TestKind::shear_frame) == "SF");
}

TEST_CASE("pit files carry tests and depths become heights", "[tests]") {
    auto p = firn::parse_pit(
        "[site]\nhs = 150\n[layers]\n150 0 RG 1 1F 250 D\n[tests]\nECTP12 down 45\n"
        "RB4 WB at 120\nECTX\n");
    REQUIRE(p.tests().size() == 3);
    CHECK(p.tests()[0].height == 105.0);
    CHECK(p.tests()[1].height == 120.0);
    CHECK_FALSE(p.tests()[2].height.has_value());
}

TEST_CASE("tests in a pit file report the line of a bad result", "[tests]") {
    try {
        firn::parse_pit("[layers]\n150 0 RG 1 1F 250 D\n[tests]\nCT40 down 10\n");
        FAIL("expected an error");
    } catch (const firn::InputError& e) {
        CHECK(std::string(e.what()) == "line 4: 'CT40' needs a score from 1 to 30");
    }
}

TEST_CASE("a failure below the ground or above the surface is refused", "[tests]") {
    CHECK_THROWS_WITH(
        firn::parse_pit("[layers]\n150 0 RG 1 1F 250 D\n[tests]\nECTP12 down 160\n"),
        ContainsSubstring("the ECTP12 failure at -10 cm lies outside the snowpack of 150 cm"));
    CHECK_THROWS_AS(firn::parse_pit("[layers]\n150 0 RG 1 1F 250 D\n[tests]\nRB3 at 170\n"),
                    firn::InputError);
}
