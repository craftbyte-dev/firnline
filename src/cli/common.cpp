#include "common.hpp"

#include <format>

#include "firnline/pit_reader.hpp"
#include "firnline/table.hpp"

namespace firn::cli {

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
