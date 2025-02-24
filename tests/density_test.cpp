#include "firnline/density.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

using Catch::Matchers::WithinAbs;
using firn::DensitySource;
using firn::GrainForm;
using firn::Hardness;
using firn::Layer;

namespace {

Layer layer(const char* form, const char* hardness = nullptr) {
    Layer l(GrainForm::parse(form));
    l.top = 10;
    if (hardness != nullptr) {
        l.hardness = Hardness::parse(hardness);
    }
    return l;
}

}  // namespace

TEST_CASE("harder snow of a class is estimated denser", "[density]") {
    auto rg = GrainForm::parse("RG");
    CHECK(firn::estimate_density(rg, 2) < firn::estimate_density(rg, 3));
    CHECK(firn::estimate_density(rg, 3) < firn::estimate_density(rg, 4));
    CHECK(firn::estimate_density(rg, 3) == 91 + 42 * 3);
}

TEST_CASE("estimates keep the classes in their usual order", "[density]") {
    double pp = firn::estimate_density(GrainForm::parse("PP"), 1);
    double fc = firn::estimate_density(GrainForm::parse("FC"), 1);
    double dh = firn::estimate_density(GrainForm::parse("DH"), 1);
    CHECK(pp < fc);
    CHECK(fc < dh);
    CHECK(firn::estimate_density(GrainForm::parse("IF"), 6) > 800);
}

TEST_CASE("graupel is denser than other new snow", "[density]") {
    double plain = firn::estimate_density(GrainForm::parse("PP"), 2);
    double graupel = firn::estimate_density(GrainForm::parse("PPgp"), 2);
    CHECK(graupel == plain + 80);
}

TEST_CASE("estimates stay between light snow and ice", "[density]") {
    CHECK(firn::estimate_density(GrainForm::parse("PP"), -5) == 30);
    CHECK(firn::estimate_density(GrainForm::parse("IF"), 20) == firn::ice_density);
}

TEST_CASE("a measured density always wins", "[density]") {
    auto l = layer("FC", "4F");
    l.density = 310;
    auto d = firn::density_of(l);
    CHECK(d.kg_m3 == 310);
    CHECK(d.source == DensitySource::measured);
}

TEST_CASE("without a density the hand hardness gives one", "[density]") {
    auto d = firn::density_of(layer("FC", "1F"));
    CHECK(d.source == DensitySource::hardness);
    CHECK(d.kg_m3 == 112 + 46 * 3);
}

TEST_CASE("without either the class gives a typical density", "[density]") {
    auto d = firn::density_of(layer("DH"));
    CHECK(d.source == DensitySource::typical);
    CHECK(d.kg_m3 == firn::estimate_density(GrainForm::parse("DH"), 2));
    CHECK(firn::typical_hardness(GrainForm::parse("MF")) == 4);
}

TEST_CASE("porosity is the share of the layer that is air or water", "[density]") {
    CHECK_THAT(firn::porosity(91.7), WithinAbs(0.9, 1e-12));
    CHECK(firn::porosity(firn::ice_density) == 0);
    CHECK(firn::porosity(2000) == 0);
    CHECK(firn::porosity(0) == 1);
}
