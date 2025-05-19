#include "firnline/chart.hpp"

#include <sstream>
#include <stdexcept>
#include <string>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "firnline/pit_reader.hpp"

using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::EndsWith;
using Catch::Matchers::StartsWith;

namespace {

std::size_t count(const std::string& s, const std::string& what) {
    std::size_t n = 0;
    for (auto at = s.find(what); at != std::string::npos; at = s.find(what, at + 1)) {
        ++n;
    }
    return n;
}

std::string chart(const char* pit, firn::ChartOptions o = {}) {
    std::ostringstream out;
    firn::write_chart(firn::parse_pit(pit), out, o);
    return out.str();
}

const char* const pit = R"([site]
name = Lac & Col <north>
hs = 100
[layers]
100 80 PP 1 F 80 D
80 79 SHsu 4 - - D
79 0 FC 1.5 1F 260 D
[temperatures]
100 -12
50 -6
0 -1
[tests]
ECTP12 down 21
ECTX
)";

}  // namespace

TEST_CASE("the chart is one SVG document with a title", "[chart]") {
    auto svg = chart(pit);
    CHECK_THAT(svg, StartsWith("<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"640\" "
                               "height=\"720\""));
    CHECK_THAT(svg, EndsWith("</svg>\n"));
    CHECK(count(svg, "<svg") == 1);
    CHECK_THAT(svg, ContainsSubstring("<title>Lac &amp; Col &lt;north&gt;</title>"));
}

TEST_CASE("each layer is a bar coloured by its grains", "[chart]") {
    auto svg = chart(pit);
    auto layers = svg.substr(svg.find("<g class=\"layers\""));
    layers = layers.substr(0, layers.find("</g>"));
    CHECK(count(layers, "<rect") == 3);
    CHECK_THAT(layers, ContainsSubstring("fill=\"#00ff00\""));
    CHECK_THAT(layers, ContainsSubstring("fill=\"#ff00ff\" fill-opacity=\"0.4\""));
    CHECK_THAT(layers, ContainsSubstring("fill=\"#add8e6\""));
    // Fist hardness reaches a sixth of the plot from the right edge.
    CHECK_THAT(layers, ContainsSubstring("<rect x=\"442.7\" y=\"48.0\" width=\"77.3\""));
    CHECK_THAT(layers, ContainsSubstring("height=\"124.0\""));
}

TEST_CASE("grain codes, temperatures and tests are drawn", "[chart]") {
    auto svg = chart(pit);
    CHECK(count(svg, "dominant-baseline=\"middle\">SHsu</text>") == 1);
    CHECK_THAT(svg, ContainsSubstring("<polyline class=\"temperature\""));
    CHECK_THAT(svg, ContainsSubstring("points=\"148.8,48.0 334.4,358.0 489.1,668.0\""));
    CHECK(count(svg, ">ECTP12</text>") == 1);
    CHECK(count(svg, "ECTX") == 0);
}

TEST_CASE("the temperature scale reaches past the coldest reading", "[chart]") {
    auto svg = chart(pit);
    CHECK_THAT(svg, ContainsSubstring(">-10</text>"));
    CHECK_THAT(svg, ContainsSubstring(">-15</text>"));
    CHECK_FALSE(svg.find(">-20</text>") != std::string::npos);
}

TEST_CASE("height ticks are spaced to fit the pit", "[chart]") {
    auto svg = chart(pit);
    CHECK_THAT(svg, ContainsSubstring(">0</text>"));
    CHECK_THAT(svg, ContainsSubstring(">100</text>"));
    auto deep = chart("[layers]\n420 0 DH 3 1F 300 D\n");
    CHECK_THAT(deep, ContainsSubstring(">400</text>"));
    CHECK_FALSE(deep.find(">410</text>") != std::string::npos);
}

TEST_CASE("pits without temperatures draw no temperature line", "[chart]") {
    auto svg = chart("[layers]\n50 0 RG 1 1F 250 D\n");
    CHECK(count(svg, "<polyline") == 0);
}

TEST_CASE("a chart too small to draw is refused", "[chart]") {
    CHECK_THROWS_AS(chart(pit, {200, 720}), std::invalid_argument);
    CHECK_THROWS_AS(chart(pit, {640, 150}), std::invalid_argument);
}

TEST_CASE("grain colours follow the classification and text is escaped", "[chart]") {
    CHECK(firn::grain_colour(firn::GrainClass::DH) == "#0000ff");
    CHECK(firn::grain_colour(firn::GrainClass::MF) == "#ff0000");
    CHECK(firn::xml_escape("a\"b'c") == "a&quot;b&apos;c");
}

TEST_CASE("a ram profile is drawn as a stepped line on the hardness scale", "[chart]") {
    auto svg = chart("[layers]\n100 0 RG 1 1F 250 D\n[ram]\n0 0 10\n3 20 30\n");
    REQUIRE(svg.find("<polyline class=\"ram\"") != std::string::npos);
    auto ram = svg.substr(svg.find("<polyline class=\"ram\""));
    ram = ram.substr(0, ram.find("/>"));
    // Two steps, each drawn from its top to its bottom.
    CHECK(count(ram, ",") == 4);
    CHECK_THAT(ram, ContainsSubstring("points=\""));
    CHECK(count(chart(pit), "class=\"ram\"") == 0);
}

TEST_CASE("interfaces with five or more lemons are marked", "[chart]") {
    auto svg = chart(R"([layers]
120 95 PP 1 F 80 D
95 70 RG 0.5 1F 220 D
70 68 SHsu 3-5 F 150 D
68 0 FC 1-1.5 4F 250 D
)");
    CHECK(count(svg, "<circle") == 2);
    CHECK_THAT(svg, ContainsSubstring("<title>6 lemons at 50 cm deep</title>"));
    CHECK_THAT(svg, ContainsSubstring("<title>5 lemons at 52 cm deep</title>"));
    CHECK(count(chart("[layers]\n50 0 RG 1 1F 250 D\n"), "<circle") == 0);
}

TEST_CASE("the legend shows each grain class in the pit once", "[chart]") {
    auto svg = chart(pit);
    auto legend = svg.substr(svg.find("<g class=\"legend\">"));
    legend = legend.substr(0, legend.find("</g>"));
    CHECK(count(legend, "<rect") == 3);
    CHECK_THAT(legend, ContainsSubstring(">PP</text>"));
    CHECK_THAT(legend, ContainsSubstring(">SH</text>"));
    CHECK_THAT(legend, ContainsSubstring(">FC</text>"));
    CHECK(legend.find(">PP</text>") < legend.find(">FC</text>"));
    CHECK(legend.find(">FC</text>") < legend.find(">SH</text>"));
}
