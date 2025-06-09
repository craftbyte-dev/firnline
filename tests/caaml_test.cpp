#include "firnline/caaml.hpp"

#include <sstream>
#include <string>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "firnline/pit_reader.hpp"

using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::EndsWith;
using Catch::Matchers::StartsWith;

namespace {

std::string caaml(const char* pit) {
    std::ostringstream out;
    firn::write_caaml(firn::parse_pit(pit), out);
    return out.str();
}

const char* const pit = R"([site]
name = Col des Marmottes
date = 2025-02-11 10:40
observer = M & R
elevation = 2380
aspect = NE
slope = 36
air = -6.5
sky = SCT
precipitation = NIL
hs = 120
[layers]
120 100 PP 1 F 80 D
100 98 SHsu 3-5 F- - D buried 2 Feb
98 0 FC/DH 1-2 4F+ 250 D
[temperatures]
120 -9
20 -1.5
[tests]
ECTP12 down 22
CT13 SP down 22
CTN
RB4 WB down 22
PST 35/100 End down 22
SF 0.8 down 22
)";

}  // namespace

TEST_CASE("the export is a CAAML 6 snow profile document", "[caaml]") {
    auto xml = caaml(pit);
    CHECK_THAT(xml, StartsWith("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<caaml:SnowProfile "
                               "xmlns:caaml=\"http://caaml.org/Schemas/SnowProfileIACS/v6.0.3\""));
    CHECK_THAT(xml, EndsWith("</caaml:SnowProfile>\n"));
}

TEST_CASE("time, observer and location are written", "[caaml]") {
    auto xml = caaml(pit);
    CHECK_THAT(xml, ContainsSubstring("<caaml:recordTime>2025-02-11T10:40:00</caaml:recordTime>"));
    CHECK_THAT(xml, ContainsSubstring("<caaml:name>M &amp; R</caaml:name>"));
    CHECK_THAT(xml, ContainsSubstring("<caaml:position>2380</caaml:position>"));
    CHECK_THAT(xml, ContainsSubstring("<caaml:position>NE</caaml:position>"));
    CHECK_THAT(xml, ContainsSubstring("<caaml:position>36</caaml:position>"));
    CHECK_THAT(xml, ContainsSubstring("<caaml:airTempPres uom=\"degC\">-6.5</caaml:airTempPres>"));
}

TEST_CASE("layers are written top down by depth", "[caaml]") {
    auto xml = caaml(pit);
    CHECK_THAT(xml, ContainsSubstring(
                        "        <caaml:Layer>\n"
                        "          <caaml:depthTop uom=\"cm\">20</caaml:depthTop>\n"
                        "          <caaml:thickness uom=\"cm\">2</caaml:thickness>\n"
                        "          <caaml:grainFormPrimary>SHsu</caaml:grainFormPrimary>\n"));
    CHECK_THAT(xml, ContainsSubstring("<caaml:grainFormSecondary>DH</caaml:grainFormSecondary>"));
    CHECK_THAT(xml, ContainsSubstring("<caaml:avg>4</caaml:avg>"));
    CHECK_THAT(xml, ContainsSubstring("<caaml:avgMax>5</caaml:avgMax>"));
    CHECK_THAT(xml, ContainsSubstring("<caaml:hardness uom=\"\">4F+</caaml:hardness>"));
    CHECK_THAT(xml, ContainsSubstring("<caaml:comment>buried 2 Feb</caaml:comment>"));
}

TEST_CASE("temperatures and weighed densities have their own profiles", "[caaml]") {
    auto xml = caaml(pit);
    CHECK_THAT(xml, ContainsSubstring("<caaml:depth>100</caaml:depth>\n"
                                      "          <caaml:snowTemp>-1.5</caaml:snowTemp>"));
    CHECK_THAT(xml, ContainsSubstring("<caaml:densityProfile"));
    CHECK_THAT(xml, ContainsSubstring("<caaml:density>250</caaml:density>"));
    auto bare = caaml("[layers]\n50 0 RG 1 1F - D\n");
    CHECK_FALSE(bare.find("densityProfile") != std::string::npos);
    CHECK_FALSE(bare.find("tempProfile") != std::string::npos);
    CHECK_FALSE(bare.find("stbTests") != std::string::npos);
    CHECK_THAT(bare, ContainsSubstring("<caaml:recordTime></caaml:recordTime>"));
}

TEST_CASE("each kind of stability test has its element", "[caaml]") {
    auto xml = caaml(pit);
    CHECK_THAT(xml, ContainsSubstring("<caaml:testScore>ECTP12</caaml:testScore>"));
    CHECK_THAT(xml, ContainsSubstring("<caaml:fractureCharacter>SP</caaml:fractureCharacter>\n"
                                      "              <caaml:testScore>13</caaml:testScore>"));
    CHECK_THAT(xml, ContainsSubstring("<caaml:ComprTest>\n          <caaml:noFailure/>"));
    CHECK_THAT(xml, ContainsSubstring("<caaml:releaseType>WB</caaml:releaseType>"));
    CHECK_THAT(xml, ContainsSubstring("<caaml:cutLength uom=\"cm\">35</caaml:cutLength>"));
    CHECK_THAT(xml, ContainsSubstring("<caaml:failureForce uom=\"N\">20</caaml:failureForce>"));
    CHECK_THAT(xml, ContainsSubstring("<caaml:depthTop uom=\"cm\">22</caaml:depthTop>"));
}

TEST_CASE("a failure without a depth keeps its result", "[caaml]") {
    auto xml = caaml("[layers]\n50 0 RG 1 1F - D\n[tests]\nECTP9\n");
    CHECK_THAT(xml, ContainsSubstring("<caaml:failedOn>\n            <caaml:Results>\n"
                                      "              <caaml:testScore>ECTP9</caaml:testScore>"));
}

TEST_CASE("the weather at the pit is written with the measurements", "[caaml]") {
    auto xml = caaml(pit);
    CHECK_THAT(xml,
               ContainsSubstring("<caaml:weatherCond>\n        <caaml:skyCond>SCT</caaml:skyCond>\n"
                                 "        <caaml:precipTI>NIL</caaml:precipTI>\n"));
}

TEST_CASE("a ram profile is written as a hardness profile in newtons", "[caaml]") {
    auto xml = caaml("[layers]\n50 0 RG 1 1F 250 D\n[ram]\n0 0 10\n3 20 25\n");
    CHECK_THAT(xml,
               ContainsSubstring("<caaml:hardnessProfile uomDepthTop=\"cm\" uomThickness=\"cm\" "
                                 "uomHardness=\"N\">"));
    CHECK_THAT(xml, ContainsSubstring("<caaml:methodOfMeas>Ram Sonde</caaml:methodOfMeas>"));
    CHECK_THAT(xml, ContainsSubstring("<caaml:depthTop>10</caaml:depthTop>\n"
                                      "          <caaml:thickness>15</caaml:thickness>\n"
                                      "          <caaml:hardness>59</caaml:hardness>"));
}
