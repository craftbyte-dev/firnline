// Rules that hold for any pit, checked against pits built at random from a seed.

#include <algorithm>
#include <random>
#include <sstream>
#include <string>

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/generators/catch_generators_adapters.hpp>
#include <catch2/generators/catch_generators_random.hpp>

#include "firnline/caaml.hpp"
#include "firnline/hardness.hpp"
#include "firnline/heat.hpp"
#include "firnline/lemons.hpp"
#include "firnline/load.hpp"
#include "firnline/pcm.hpp"
#include "firnline/pit_reader.hpp"
#include "firnline/runout.hpp"
#include "firnline/settle.hpp"

namespace {

/// A pit of three to nine layers with random grains, sizes, hardness, densities and
/// temperatures, sometimes with a gap between layers.
firn::Profile random_pit(unsigned seed) {
    std::mt19937 rng(seed);
    auto pick = [&](int lo, int hi) { return std::uniform_int_distribution<int>(lo, hi)(rng); };
    const char* grains[] = {"PP", "DF", "RG", "FC", "DH", "SHsu", "MFcr", "RGxf", "FCxr"};
    const char* hands[] = {"F", "4F", "1F", "P", "K", "4F+", "1F-"};
    int layers = pick(3, 9);
    std::string text = "[layers]\n";
    int top = pick(60, 300);
    int hs = top;
    for (int i = 0; i < layers && top > 0; ++i) {
        int bottom = i + 1 == layers ? 0 : std::max(0, top - pick(1, 60));
        text += std::to_string(top) + " " + std::to_string(bottom) + " " + grains[pick(0, 8)] +
                " " + std::to_string(pick(1, 40) / 10.0) + " " + hands[pick(0, 6)] + " " +
                (pick(0, 3) == 0 ? std::string("-") : std::to_string(pick(60, 450))) + " D\n";
        top = bottom - (pick(0, 4) == 0 && bottom > 2 ? 2 : 0);
    }
    text += "[temperatures]\n" + std::to_string(hs) + " " + std::to_string(-pick(0, 200) / 10.0) +
            "\n" + std::to_string(hs / 2) + " " + std::to_string(-pick(0, 100) / 10.0) + "\n0 " +
            std::to_string(-pick(0, 20) / 10.0) + "\n";
    std::istringstream in(text);
    return firn::read_pit(in);
}

unsigned seed() {
    return GENERATE(take(40, random(1u, 4000000000u)));
}

}  // namespace

TEST_CASE("the weight above a height never grows going up", "[properties]") {
    auto p = random_pit(seed());
    double above = firn::stress_at(p, 0, 0).swe;
    for (double h = 0; h <= p.height(); h += 3) {
        double here = firn::stress_at(p, h, 0).swe;
        CHECK(here <= above + 1e-9);
        above = here;
    }
    CHECK(firn::stress_at(p, p.height(), 30).swe == 0);
    CHECK(firn::stress_at(p, 0, 0).swe == firn::total_swe(p));
}

TEST_CASE("settling keeps every layer's mass and its order", "[properties]") {
    auto p = random_pit(seed());
    auto s = firn::settle(p, {48, 1800, std::nullopt});
    double before = 0;
    double after = 0;
    for (std::size_t i = 0; i < s.layers.size(); ++i) {
        const auto& l = s.layers[i];
        before += l.start_density * l.layer->thickness();
        after += l.density * (l.top - l.bottom);
        CHECK(l.top - l.bottom <= l.layer->thickness() + 1e-9);
        CHECK(l.density <= firn::ice_density + 1e-9);
        if (i > 0) {
            CHECK(l.top <= s.layers[i - 1].bottom + 1e-9);
        }
    }
    CHECK(std::abs(before - after) < 1e-6 * before);
    CHECK(s.height <= p.height() + 1e-9);
}

TEST_CASE("heat conduction makes no new extremes", "[properties]") {
    auto p = random_pit(seed());
    firn::SurfaceForcing f{-8, 4, 12};
    auto run = firn::run_heat(p, f, {12, 600, 2, 10, std::nullopt});
    double coldest = std::min(*std::min_element(run.start.begin(), run.start.end()), -12.0);
    for (double t : run.end) {
        CHECK(t >= coldest - 1e-6);
        CHECK(t <= 0);
    }
}

TEST_CASE("lemons never outnumber what could be judged", "[properties]") {
    auto p = random_pit(seed());
    auto all = firn::interfaces(p);
    CHECK(all.size() < p.layers().size());
    for (const auto& i : all) {
        CHECK(i.sum() <= i.judged());
        CHECK(i.judged() <= firn::lemon_count);
        CHECK((i.weak == i.above || i.weak == i.below));
        CHECK(i.depth == p.height() - i.height);
    }
}

TEST_CASE("the CAAML export closes every element it opens", "[properties]") {
    auto p = random_pit(seed());
    std::ostringstream out;
    firn::write_caaml(p, out);
    std::string xml = out.str();
    auto count = [&](const std::string& what) {
        std::size_t n = 0;
        for (auto at = xml.find(what); at != std::string::npos; at = xml.find(what, at + 1)) {
            ++n;
        }
        return n;
    };
    CHECK(count("<caaml:") == count("</caaml:") + count("/>"));
}

TEST_CASE("any hardness index rounds to a code within a sixth of a step", "[properties]") {
    double index = GENERATE(take(60, random(0.67, 6.0)));
    auto h = firn::Hardness::nearest(index);
    CHECK(std::abs(h.index() - index) <= 1.0 / 6.0 + 1e-12);
    CHECK(firn::Hardness::parse(h.code()) == h);
}

TEST_CASE("a smaller alpha angle never runs out shorter", "[properties]") {
    std::mt19937 rng(seed());
    std::uniform_real_distribution<double> drop(5, 120);
    std::vector<firn::PathPoint> points{{0, 3000}};
    for (int i = 1; i <= 12; ++i) {
        double slope = 45.0 - i * 3.5;
        points.push_back({i * 100.0, points.back().elevation -
                                         100.0 * std::tan(slope * 3.14159265358979 / 180) -
                                         drop(rng) * 0.01});
    }
    firn::Path path(points);
    double last = 0;
    for (double alpha = 40; alpha >= 18; alpha -= 2) {
        auto r = firn::reach(path, alpha);
        if (!r.distance) {
            break;
        }
        CHECK(*r.distance >= last - 1e-9);
        last = *r.distance;
    }
}

TEST_CASE("less friction never stops an avalanche sooner", "[properties]") {
    std::mt19937 rng(seed());
    std::uniform_real_distribution<double> md(200, 4000);
    auto path = firn::parse_path("distance,elevation\n0,2500\n400,2150\n900,1900\n3000,1860\n");
    double ratio = md(rng);
    auto slick = firn::run_pcm(path, {0.18, ratio, 300});
    auto rough = firn::run_pcm(path, {0.3, ratio, 300});
    double far = slick.stop_distance.value_or(1e9);
    double near = rough.stop_distance.value_or(1e9);
    CHECK(near <= far);
    CHECK(rough.peak_speed <= slick.peak_speed);
}
