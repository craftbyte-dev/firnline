#include "firnline/lemons.hpp"

#include <catch2/catch_test_macros.hpp>

#include "firnline/pit_reader.hpp"

using firn::Lemon;

namespace {

// A slab of new snow and rounds over buried surface hoar, facets and basal depth hoar.
// Kept for the whole run, since what these tests read points into it.
const firn::Profile& pit() {
    static const firn::Profile p = firn::parse_pit(R"([site]
hs = 120
[layers]
120 95 PP   1     F  80  D
95  70 RG   0.5   1F 220 D
70  68 SHsu 3-5   F  150 D
68  30 FC   1-1.5 4F 250 D
30  0  DH   2-4   1F 280 D
)");
    return p;
}

}  // namespace

TEST_CASE("every touching pair of layers has an interface", "[lemons]") {
    auto all = firn::interfaces(pit());
    REQUIRE(all.size() == 4);
    CHECK(all[0].height == 95);
    CHECK(all[0].depth == 25);
    CHECK(all[3].height == 30);
    CHECK(all[3].depth == 90);
}

TEST_CASE("the softer layer is the weak one", "[lemons]") {
    auto all = firn::interfaces(pit());
    CHECK(all[0].weak->form.code() == "PP");
    CHECK(all[1].weak->form.code() == "SHsu");
    CHECK(all[2].weak->form.code() == "SHsu");
    CHECK(all[3].weak->form.code() == "FC");
}

TEST_CASE("buried surface hoar under a stiff slab has all six lemons", "[lemons]") {
    auto i = firn::interfaces(pit())[1];
    CHECK(i.sum() == 6);
    CHECK(i.judged() == 6);
    CHECK(i.critical());
}

TEST_CASE("each lemon is judged on its own threshold", "[lemons]") {
    auto all = firn::interfaces(pit());
    // New snow over rounds: soft, a hardness change and at skier depth only.
    CHECK(all[0].sum() == 3);
    CHECK(all[0].has(Lemon::hardness));
    CHECK(all[0].has(Lemon::hardness_difference));
    CHECK(all[0].has(Lemon::depth));
    CHECK_FALSE(all[0].has(Lemon::grain_size));
    // Surface hoar over facets: a step of hardness too small to count.
    CHECK(all[2].sum() == 5);
    CHECK_FALSE(all[2].has(Lemon::hardness_difference));
    // Facets over depth hoar: grains of exactly 1.25 mm count, a 4F weak layer is not soft.
    CHECK(all[3].sum() == 4);
    CHECK(all[3].has(Lemon::grain_size));
    CHECK_FALSE(all[3].has(Lemon::hardness));
}

TEST_CASE("the worst interface has the most lemons", "[lemons]") {
    auto w = firn::worst_interface(pit());
    REQUIRE(w.has_value());
    CHECK(w->height == 70);
}

TEST_CASE("properties that were not recorded are not judged", "[lemons]") {
    auto p = firn::parse_pit("[layers]\n100 60 RG - 1F 220 D\n60 0 FC 2 - 250 D\n");
    auto i = firn::interfaces(p)[0];
    CHECK(i.judged() == 3);
    CHECK(i.weak->form.code() == "FC");
    CHECK(i.has(Lemon::grain_size));
    CHECK(i.has(Lemon::persistent));
    CHECK(i.has(Lemon::depth));
    CHECK(i.sum() == 3);
}

TEST_CASE("layers across a gap share no interface", "[lemons]") {
    auto p = firn::parse_pit("[layers]\n100 60 RG 1 1F 220 D\n55 0 FC 2 4F 250 D\n");
    CHECK(firn::interfaces(p).empty());
    CHECK_FALSE(firn::worst_interface(p).has_value());
}

TEST_CASE("thresholds can be changed", "[lemons]") {
    firn::LemonThresholds deep;
    deep.deepest = 150;
    deep.hardness = 2;
    auto i = firn::interfaces(pit(), deep)[3];
    CHECK(i.sum() == 5);
}

TEST_CASE("lemons have readable names", "[lemons]") {
    CHECK(firn::lemon_name(Lemon::persistent) == "persistent grains");
    CHECK(firn::lemon_name(Lemon::depth) == "skier depth");
}
