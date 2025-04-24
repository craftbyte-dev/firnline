#include "firnline/size.hpp"

#include <stdexcept>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "firnline/pit_reader.hpp"

using Catch::Matchers::WithinAbs;

TEST_CASE("each avalanche size is ten times the mass of the one below", "[size]") {
    CHECK(firn::avalanche_size(10) == 1);
    CHECK(firn::avalanche_size(100) == 2);
    CHECK(firn::avalanche_size(1000) == 3);
    CHECK(firn::avalanche_size(1e5) == 5);
}

TEST_CASE("sizes go in halves and stay on the scale", "[size]") {
    CHECK(firn::avalanche_size(316) == 2.5);
    CHECK(firn::avalanche_size(250) == 2.5);
    CHECK(firn::avalanche_size(170) == 2);
    CHECK(firn::avalanche_size(0.5) == 1);
    CHECK(firn::avalanche_size(0) == 1);
    CHECK(firn::avalanche_size(1e8) == 5);
}

TEST_CASE("sizes describe what they can destroy", "[size]") {
    CHECK(firn::size_description(1) == "relatively harmless to people");
    CHECK(firn::size_description(2) == "could bury, injure or kill a person");
    CHECK(firn::size_description(2.5) == "could bury and destroy a car or a wood frame house");
    CHECK(firn::size_description(5) == "could destroy a village or 40 ha of forest");
}

TEST_CASE("a release weighs the slab above the failure plane", "[size]") {
    auto p = firn::parse_pit("[layers]\n120 70 RG 1 1F 200 D\n70 0 FC 2 4F 250 D\n");
    auto r = firn::release(p, 50, 40, 60);
    CHECK_THAT(r.swe, WithinAbs(100, 1e-9));
    CHECK(r.area == 2400);
    CHECK_THAT(r.tonnes, WithinAbs(240, 1e-9));
    CHECK(r.size == 2.5);
}

TEST_CASE("a release must lie in the pit and cover some ground", "[size]") {
    auto p = firn::parse_pit("[layers]\n120 0 RG 1 1F 200 D\n");
    CHECK_THROWS_AS(firn::release(p, 0, 40, 60), std::invalid_argument);
    CHECK_THROWS_AS(firn::release(p, 130, 40, 60), std::invalid_argument);
    CHECK_THROWS_AS(firn::release(p, 50, 0, 60), std::invalid_argument);
}
