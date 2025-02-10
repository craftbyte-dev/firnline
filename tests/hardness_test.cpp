#include "firnline/hardness.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "firnline/error.hpp"

using Catch::Matchers::WithinAbs;
using firn::Hardness;

TEST_CASE("plain hand hardness codes read as whole steps", "[hardness]") {
    CHECK(Hardness::parse("F").index() == 1.0);
    CHECK(Hardness::parse("4F").index() == 2.0);
    CHECK(Hardness::parse("1F").index() == 3.0);
    CHECK(Hardness::parse("P").index() == 4.0);
    CHECK(Hardness::parse("K").index() == 5.0);
    CHECK(Hardness::parse("I").index() == 6.0);
}

TEST_CASE("plus and minus move a third of a step", "[hardness]") {
    CHECK_THAT(Hardness::parse("4F+").index(), WithinAbs(2.0 + 1.0 / 3.0, 1e-12));
    CHECK_THAT(Hardness::parse("1F-").index(), WithinAbs(3.0 - 1.0 / 3.0, 1e-12));
    CHECK_THAT(Hardness::parse("F-").index(), WithinAbs(2.0 / 3.0, 1e-12));
    CHECK_THAT(Hardness::parse("K+").index(), WithinAbs(5.0 + 1.0 / 3.0, 1e-12));
}

TEST_CASE("a range sits halfway between its steps", "[hardness]") {
    auto h = Hardness::parse("4F-1F");
    CHECK(h.is_range());
    CHECK(h.index() == 2.5);
    CHECK(h.code() == "4F-1F");
    CHECK(Hardness::parse("1f-4f").code() == "4F-1F");
}

TEST_CASE("a minus after a step is not a range", "[hardness]") {
    auto h = Hardness::parse("P-");
    CHECK_FALSE(h.is_range());
    CHECK(h.code() == "P-");
}

TEST_CASE("codes are read without regard to case or spaces", "[hardness]") {
    CHECK(Hardness::parse(" 4f+ ") == Hardness::parse("4F+"));
    CHECK(Hardness::parse("k").code() == "K");
}

TEST_CASE("unknown hardness codes are refused", "[hardness]") {
    for (const char* bad : {"", "X", "4", "5F", "F++", "I+", "F-F", "4F-1F-", "PK"}) {
        INFO(bad);
        CHECK_THROWS_AS(Hardness::parse(bad), firn::InputError);
    }
}

TEST_CASE("the canonical code reads back to the same hardness", "[hardness]") {
    for (const char* code : {"F-", "F", "F+", "4F-", "4F", "4F+", "1F-", "1F", "1F+", "P-", "P",
                             "P+", "K-", "K", "K+", "I-", "I", "F-4F", "P-K"}) {
        INFO(code);
        CHECK(Hardness::parse(code).code() == code);
        CHECK(Hardness::parse(Hardness::parse(code).code()) == Hardness::parse(code));
    }
}

TEST_CASE("the nearest code rounds to a third and stays on the scale", "[hardness]") {
    CHECK(Hardness::nearest(2.3).code() == "4F+");
    CHECK(Hardness::nearest(2.9).code() == "1F");
    CHECK(Hardness::nearest(0.1).code() == "F-");
    CHECK(Hardness::nearest(9.0).code() == "I");
}

TEST_CASE("ram resistance bands follow the steps", "[hardness]") {
    auto p = Hardness::parse("P").ram_resistance();
    CHECK(p.low == 390);
    CHECK(p.high == 715);
    auto range = Hardness::parse("4F-1F").ram_resistance();
    CHECK(range.low == 50);
    CHECK(range.high == 390);
    CHECK(Hardness::parse("F-").ram_resistance().low == 0);
}
