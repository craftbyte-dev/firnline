#include "firnline/profile.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "firnline/error.hpp"

using firn::GrainForm;
using firn::GrainSize;
using firn::Layer;
using firn::Profile;

namespace {

Layer layer(double top, double bottom, const char* form = "RG") {
    Layer l(GrainForm::parse(form));
    l.top = top;
    l.bottom = bottom;
    return l;
}

firn::Observations readings(std::vector<firn::TemperaturePoint> t) {
    firn::Observations o;
    o.temperatures = std::move(t);
    return o;
}

firn::Observations tests(std::vector<firn::StabilityTest> t) {
    firn::Observations o;
    o.tests = std::move(t);
    return o;
}

}  // namespace

TEST_CASE("grain sizes read single values and ranges", "[layer]") {
    auto one = GrainSize::parse("1.5");
    CHECK(one.smallest == 1.5);
    CHECK(one.largest == 1.5);
    auto range = GrainSize::parse("0.5-1");
    CHECK(range.average() == 0.75);
    CHECK(range.largest == 1.0);
    CHECK(range.code() == "0.5-1");
    CHECK(one.code() == "1.5");
}

TEST_CASE("grain sizes must be positive and ordered", "[layer]") {
    for (const char* bad : {"", "0", "-1", "2-1", "a-1", "1-", "0-1", "large"}) {
        INFO(bad);
        CHECK_THROWS_AS(GrainSize::parse(bad), firn::InputError);
    }
}

TEST_CASE("a layer owns its top but not its bottom", "[layer]") {
    auto l = layer(120, 100);
    CHECK(l.thickness() == 20);
    CHECK(l.middle() == 110);
    CHECK(l.contains(120));
    CHECK(l.contains(100.5));
    CHECK_FALSE(l.contains(100));
}

TEST_CASE("a secondary grain form follows a slash", "[layer]") {
    auto l = layer(50, 40, "FC");
    CHECK(l.grain_code() == "FC");
    l.secondary = GrainForm::parse("DHcp");
    CHECK(l.grain_code() == "FC/DHcp");
}

TEST_CASE("aspects read compass points and degrees", "[profile]") {
    CHECK(firn::parse_aspect("N") == 0);
    CHECK(firn::parse_aspect("ne") == 45);
    CHECK(firn::parse_aspect("WSW") == 247.5);
    CHECK(firn::parse_aspect("135") == 135);
    CHECK(firn::parse_aspect("360") == 0);
    CHECK_THROWS_AS(firn::parse_aspect("NEE"), firn::InputError);
    CHECK_THROWS_AS(firn::parse_aspect("400"), firn::InputError);
    CHECK(firn::compass_point(44) == "NE");
    CHECK(firn::compass_point(350) == "N");
    CHECK(firn::compass_point(-90) == "W");
}

TEST_CASE("a profile sorts its layers from the surface down", "[profile]") {
    Profile p({}, 150, {layer(60, 0), layer(150, 110), layer(110, 60)});
    REQUIRE(p.layers().size() == 3);
    CHECK(p.layers()[0].top == 150);
    CHECK(p.layers()[2].bottom == 0);
    CHECK(p.depth_of(110) == 40);
    CHECK(p.gaps().empty());
}

TEST_CASE("layers are found by height and the ground belongs to the lowest", "[profile]") {
    Profile p({}, 150, {layer(150, 110, "PP"), layer(110, 0, "DH")});
    CHECK(p.layer_at(150)->form.code() == "PP");
    CHECK(p.layer_at(110.1)->form.code() == "PP");
    CHECK(p.layer_at(110)->form.code() == "DH");
    CHECK(p.layer_at(0)->form.code() == "DH");
    CHECK(p.layer_at(151) == nullptr);
}

TEST_CASE("gaps between layers are listed but allowed", "[profile]") {
    Profile p({}, 150, {layer(140, 100), layer(90, 20)});
    auto gaps = p.gaps();
    REQUIRE(gaps.size() == 3);
    CHECK(gaps[0].top == 150);
    CHECK(gaps[0].bottom == 140);
    CHECK(gaps[1].top == 100);
    CHECK(gaps[1].bottom == 90);
    CHECK(gaps[2].bottom == 0);
    CHECK(p.layer_at(95) == nullptr);
}

TEST_CASE("profiles refuse layers that do not fit the pit", "[profile]") {
    CHECK_THROWS_AS(Profile({}, 150, {}), firn::InputError);
    CHECK_THROWS_AS(Profile({}, 0, {layer(10, 0)}), firn::InputError);
    CHECK_THROWS_AS(Profile({}, 150, {layer(100, 100)}), firn::InputError);
    CHECK_THROWS_AS(Profile({}, 150, {layer(160, 100)}), firn::InputError);
    CHECK_THROWS_AS(Profile({}, 150, {layer(20, -5)}), firn::InputError);
}

