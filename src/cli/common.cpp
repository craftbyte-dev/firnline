#include "common.hpp"

#include <algorithm>
#include <format>

#include "firnline/pit_reader.hpp"
#include "firnline/table.hpp"

namespace firn::cli {

Format take_format(Args& args, std::initializer_list<Format> offered) {
    bool json = args.flag("json");
    bool csv = args.flag("csv");
    if (json && csv) {
        throw UsageError("--json and --csv cannot be given together");
    }
    Format f = json ? Format::json : csv ? Format::csv : Format::text;
    if (f != Format::text && std::find(offered.begin(), offered.end(), f) == offered.end()) {
        throw UsageError(std::string(json ? "--json" : "--csv") + " is not offered here");
    }
    return f;
}

Profile load_pit(const std::string& path, Streams& io) {
    if (path == "-") {
        return read_pit(io.in);
    }
    return read_pit_file(path);
}

std::string site_line(const Profile& p) {
    const Site& s = p.site();
    std::string out;
    auto add = [&](const std::string& part) {
        if (!out.empty()) {
            out += ", ";
        }
        out += part;
    };
    if (s.elevation) {
        add(std::format("elevation {} m", fixed(*s.elevation, 0)));
    }
    if (s.aspect) {
        add(std::format("aspect {}", compass_point(*s.aspect)));
    }
    if (s.slope) {
        add(std::format("slope {} deg", fixed(*s.slope, 0)));
    }
    if (s.air_temperature) {
        add(std::format("air {} C", fixed(*s.air_temperature, 1)));
    }
    add(std::format("snow height {} cm", fixed(p.height(), 0)));
    if (!s.sky.empty()) {
        add("sky " + s.sky);
    }
    if (!s.precipitation.empty()) {
        add("precipitation " + s.precipitation);
    }
    if (!s.wind.empty()) {
        add("wind " + s.wind);
    }
    return out;
}

void print_heading(const Profile& p, std::ostream& out) {
    const Site& s = p.site();
    std::string title = s.name.empty() ? "Unnamed pit" : s.name;
    if (!s.date.empty()) {
        title += ", " + s.date;
    }
    if (!s.observer.empty()) {
        title += ", observer " + s.observer;
    }
    out << title << '\n' << site_line(p) << "\n\n";
}

void write_site(JsonWriter& w, const Profile& p) {
    const Site& s = p.site();
    auto text_or_null = [&](std::string_view k, const std::string& v) {
        w.key(k);
        if (v.empty()) {
            w.null();
        } else {
            w.value(v);
        }
    };
    w.key("site").begin_object();
    text_or_null("name", s.name);
    text_or_null("date", s.date);
    text_or_null("observer", s.observer);
    w.field("elevation", s.elevation).field("aspect", s.aspect).field("slope", s.slope);
    w.field("air_temperature", s.air_temperature).field("hs", p.height());
    w.field("measured", s.measured_from_surface ? "from surface" : "from ground");
    text_or_null("sky", s.sky);
    text_or_null("precipitation", s.precipitation);
    text_or_null("wind", s.wind);
    w.end_object();
}

std::string_view source_name(DensitySource s) {
    switch (s) {
        case DensitySource::measured:
            return "weighed";
        case DensitySource::hardness:
            return "hardness";
        case DensitySource::typical:
            return "class";
    }
    return "";
}

double slope_for(const Profile& p, std::optional<double> given) {
    double slope = given.value_or(p.site().slope.value_or(0));
    if (slope < 0 || slope >= 90) {
        throw UsageError("--slope must be from 0 to below 90 degrees");
    }
    return slope;
}

std::string kpa(double pa) {
    return fixed(pa / 1000.0, 2);
}

}  // namespace firn::cli
