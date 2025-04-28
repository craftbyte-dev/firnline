#include "firnline/pit_reader.hpp"

#include <algorithm>
#include <optional>
#include <string>
#include <vector>

#include "firnline/error.hpp"
#include "firnline/lines.hpp"
#include "firnline/text.hpp"

namespace firn {

namespace {

enum class Section { none, site, layers, temperatures, tests, ram };

struct Reader {
    Site site;
    std::optional<double> hs;
    bool from_surface = false;
    bool imperial = false;
    std::vector<Layer> layers;
    Observations observations;
    Section section = Section::none;
    int line = 0;

    [[noreturn]] void fail(const std::string& message) const { throw InputError(message, line); }

    double number(std::string_view field, const char* what) const {
        auto v = text::number(field);
        if (!v) {
            fail(std::string(what) + " '" + std::string(field) + "' is not a number");
        }
        return *v;
    }

    template <typename F>
    auto rethrow(F&& read) const {
        try {
            return read();
        } catch (const InputError& e) {
            if (e.line() > 0) {
                throw;
            }
            fail(e.what());
        }
    }

    void header(std::string_view s) {
        std::string_view name = text::trim(s.substr(1, s.size() - 2));
        if (text::iequals(name, "site")) {
            section = Section::site;
        } else if (text::iequals(name, "layers")) {
            section = Section::layers;
        } else if (text::iequals(name, "temperatures")) {
            section = Section::temperatures;
        } else if (text::iequals(name, "tests")) {
            section = Section::tests;
        } else if (text::iequals(name, "ram")) {
            section = Section::ram;
            if (!observations.ram) {
                observations.ram = RamProfile{};
            }
        } else {
            fail("unknown section [" + std::string(name) + "]");
        }
    }

    void site_line(std::string_view s) {
        auto eq = s.find('=');
        if (eq == std::string_view::npos) {
            fail("expected 'key = value' in [site]");
        }
        std::string key = text::lower(text::trim(s.substr(0, eq)));
        std::string_view value = text::trim(s.substr(eq + 1));
        if (value.empty()) {
            fail("'" + key + "' has no value");
        }
        if (key == "name") {
            site.name = value;
        } else if (key == "date") {
            site.date = value;
        } else if (key == "observer") {
            site.observer = value;
        } else if (key == "elevation") {
            site.elevation = number(value, "elevation");
        } else if (key == "aspect") {
            site.aspect = rethrow([&] { return parse_aspect(value); });
        } else if (key == "slope") {
            double v = number(value, "slope");
            if (v < 0 || v >= 90) {
                fail("slope must be from 0 to below 90 degrees");
            }
            site.slope = v;
        } else if (key == "air") {
            site.air_temperature = number(value, "air temperature");
        } else if (key == "hs") {
            hs = number(value, "hs");
        } else if (key == "units") {
            if (text::iequals(value, "imperial")) {
                imperial = true;
            } else if (text::iequals(value, "metric")) {
                imperial = false;
            } else {
                fail("units are 'metric' or 'imperial'");
            }
        } else if (key == "measured") {
            if (text::iequals(value, "from surface")) {
                from_surface = true;
            } else if (text::iequals(value, "from ground")) {
                from_surface = false;
            } else {
                fail("measured is 'from ground' or 'from surface'");
            }
        } else {
            fail("unknown key '" + key + "' in [site]");
        }
    }

    void layer_line(std::string_view s) {
        auto f = text::fields(s);
        if (f.size() < 7) {
            fail("a layer needs top, bottom, grain, size, hardness, density and wetness");
        }
        auto grains = text::split(f[2], '/');
        if (grains.size() > 2) {
            fail("a layer takes at most a primary and a secondary grain form");
        }
        Layer layer(rethrow([&] { return GrainForm::parse(grains[0]); }));
        if (grains.size() == 2) {
            layer.secondary = rethrow([&] { return GrainForm::parse(grains[1]); });
        }
        layer.top = number(f[0], "top");
        layer.bottom = number(f[1], "bottom");
        if (f[3] != "-") {
            layer.size = rethrow([&] { return GrainSize::parse(f[3]); });
        }
        if (f[4] != "-") {
            layer.hardness = rethrow([&] { return Hardness::parse(f[4]); });
        }
        if (f[5] != "-") {
            double rho = number(f[5], "density");
            if (rho <= 0 || rho > 917) {
                fail("density must lie above 0 and at most 917 kg/m3, the density of ice");
            }
            layer.density = rho;
        }
        if (f[6] != "-") {
            layer.wetness = rethrow([&] { return Wetness::parse(f[6]); });
        }
        if (f.size() > 7) {
            // The comment keeps the observer's own spacing from its first word to its last.
            const char* from = f[7].data();
            const char* to = f.back().data() + f.back().size();
            layer.comment = std::string(from, static_cast<std::size_t>(to - from));
        }
        layers.push_back(std::move(layer));
    }