TEST_CASE("overlapping layers are refused with both heights named", "[profile]") {
    try {
        Profile({}, 150, {layer(150, 100), layer(120, 50)});
        FAIL("expected an error");
    } catch (const firn::InputError& e) {
        CHECK(std::string(e.what()) ==
              "the layer from 120 cm to 50 cm overlaps the one above it, which ends at 100 cm");
    }
}

TEST_CASE("temperature readings must lie within the snowpack", "[profile]") {
    Profile p({}, 100, {layer(100, 0)}, readings({{0, -0.5}, {100, -8}, {50, -3}}));
    REQUIRE(p.temperatures().size() == 3);
    CHECK(p.temperatures()[0].height == 100);
    CHECK(p.temperatures()[2].height == 0);
    CHECK_THROWS_AS(Profile({}, 100, {layer(100, 0)}, readings({{120, -5}})), firn::InputError);
    CHECK_THROWS_AS(Profile({}, 100, {layer(100, 0)}, readings({{50, -5}, {50, -4}})),
                    firn::InputError);
}

TEST_CASE("tests located by depth are placed by height", "[profile]") {
    firn::StabilityTest by_depth = firn::StabilityTest::parse("ECTP10 down 30");
    firn::StabilityTest by_height = firn::StabilityTest::parse("CT12 SP at 30");
    Profile p({}, 100, {layer(100, 0)}, tests({by_depth, by_height}));
    CHECK(p.tests()[0].height == 70.0);
    CHECK(p.tests()[1].height == 30.0);
    firn::StabilityTest both = by_depth;
    both.height = 40;
    CHECK_THROWS_WITH(Profile({}, 100, {layer(100, 0)}, tests({both})),
                      "the ECTP10 failure is given both a depth and a height that do not agree");
}

TEST_CASE("a layer line reads on its own", "[layer]") {
    auto l = Layer::parse("141 138 SHsu/FC 4-6 F- - D  buried   2 Feb");
    CHECK(l.top == 141);
    CHECK(l.bottom == 138);
    CHECK(l.grain_code() == "SHsu/FC");
    CHECK(l.size->largest == 6);
    CHECK(l.hardness->code() == "F-");
    CHECK_FALSE(l.density.has_value());
    CHECK(l.wetness.is_dry());
    CHECK(l.comment == "buried   2 Feb");
    auto bare = Layer::parse("20 0 DH - - - -");
    CHECK_FALSE(bare.size.has_value());
    CHECK_FALSE(bare.hardness.has_value());
    CHECK(bare.comment.empty());
}

TEST_CASE("a layer line that cannot be read says why", "[layer]") {
    CHECK_THROWS_WITH(Layer::parse("20 0 DH"),
                      "a layer needs top, bottom, grain, size, hardness, density and wetness");
    CHECK_THROWS_WITH(Layer::parse("x 0 DH 1 F 200 D"), "top 'x' is not a number");
    CHECK_THROWS_WITH(Layer::parse("20 0 DH 1 F 0 D"),
                      "density must lie above 0 and at most 917 kg/m3, the density of ice");
    CHECK_THROWS_WITH(Layer::parse("20 0 DH/FC/RG 1 F 200 D"),
                      "a layer takes at most a primary and a secondary grain form");
    CHECK_THROWS_WITH(Layer::parse("20 0 DH 1 F 200 Q"),
                      Catch::Matchers::ContainsSubstring("unknown liquid water content 'Q'"));
}

TEST_CASE("sky, precipitation and wind read as field books write them", "[profile]") {
    CHECK(firn::parse_sky("bkn") == "BKN");
    CHECK(firn::parse_precipitation("s-1") == "S-1");
    CHECK(firn::parse_wind("m ne") == "M NE");
    CHECK(firn::parse_wind("S 225") == "S SW");
    CHECK(firn::parse_wind("C") == "C");
    CHECK_THROWS_WITH(firn::parse_sky("cloudy"),
                      "sky 'cloudy' is not one of CLR, FEW, SCT, BKN, OVC, X");
    CHECK_THROWS_AS(firn::parse_precipitation("S3"), firn::InputError);
    CHECK_THROWS_AS(firn::parse_wind("gale"), firn::InputError);
    CHECK_THROWS_AS(firn::parse_wind("M NE now"), firn::InputError);
    CHECK_THROWS_AS(firn::parse_wind("M upslope"), firn::InputError);
}
