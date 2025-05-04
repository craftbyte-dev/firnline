#include "firnline/table.hpp"

#include <sstream>
#include <string>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "args.hpp"

TEST_CASE("tables pad columns and drop trailing spaces", "[table]") {
    firn::Table t;
    t.column("top")
        .column("grain", firn::Table::Align::left)
        .column("note", firn::Table::Align::left);
    t.row({"165", "PP"});
    t.row({"20", "DHcp", "basal"});
    std::ostringstream out;
    t.print(out);
    CHECK(out.str() ==
          "  top  grain  note\n"
          "  -----------------\n"
          "  165  PP\n"
          "   20  DHcp   basal\n");
    CHECK(t.rows() == 2);
    CHECK_THROWS_AS(t.row({"1", "2", "3", "4"}), std::logic_error);
}

TEST_CASE("fixed numbers never print a negative zero", "[table]") {
    CHECK(firn::fixed(2.345, 1) == "2.3");
    CHECK(firn::fixed(-0.04, 1) == "0.0");
    CHECK(firn::fixed(-0.4, 0) == "0");
    CHECK(firn::fixed(-1.5, 1) == "-1.5");
    CHECK(firn::fixed_or_dash(std::nullopt, 1) == "-");
    CHECK(firn::fixed_or_dash(12.0, 0) == "12");
}

TEST_CASE("options are taken by name and the rest is left", "[args]") {
    firn::cli::Args a({"pit.txt", "--slope", "38", "--json", "--depth=40"});
    CHECK(a.number("slope") == 38.0);
    CHECK(a.option("depth") == "40");
    CHECK(a.flag("json"));
    CHECK_FALSE(a.flag("csv"));
    CHECK_FALSE(a.option("missing").has_value());
    CHECK(a.finish(1, 1) == std::vector<std::string>{"pit.txt"});
}

TEST_CASE("bad options are usage errors", "[args]") {
    using firn::cli::Args;
    using firn::cli::UsageError;
    CHECK_THROWS_AS(Args({"--slope"}).option("slope"), UsageError);
    CHECK_THROWS_AS(Args({"--slope="}).option("slope"), UsageError);
    CHECK_THROWS_AS(Args({"--slope", "steep"}).number("slope"), UsageError);
    CHECK_THROWS_AS(Args({"pit", "--colour"}).finish(1, 1), UsageError);
    CHECK_THROWS_AS(Args({}).finish(1, 1), UsageError);
    CHECK_THROWS_AS(Args({"a", "b"}).finish(1, 1), UsageError);
    CHECK(Args({"-", "-12"}).finish(2, 2).size() == 2);
}

TEST_CASE("cells that need quoting are quoted", "[table]") {
    firn::Table t;
    t.column("a").column("b");
    t.row({"say \"hi\"", " padded"});
    std::ostringstream out;
    t.print_csv(out);
    CHECK(out.str() == "a,b\n\"say \"\"hi\"\"\",\" padded\"\n");
}