    void temperature_line(std::string_view s) {
        auto f = text::fields(s);
        if (f.size() != 2) {
            fail("a temperature reading is a height and a temperature");
        }
        observations.temperatures.push_back({number(f[0], "height"), number(f[1], "temperature")});
    }

    void ram_line(std::string_view s) {
        RamProfile& ram = *observations.ram;
        auto eq = s.find('=');
        if (eq != std::string_view::npos) {
            std::string key = text::lower(text::trim(s.substr(0, eq)));
            double kg = number(text::trim(s.substr(eq + 1)), key.c_str());
            if (key == "hammer") {
                ram.hammer_kg = kg;
            } else if (key == "tube") {
                ram.tube_kg = kg;
            } else {
                fail("unknown key '" + key + "' in [ram], expected hammer or tube");
            }
            return;
        }
        auto f = text::fields(s);
        if (f.size() != 3) {
            fail("a ram step is drops, fall and depth reached, such as 4 20 35");
        }
        auto drops = text::integer(f[0]);
        if (!drops) {
            fail("drops '" + std::string(f[0]) + "' is not a whole number");
        }
        ram.steps.push_back({*drops, number(f[1], "fall"), number(f[2], "depth")});
    }

    void read(std::string_view all) {
        for (const auto& l : text::lines(all)) {
            line = l.number;
            std::string_view s = text::strip_comment(l.text);
            if (s.empty()) {
                continue;
            }
            if (s.front() == '[' && s.back() == ']') {
                header(s);
            } else if (section == Section::site) {
                site_line(s);
            } else if (section == Section::layers) {
                layer_line(s);
            } else if (section == Section::temperatures) {
                temperature_line(s);
            } else if (section == Section::ram) {
                ram_line(s);
            } else if (section == Section::tests) {
                observations.tests.push_back(rethrow([&] { return StabilityTest::parse(s); }));
            } else {
                fail("expected a section such as [site] or [layers] first");
            }
        }
    }
};

}  // namespace

namespace {

constexpr double inch = 2.54;
constexpr double foot = 0.3048;

double celsius(double fahrenheit) {
    return (fahrenheit - 32) * 5 / 9;
}

/// Turns a pit kept in inches, feet and degrees Fahrenheit into centimetres, metres and degrees
/// Celsius. Grain sizes stay in millimetres and densities in kg/m3, as field books keep them.
void to_metric(Reader& r) {
    Site& s = r.site;
    if (s.elevation) {
        s.elevation = *s.elevation * foot;
    }
    if (s.air_temperature) {
        s.air_temperature = celsius(*s.air_temperature);
    }
    if (r.hs) {
        r.hs = *r.hs * inch;
    }
    for (auto& l : r.layers) {
        l.top *= inch;
        l.bottom *= inch;
    }
    for (auto& t : r.observations.temperatures) {
        t.height *= inch;
        t.celsius = celsius(t.celsius);
    }
    for (auto& t : r.observations.tests) {
        for (auto* v : {&t.depth, &t.height, &t.cut_cm, &t.column_cm}) {
            if (*v) {
                **v *= inch;
            }
        }
    }
    if (r.observations.ram) {
        for (auto& step : r.observations.ram->steps) {
            step.fall_cm *= inch;
            step.depth_cm *= inch;
        }
    }
}

/// Turns depths below the surface into heights above the ground for a pit recorded from the top
/// down, where a layer's first column is the depth of its top and the second that of its bottom.
void flip(Reader& r) {
    if (!r.hs) {
        throw InputError("a pit measured from the surface needs its hs");
    }
    double hs = *r.hs;
    for (auto& l : r.layers) {
        double top = hs - l.top;
        double bottom = hs - l.bottom;
        l.top = top;
        l.bottom = bottom;
    }
    for (auto& t : r.observations.temperatures) {
        t.height = hs - t.height;
    }
}

}  // namespace

Profile parse_pit(std::string_view text) {
    Reader r;
    r.read(text);
    if (r.layers.empty()) {
        throw InputError("the pit file has no layers");
    }
    if (r.imperial) {
        to_metric(r);
    }
    if (r.from_surface) {
        flip(r);
        r.site.measured_from_surface = true;
    }
    double height = r.hs.value_or(0);
    if (!r.hs) {
        for (const auto& l : r.layers) {
            height = std::max(height, l.top);
        }
    }
    return Profile(std::move(r.site), height, std::move(r.layers), std::move(r.observations));
}

Profile read_pit(std::istream& in) {
    return parse_pit(text::read_all(in));
}

Profile read_pit_file(const std::filesystem::path& path) {
    return parse_pit(text::read_file(path));
}

}  // namespace firn
