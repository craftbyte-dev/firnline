#include "firnline/grain.hpp"

#include <catch2/catch_test_macros.hpp>

#include "firnline/error.hpp"
#include "firnline/wetness.hpp"

using firn::GrainClass;
using firn::GrainForm;
using firn::Wetness;

TEST_CASE("main grain classes read from their two letter codes", "[grain]") {
    CHECK(GrainForm::parse("PP").main() == GrainClass::PP);
    CHECK(GrainForm::parse("rg").main() == GrainClass::RG);
    CHECK(GrainForm::parse(" IF ").main() == GrainClass::IF);
    CHECK(GrainForm::parse("FC").subclass().empty());
    CHECK(GrainForm::parse("MF").name() == "melt forms");
}

TEST_CASE("subclasses must belong to their class", "[grain]") {
    auto f = GrainForm::parse("FCxr");
    CHECK(f.main() == GrainClass::FC);
    CHECK(f.subclass() == "xr");
    CHECK(f.code() == "FCxr");
    CHECK(f.name() == "rounding faceted particles");
    CHECK(GrainForm::parse("dhCH").code() == "DHch");
    CHECK_THROWS_AS(GrainForm::parse("RGxr"), firn::InputError);
    CHECK_THROWS_AS(GrainForm::parse("PPsu"), firn::InputError);
}

TEST_CASE("the error for a wrong subclass names the class", "[grain]") {
    try {
        GrainForm::parse("SHgp");
        FAIL("expected an error");
    } catch (const firn::InputError& e) {
        CHECK(std::string(e.what()) == "'gp' is not a subclass of SH (surface hoar)");
    }
}

TEST_CASE("unknown grain codes are refused", "[grain]") {
    for (const char* bad : {"", "X", "XX", "FCx", "FCxrr", "P P", "12"}) {
        INFO(bad);
        CHECK_THROWS_AS(GrainForm::parse(bad), firn::InputError);
    }
}

TEST_CASE("faceted crystals, depth hoar and surface hoar persist", "[grain]") {
    CHECK(GrainForm::parse("FC").persistent());
    CHECK(GrainForm::parse("DHcp").persistent());
    CHECK(GrainForm::parse("SHsu").persistent());
    CHECK_FALSE(GrainForm::parse("RG").persistent());
    CHECK_FALSE(GrainForm::parse("PPgp").persistent());
    CHECK_FALSE(GrainForm::parse("MFcr").persistent());
}

TEST_CASE("rounding persistent forms are told apart", "[grain]") {
    CHECK(GrainForm::parse("FCxr").rounding());
    CHECK(GrainForm::parse("DHxr").rounding());
    CHECK_FALSE(GrainForm::parse("FC").rounding());
    CHECK_FALSE(GrainForm::parse("RGxf").rounding());
}

TEST_CASE("class codes and names are listed for every class", "[grain]") {
    CHECK(firn::class_code(GrainClass::DF) == "DF");
    CHECK(firn::class_name(GrainClass::SH) == "surface hoar");
    CHECK(firn::class_name(GrainClass::MM) == "machine made snow");
}

TEST_CASE("liquid water content reads single classes and neighbour ranges", "[wetness]") {
    CHECK(Wetness::parse("D").index() == 1.0);
    CHECK(Wetness::parse("s").index() == 5.0);
    CHECK(Wetness::parse("M-W").index() == 2.5);
    CHECK(Wetness::parse("w-m").code() == "M-W");
    CHECK(Wetness::parse("D").is_dry());
    CHECK_FALSE(Wetness::parse("D-M").is_dry());
    CHECK(Wetness::dry() == Wetness::parse("D"));
}

TEST_CASE("liquid water content refuses gaps and unknown letters", "[wetness]") {
    for (const char* bad : {"", "X", "D-W", "DM", "M-", "-M", "M-M", "D-M-W"}) {
        INFO(bad);
        CHECK_THROWS_AS(Wetness::parse(bad), firn::InputError);
    }
}

TEST_CASE("liquid water content maps to a rough volume fraction", "[wetness]") {
    CHECK(Wetness::parse("D").water_percent() == 0.0);
    CHECK(Wetness::parse("W").water_percent() == 5.5);
    CHECK(Wetness::parse("D-M").water_percent() == 0.75);
    CHECK(Wetness::parse("S").water_percent() == 15.0);
}
