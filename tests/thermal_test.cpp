#include "firnline/thermal.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "firnline/pit_reader.hpp"

using Catch::Matchers::WithinAbs;

namespace {

firn::Profile pit(const char* temperatures) {
    std::string text =
        "[site]\nhs = 120\n[layers]\n120 100 PP 1 F 80 D\n100 60 RG 0.5 1F 220 D\n"
        "60 0 FC 1 4F 260 D\n[temperatures]\n";
    return firn::parse_pit(text + temperatures);
}

}  // namespace

TEST_CASE("temperatures interpolate between readings", "[thermal]") {
    auto p = pit("120 -10\n100 -6\n0 -1\n");
    CHECK_THAT(*firn::temperature_at(p, 110), WithinAbs(-8.0, 1e-12));
    CHECK_THAT(*firn::temperature_at(p, 50), WithinAbs(-3.5, 1e-12));
    CHECK_THAT(*firn::temperature_at(p, 100), WithinAbs(-6.0, 1e-12));
}

TEST_CASE("beyond the readings the nearest one holds", "[thermal]") {
    auto p = pit("110 -9\n40 -2\n");
    CHECK(*firn::temperature_at(p, 120) == -9);
    CHECK(*firn::temperature_at(p, 10) == -2);
    CHECK_FALSE(firn::temperature_at(pit(""), 50).has_value());
}

TEST_CASE("gradients between readings are positive when warmer below", "[thermal]") {
    auto g = firn::reading_gradients(pit("120 -10\n100 -6\n0 -1\n"));
    REQUIRE(g.size() == 2);
    CHECK(g[0].top == 120);
    CHECK(g[0].bottom == 100);
    CHECK_THAT(g[0].per_m, WithinAbs(20.0, 1e-9));
    CHECK(g[0].strong());
    CHECK_THAT(g[1].per_m, WithinAbs(5.0, 1e-9));
    CHECK_FALSE(g[1].strong());
}

TEST_CASE("a pack colder below has a negative gradient that can still be strong", "[thermal]") {
    auto g = firn::reading_gradients(pit("120 -1\n110 -3\n"));
    REQUIRE(g.size() == 1);
    CHECK_THAT(g[0].per_m, WithinAbs(-20.0, 1e-9));
    CHECK(g[0].strong());
}

TEST_CASE("each layer the readings reach gets its own gradient", "[thermal]") {
    auto g = firn::layer_gradients(pit("110 -9\n100 -6\n20 -2\n"));
    // The new snow is cut to the 10 cm the readings cover and the facets to 40 cm.
    REQUIRE(g.size() == 3);
    CHECK(g[0].top == 110);
    CHECK(g[0].bottom == 100);
    CHECK_THAT(g[0].per_m, WithinAbs(30.0, 1e-9));
    CHECK_THAT(g[1].per_m, WithinAbs(5.0, 1e-9));
    CHECK(g[2].top == 60);
    CHECK(g[2].bottom == 20);
    CHECK_THAT(g[2].per_m, WithinAbs(5.0, 1e-9));
}

TEST_CASE("one reading gives no gradients", "[thermal]") {
    CHECK(firn::reading_gradients(pit("60 -4\n")).empty());
    CHECK(firn::layer_gradients(pit("60 -4\n")).empty());
}

TEST_CASE("the near surface gradient is the strongest in the top 30 cm", "[thermal]") {
    auto p = pit("120 -14\n110 -11\n100 -10\n80 -9\n0 -1\n");
    auto g = firn::near_surface_gradient(p);
    REQUIRE(g.has_value());
    CHECK(g->top == 120);
    CHECK_THAT(g->per_m, WithinAbs(30.0, 1e-9));
    auto deep = firn::near_surface_gradient(pit("60 -4\n0 -1\n"));
    CHECK_FALSE(deep.has_value());
}

TEST_CASE("cold content is what it takes to warm the pack to freezing", "[thermal]") {
    // 20 cm at 80, 40 cm at 220 and 60 cm at 260 kg/m3, all at -5 C.
    auto p = pit("120 -5\n0 -5\n");
    auto cc = firn::cold_content(p);
    REQUIRE(cc.has_value());
    double kg = 80 * 0.2 + 220 * 0.4 + 260 * 0.6;
    CHECK_THAT(cc->joules_m2, WithinAbs(kg * 2090 * 5, 1e-6));
    CHECK_THAT(cc->melt_mm(), WithinAbs(kg * 2090 * 5 / 334000, 1e-9));
    CHECK_FALSE(firn::cold_content(pit("")).has_value());
}

TEST_CASE("a pack at freezing has no cold content", "[thermal]") {
    auto cc = firn::cold_content(pit("120 0\n0 0\n"));
    CHECK(cc->joules_m2 == 0);
}
