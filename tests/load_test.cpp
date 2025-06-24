#include "firnline/load.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "firnline/pit_reader.hpp"

using Catch::Matchers::WithinAbs;
using Catch::Matchers::WithinRel;

namespace {

// 90 cm of snow: 20 cm of new snow, 18 cm of rounds, a 2 cm gap and 50 cm of facets.
// Kept for the whole run, since what these tests read points into it.
const firn::Profile& pit() {
    static const firn::Profile p = firn::parse_pit(
        "[layers]\n90 70 PP 1 F 70 D\n70 52 RG 0.5 1F 230 D\n50 0 FC 1-1.5 4F 270 D\n");
    return p;
}

}  // namespace

TEST_CASE("the water above a height adds each layer's density times its thickness", "[load]") {
    auto p = pit();
    CHECK_THAT(firn::stress_at(p, 70, 0).swe, WithinAbs(14.0, 1e-9));
    CHECK_THAT(firn::stress_at(p, 80, 0).swe, WithinAbs(7.0, 1e-9));
    CHECK_THAT(firn::stress_at(p, 90, 0).swe, WithinAbs(0.0, 1e-9));
    CHECK_THAT(firn::stress_at(p, 52, 0).swe, WithinAbs(55.4, 1e-9));
}

TEST_CASE("a gap takes the density of the layer above it", "[load]") {
    auto p = pit();
    CHECK_THAT(firn::stress_at(p, 50, 0).swe, WithinAbs(55.4 + 4.6, 1e-9));
    CHECK_THAT(firn::total_swe(p), WithinAbs(195.0, 1e-9));
    CHECK_THAT(firn::bulk_density(p), WithinRel(195.0 / 0.9, 1e-12));
}

TEST_CASE("gaps at the surface and the ground are filled from their neighbours", "[load]") {
    auto p = firn::parse_pit("[site]\nhs = 100\n[layers]\n90 20 RG 1 1F 200 D\n");
    // 10 cm on top and 20 cm at the ground, both taken at 200 kg/m3.
    CHECK_THAT(firn::total_swe(p), WithinAbs(200.0, 1e-9));
    CHECK_THAT(firn::stress_at(p, 90, 0).swe, WithinAbs(20.0, 1e-9));
    CHECK_THAT(firn::stress_at(p, 10, 0).swe, WithinAbs(180.0, 1e-9));
}

TEST_CASE("on level ground the whole weight is normal stress", "[load]") {
    auto s = firn::stress_at(pit(), 0, 0);
    CHECK_THAT(s.normal, WithinRel(195.0 * firn::gravity, 1e-12));
    CHECK_THAT(s.shear, WithinAbs(0.0, 1e-9));
}

TEST_CASE("a slope splits the weight into normal and shear stress", "[load]") {
    auto s = firn::stress_at(pit(), 52, 33);
    double weight = 55.4 * firn::gravity;
    CHECK_THAT(s.normal, WithinRel(weight * 0.838670567945424, 1e-9));
    CHECK_THAT(s.shear, WithinRel(weight * 0.544639035015027, 1e-9));
    CHECK_THAT(s.normal * s.normal + s.shear * s.shear, WithinRel(weight * weight, 1e-12));
}

TEST_CASE("the load table lists each layer with the stress at its base", "[load]") {
    auto rows = firn::load_table(pit(), 30);
    REQUIRE(rows.size() == 3);
    CHECK(rows[0].layer->form.code() == "PP");
    CHECK_THAT(rows[0].swe, WithinAbs(14.0, 1e-9));
    CHECK_THAT(rows[1].bottom.swe, WithinAbs(55.4, 1e-9));
    CHECK_THAT(rows[2].bottom.swe, WithinAbs(195.0, 1e-9));
    CHECK_THAT(rows[2].bottom.shear, WithinRel(195.0 * firn::gravity * 0.5, 1e-12));
    CHECK(rows[2].density.source == firn::DensitySource::measured);
}

TEST_CASE("unweighed layers are loaded with their estimated density", "[load]") {
    auto p = firn::parse_pit("[layers]\n50 0 FC 1 1F - D\n");
    auto rows = firn::load_table(p, 0);
    CHECK(rows[0].density.source == firn::DensitySource::hardness);
    CHECK_THAT(rows[0].swe, WithinAbs((112 + 46 * 3) * 0.5, 1e-9));
}
