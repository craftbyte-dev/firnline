#include "firnline/text.hpp"

#include <sstream>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "firnline/error.hpp"
#include "firnline/lines.hpp"

namespace text = firn::text;

TEST_CASE("trim removes surrounding whitespace only", "[text]") {
    CHECK(text::trim("  a b \t\r\n") == "a b");
    CHECK(text::trim("") == "");
    CHECK(text::trim(" \t ") == "");
}

TEST_CASE("comments run from a hash to the end of the line", "[text]") {
    CHECK(text::strip_comment("hs = 182  # measured with the probe") == "hs = 182");
    CHECK(text::strip_comment("# whole line").empty());
    CHECK(text::strip_comment("plain") == "plain");
}

TEST_CASE("fields split on runs of whitespace", "[text]") {
    auto f = text::fields("  182\t175   PP  1.0 ");
    REQUIRE(f.size() == 4);
    CHECK(f[0] == "182");
    CHECK(f[3] == "1.0");
    CHECK(text::fields("   ").empty());
}

TEST_CASE("split keeps empty pieces between separators", "[text]") {
    auto p = text::split("a, b,,c ", ',');
    REQUIRE(p.size() == 4);
    CHECK(p[1] == "b");
    CHECK(p[2].empty());
    CHECK(p[3] == "c");
    CHECK(text::split("  ", ',').empty());
}

TEST_CASE("case-insensitive comparison and case mapping", "[text]") {
    CHECK(text::iequals("ECTP", "ectp"));
    CHECK_FALSE(text::iequals("ECT", "ECTP"));
    CHECK(text::lower("FCxr") == "fcxr");
    CHECK(text::upper("ectp12") == "ECTP12");
}

TEST_CASE("numbers must fill the whole field", "[text]") {
    CHECK(text::number("12") == 12.0);
    CHECK(text::number(" -3.5 ") == -3.5);
    CHECK(text::number("1e3") == 1000.0);
    CHECK(text::number("+0.25") == 0.25);
    for (const char* bad : {"", "-", ".", "12cm", "1,5", "0x10", "inf", "nan", "1e999", "e"}) {
        INFO(bad);
        CHECK_FALSE(text::number(bad).has_value());
    }
}

TEST_CASE("integers refuse fractions and trailing text", "[text]") {
    CHECK(text::integer("42") == 42);
    CHECK(text::integer("+7") == 7);
    CHECK(text::integer("-3") == -3);
    CHECK_FALSE(text::integer("4.5").has_value());
    CHECK_FALSE(text::integer("12a").has_value());
    CHECK_FALSE(text::integer("").has_value());
    CHECK_FALSE(text::integer("+").has_value());
}

TEST_CASE("input errors name the line they came from", "[text]") {
    firn::InputError with_line("unknown grain form 'XX'", 12);
    CHECK(std::string(with_line.what()) == "line 12: unknown grain form 'XX'");
    CHECK(with_line.line() == 12);
    firn::InputError bare("no layers");
    CHECK(std::string(bare.what()) == "no layers");
    CHECK(bare.line() == 0);
}

TEST_CASE("documents split into numbered lines", "[text]") {
    std::string doc = std::string("\xEF\xBB\xBF", 3) + "first\r\n\nthird";
    auto lines = text::lines(doc);
    REQUIRE(lines.size() == 3);
    CHECK(lines[0].number == 1);
    CHECK(lines[0].text == "first\r");
    CHECK(lines[1].text.empty());
    CHECK(lines[2].number == 3);
    CHECK(lines[2].text == "third");
    CHECK(text::lines("").empty());
    CHECK(text::lines("one\n").size() == 1);
}

TEST_CASE("a file that cannot be opened is an input error", "[text]") {
    CHECK_THROWS_WITH(text::read_file("no/such/file.txt"), "cannot open no/such/file.txt");
}

TEST_CASE("whole streams are read however long they are", "[text]") {
    std::string big(20000, 'x');
    big += "\nend";
    std::istringstream in(big);
    CHECK(text::read_all(in) == big);
    std::istringstream empty;
    CHECK(text::read_all(empty).empty());
}
