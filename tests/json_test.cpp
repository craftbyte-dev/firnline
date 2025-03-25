#include "firnline/json.hpp"

#include <limits>
#include <sstream>
#include <stdexcept>

#include <catch2/catch_test_macros.hpp>

using firn::JsonWriter;

TEST_CASE("objects and arrays nest with two space indents", "[json]") {
    std::ostringstream out;
    JsonWriter w(out);
    w.begin_object();
    w.field("name", "Col des Marmottes").field("hs", 165.0).field("tests", 3);
    w.key("layers").begin_array();
    w.begin_object().field("grain", "PP").field("dry", true).end_object();
    w.value(std::optional<double>{});
    w.end_array();
    w.key("empty").begin_object().end_object();
    w.end_object();
    w.finish();
    CHECK(out.str() ==
          "{\n"
          "  \"name\": \"Col des Marmottes\",\n"
          "  \"hs\": 165,\n"
          "  \"tests\": 3,\n"
          "  \"layers\": [\n"
          "    {\n"
          "      \"grain\": \"PP\",\n"
          "      \"dry\": true\n"
          "    },\n"
          "    null\n"
          "  ],\n"
          "  \"empty\": {}\n"
          "}\n");
}

TEST_CASE("numbers print in their shortest exact form", "[json]") {
    auto one = [](double d) {
        std::ostringstream out;
        JsonWriter(out).value(d);
        return out.str();
    };
    CHECK(one(0.1) == "0.1");
    CHECK(one(-2.5) == "-2.5");
    CHECK(one(1.0 / 3.0) == "0.3333333333333333");
    CHECK(one(-0.0) == "0");
    CHECK(one(1e20) == "1e+20");
    CHECK(one(std::numeric_limits<double>::infinity()) == "null");
    CHECK(one(std::numeric_limits<double>::quiet_NaN()) == "null");
}

TEST_CASE("strings are escaped", "[json]") {
    CHECK(firn::json_escape("a \"quoted\" path\\to") == "a \\\"quoted\\\" path\\\\to");
    CHECK(firn::json_escape("two\nlines\tand\r") == "two\\nlines\\tand\\r");
    CHECK(firn::json_escape(std::string(1, '\x01')) == "\\u0001");
    CHECK(firn::json_escape("3 cm") == "3 cm");
}

TEST_CASE("misuse of the writer is a logic error", "[json]") {
    std::ostringstream out;
    CHECK_THROWS_AS(JsonWriter(out).key("x"), std::logic_error);
    CHECK_THROWS_AS(JsonWriter(out).begin_object().value(1), std::logic_error);
    CHECK_THROWS_AS(JsonWriter(out).begin_object().end_array(), std::logic_error);
    CHECK_THROWS_AS(JsonWriter(out).begin_array().end_object(), std::logic_error);
    CHECK_THROWS_AS(JsonWriter(out).begin_object().key("a").end_object(), std::logic_error);
    CHECK_THROWS_AS(JsonWriter(out).begin_object().key("a").key("b"), std::logic_error);
    JsonWriter open(out);
    open.begin_array();
    CHECK_THROWS_AS(open.finish(), std::logic_error);
}
