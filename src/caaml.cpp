#include "firnline/caaml.hpp"

#include <format>
#include <string>
#include <vector>

#include "firnline/chart.hpp"
#include "firnline/ram.hpp"

namespace firn {

namespace {

/// Elements written one per line, indented by their depth.
class Xml {
  public:
    explicit Xml(std::ostream& out) : out_(out) {}

    void open(std::string_view tag, std::string_view attributes = "") {
        indent();
        out_ << '<' << tag << (attributes.empty() ? "" : " ") << attributes << ">\n";
        open_.emplace_back(tag);
    }

    void close() {
        std::string tag = open_.back();
        open_.pop_back();
        indent();
        out_ << "</" << tag << ">\n";
    }

    void leaf(std::string_view tag, std::string_view text, std::string_view attributes = "") {
        indent();
        out_ << '<' << tag << (attributes.empty() ? "" : " ") << attributes << '>'
             << xml_escape(text) << "</" << tag << ">\n";
    }

    void empty(std::string_view tag) {
        indent();
        out_ << '<' << tag << "/>\n";
    }

  private:
    void indent() { out_ << std::string(open_.size() * 2, ' '); }

    std::ostream& out_;
    std::vector<std::string> open_;
};

std::string number(double v) {
    return std::format("{:g}", v);
}

/// "2025-02-11 10:40" becomes "2025-02-11T10:40:00"; anything else is left as it is.
std::string iso_time(const std::string& date) {
    if (date.size() == 16 && date[10] == ' ') {
        return date.substr(0, 10) + "T" + date.substr(11) + ":00";
    }
    if (date.size() == 10) {
        return date + "T00:00:00";
    }
    return date;
}

void failed_on(Xml& x, const Profile& p, const StabilityTest& t) {
    x.open("caaml:failedOn");
    if (t.height) {
        x.open("caaml:Layer");
        x.leaf("caaml:depthTop", number(p.depth_of(*t.height)), "uom=\"cm\"");
        x.close();
    }
    x.open("caaml:Results");
}

void test(Xml& x, const Profile& p, const StabilityTest& t) {
    static constexpr std::string_view names[] = {"caaml:ComprTest", "caaml:ExtColumnTest",
                                                 "caaml:RBlockTest", "caaml:PropSawTest",
                                                 "caaml:ShearFrameTest"};
    x.open(names[static_cast<int>(t.kind)]);
    if (!t.fractured()) {
        x.empty("caaml:noFailure");
        x.close();
        return;
    }
    failed_on(x, p, t);
    switch (t.kind) {
        case TestKind::compression:
            if (!t.character.empty()) {
                x.leaf(t.character[0] == 'Q' ? "caaml:shearQuality" : "caaml:fractureCharacter",
                       t.character);
            }
            x.leaf("caaml:testScore", t.score == 0 ? "CTV" : std::to_string(*t.score));
            break;
        case TestKind::extended_column:
            x.leaf("caaml:testScore", t.code());
            break;
        case TestKind::rutschblock:
            if (!t.character.empty()) {
                x.leaf("caaml:releaseType", t.character);
            }
            x.leaf("caaml:testScore", "RB" + std::to_string(*t.score));
            break;
        case TestKind::propagation_saw:
            x.leaf("caaml:fracturePropagation", t.propagation == Propagation::to_end ? "End"
                                                : t.propagation == Propagation::slab_fracture
                                                    ? "SF"
                                                    : "Arr");
            x.leaf("caaml:cutLength", number(*t.cut_cm), "uom=\"cm\"");
            x.leaf("caaml:columnLength", number(*t.column_cm), "uom=\"cm\"");
            break;
        case TestKind::shear_frame:
            // The 250 cm2 frame turns kPa into a force of 25 N for every kPa.
            x.leaf("caaml:failureForce", number(*t.strength * 25), "uom=\"N\"");
            break;
    }
    x.close();
    x.close();
    x.close();
}

}  // namespace

void write_caaml(const Profile& p, std::ostream& out) {
    const Site& s = p.site();
    out << "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n";
    Xml x(out);
    x.open("caaml:SnowProfile",
           "xmlns:caaml=\"http://caaml.org/Schemas/SnowProfileIACS/v6.0.3\" "
           "xmlns:gml=\"http://www.opengis.net/gml\" gml:id=\"firnline-profile\"");
    x.open("caaml:timeRef");
    x.leaf("caaml:recordTime", iso_time(s.date));
    x.close();
    x.open("caaml:srcRef");
    x.open("caaml:Person", "gml:id=\"observer\"");
    x.leaf("caaml:name", s.observer.empty() ? "unknown" : s.observer);
    x.close();
    x.close();
    x.open("caaml:locRef", "gml:id=\"location\"");
    x.leaf("caaml:name", s.name.empty() ? "unnamed pit" : s.name);
    if (s.elevation) {
        x.open("caaml:validElevation");
        x.open("caaml:ElevationPosition", "uom=\"m\"");
        x.leaf("caaml:position", number(*s.elevation));
        x.close();
        x.close();
    }
    if (s.aspect) {
        x.open("caaml:validAspect");
        x.open("caaml:AspectPosition");
        x.leaf("caaml:position", compass_point(*s.aspect));
        x.close();
        x.close();
    }
    if (s.slope) {
        x.open("caaml:validSlopeAngle");
        x.open("caaml:SlopeAnglePosition", "uom=\"deg\"");
        x.leaf("caaml:position", number(*s.slope));
        x.close();
        x.close();
    }
    x.close();

    x.open("caaml:snowProfileResultsOf");
    x.open("caaml:SnowProfileMeasurements", "dir=\"top down\"");
    if (!s.sky.empty() || !s.precipitation.empty()) {
        x.open("caaml:weatherCond");
        if (!s.sky.empty()) {
            x.leaf("caaml:skyCond", s.sky);
        }
        if (!s.precipitation.empty()) {
            x.leaf("caaml:precipTI", s.precipitation);
        }
        x.close();
    }
    if (s.air_temperature) {
        x.leaf("caaml:airTempPres", number(*s.air_temperature), "uom=\"degC\"");
    }
    x.open("caaml:hS");
    x.open("caaml:Components");
    x.leaf("caaml:height", number(p.height()), "uom=\"cm\"");
    x.close();
    x.close();

    x.open("caaml:stratProfile");
    for (const auto& l : p.layers()) {
        x.open("caaml:Layer");
        x.leaf("caaml:depthTop", number(p.depth_of(l.top)), "uom=\"cm\"");
        x.leaf("caaml:thickness", number(l.thickness()), "uom=\"cm\"");
        x.leaf("caaml:grainFormPrimary", l.form.code());
        if (l.secondary) {
            x.leaf("caaml:grainFormSecondary", l.secondary->code());
        }
        if (l.size) {
            x.open("caaml:grainSize", "uom=\"mm\"");
            x.open("caaml:Components");
            x.leaf("caaml:avg", number(l.size->average()));
            x.leaf("caaml:avgMax", number(l.size->largest));
            x.close();
            x.close();
        }
        if (l.hardness) {
            x.leaf("caaml:hardness", l.hardness->code(), "uom=\"\"");
        }
        x.leaf("caaml:wetness", l.wetness.code(), "uom=\"\"");
        if (!l.comment.empty()) {
            x.open("caaml:metaData");
            x.leaf("caaml:comment", l.comment);
            x.close();
        }
        x.close();
    }
    x.close();

    if (!p.temperatures().empty()) {
        x.open("caaml:tempProfile", "uomDepth=\"cm\" uomTemp=\"degC\"");
        for (const auto& t : p.temperatures()) {
            x.open("caaml:Obs");
            x.leaf("caaml:depth", number(p.depth_of(t.height)));
            x.leaf("caaml:snowTemp", number(t.celsius));
            x.close();
        }
        x.close();
    }

    bool weighed = false;
    for (const auto& l : p.layers()) {
        weighed = weighed || l.density.has_value();
    }
    if (weighed) {
        x.open("caaml:densityProfile",
               "uomDepthTop=\"cm\" uomThickness=\"cm\" uomDensity=\"kgm-3\"");
        for (const auto& l : p.layers()) {
            if (!l.density) {
                continue;
            }
            x.open("caaml:Layer");
            x.leaf("caaml:depthTop", number(p.depth_of(l.top)));
            x.leaf("caaml:thickness", number(l.thickness()));
            x.leaf("caaml:density", number(*l.density));
            x.close();
        }
        x.close();
    }

    if (p.ram() && !p.ram()->steps.empty()) {
        x.open("caaml:hardnessProfile", "uomDepthTop=\"cm\" uomThickness=\"cm\" uomHardness=\"N\"");
        x.open("caaml:MetaData");
        x.leaf("caaml:methodOfMeas", "Ram Sonde");
        x.close();
        for (const auto& r : ram_layers(*p.ram())) {
            x.open("caaml:Layer");
            x.leaf("caaml:depthTop", number(r.top_depth));
            x.leaf("caaml:thickness", number(r.bottom_depth - r.top_depth));
            x.leaf("caaml:hardness", std::format("{:.0f}", r.resistance));
            x.close();
        }
        x.close();
    }

    if (!p.tests().empty()) {
        x.open("caaml:stbTests");
        for (const auto& t : p.tests()) {
            test(x, p, t);
        }
        x.close();
    }
    x.close();
    x.close();
    x.close();
}

}  // namespace firn
