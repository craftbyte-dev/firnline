#include "firnline/track.hpp"

#include <catch2/catch_test_macros.hpp>

#include "firnline/pit_reader.hpp"

namespace {

// A layer of surface hoar buried on the first of February, and facets at the ground, dug three
// times as storms bury them deeper.
std::vector<firn::Profile> season() {
    return {
        firn::parse_pit(R"([site]
date = 2025-02-03
[layers]
110 96 PP 1 F 80 D
96 94 SHsu 4-6 F - D
94 30 RG 0.5 1F 230 D
30 0 DH 3 4F 280 D
[tests]
ECTP11 down 14
)"),
        firn::parse_pit(R"([site]
date = 2025-02-10
[layers]
150 120 PP 1 F 70 D
120 95 RG 0.5 4F 160 D
95 93 SHsu 4-6 F - D
93 28 RG 0.5 1F 240 D
28 0 DH 3 4F 290 D
[tests]
ECTP19 down 55
)"),
        firn::parse_pit(R"([site]
date = 2025-02-24
[layers]
170 140 RG 0.5 4F 180 D
140 92 RG 0.5 1F 250 D
92 90 FCxr 2 4F - D
90 27 RG 0.5 1F 250 D
27 0 DH 3 4F 290 D
[tests]
ECTN22 down 78
)"),
    };
}

}  // namespace

TEST_CASE("each persistent layer of the first pit starts a track", "[track]") {
    auto pits = season();
    auto tracks = firn::track_layers(pits);
    REQUIRE(tracks.size() == 2);
    CHECK(tracks[0].sightings[0].layer->form.code() == "SHsu");
    CHECK(tracks[1].sightings[0].layer->form.code() == "DH");
}

TEST_CASE("the depth grows as storms bury the layer", "[track]") {
    auto pits = season();
    auto tracks = firn::track_layers(pits);
    const auto& sh = tracks[0];
    // The hoar has turned to rounding facets by the third pit and is lost there.
    REQUIRE(sh.sightings.size() == 2);
    CHECK_FALSE(sh.complete(pits.size()));
    CHECK(sh.sightings[0].depth == 14);
    CHECK(sh.sightings[1].depth == 55);
    CHECK(sh.sightings[1].pit == 1);
}

TEST_CASE("lemons and failures are gathered at each sighting", "[track]") {
    auto pits = season();
    auto tracks = firn::track_layers(pits);
    const auto& sh = tracks[0].sightings;
    REQUIRE(sh[0].lemons.has_value());
    CHECK(*sh[0].lemons >= 4);
    REQUIRE(sh[0].failures.size() == 1);
    CHECK(sh[0].failures[0]->code() == "ECTP11");
    CHECK(sh[1].failures[0]->code() == "ECTP19");
}

TEST_CASE("basal depth hoar is found in every pit", "[track]") {
    auto pits = season();
    auto dh = firn::track_layers(pits)[1];
    CHECK(dh.complete(pits.size()));
    CHECK(dh.sightings[2].depth == 143);
    CHECK(dh.sightings[2].failures.empty());
}

TEST_CASE("a layer that moved too far is not matched", "[track]") {
    auto pits = season();
    auto tracks = firn::track_layers(pits, 0.5);
    CHECK(tracks[0].sightings.size() == 1);
    std::vector<firn::Profile> none;
    CHECK(firn::track_layers(none).empty());
}
