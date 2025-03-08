#include "firnline/cli.hpp"

#include <array>
#include <format>
#include <optional>
#include <string_view>

#include "args.hpp"
#include "firnline/error.hpp"
#include "firnline/lemons.hpp"
#include "firnline/load.hpp"
#include "firnline/pit_reader.hpp"
#include "firnline/rating.hpp"
#include "firnline/skier.hpp"
#include "firnline/table.hpp"
#include "firnline/thermal.hpp"

#ifndef FIRNLINE_VERSION
#define FIRNLINE_VERSION "unknown"
#endif

namespace firn::cli {

namespace {

struct Streams {
    std::istream& in;
    std::ostream& out;
};

struct Command {
    std::string_view name;
    std::string_view summary;
    std::string_view usage;
    int (*run)(Args&, Streams&);
};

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

int profile_command(Args& args, Streams& io) {
    auto files = args.finish(1, 1);
    Profile p = load_pit(files[0], io);
    print_heading(p, io.out);
    Table t;
    t.column("top").column("bottom").column("depth");
    t.column("grain", Table::Align::left).column("size", Table::Align::left);
    t.column("hand", Table::Align::left).column("density").column("water", Table::Align::left);
    t.column("comment", Table::Align::left);
    for (const auto& l : p.layers()) {
        t.row({fixed(l.top, 0), fixed(l.bottom, 0), fixed(p.depth_of(l.top), 0), l.grain_code(),
               l.size ? l.size->code() : "-", l.hardness ? l.hardness->code() : "-",
               fixed_or_dash(l.density, 0), l.wetness.code(), l.comment});
    }
    t.print(io.out);
    auto gaps = p.gaps();
    io.out << '\n' << p.layers().size() << (p.layers().size() == 1 ? " layer" : " layers");
    if (!gaps.empty()) {
        double missing = 0;
        for (const auto& g : gaps) {
            missing += g.top - g.bottom;
        }
        io.out << std::format(", {} cm in {} not described", fixed(missing, 0),
                              gaps.size() == 1 ? "1 gap" : std::to_string(gaps.size()) + " gaps");
    }
    io.out << '\n';
    return 0;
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

int lemons_command(Args& args, Streams& io) {
    auto files = args.finish(1, 1);
    Profile p = load_pit(files[0], io);
    print_heading(p, io.out);
    auto all = interfaces(p);
    if (all.empty()) {
        io.out << "no two layers touch, so there are no interfaces to judge\n";
        return 0;
    }
    Table t;
    t.column("depth").column("height").column("over", Table::Align::left);
    t.column("under", Table::Align::left).column("weak", Table::Align::left);
    t.column("lemons", Table::Align::left).column("flags", Table::Align::left);
    for (const auto& i : all) {
        std::string flags;
        for (int k = 0; k < lemon_count; ++k) {
            if (i.flags[k]) {
                flags +=
                    (flags.empty() ? "" : ", ") + std::string(lemon_name(static_cast<Lemon>(k)));
            }
        }
        std::string sum = std::format("{} of {}", i.sum(), i.judged());
        if (i.critical()) {
            sum += " !";
        }
        t.row({fixed(i.depth, 0), fixed(i.height, 0), i.above->grain_code(), i.below->grain_code(),
               i.weak == i.above ? "over" : "under", sum, flags});
    }
    t.print(io.out);
    auto w = worst_interface(p);
    io.out << std::format("\nmost lemons: {} at {} cm deep{}\n", w->sum(), fixed(w->depth, 0),
                          w->critical() ? ", a structural weakness worth testing" : "");
    return 0;
}

int load_command(Args& args, Streams& io) {
    auto given = args.number("slope");
    auto files = args.finish(1, 1);
    Profile p = load_pit(files[0], io);
    double slope = slope_for(p, given);
    print_heading(p, io.out);
    Table t;
    t.column("top").column("bottom").column("density").column("from", Table::Align::left);
    t.column("swe mm").column("above mm").column("normal kPa").column("shear kPa");
    for (const auto& row : load_table(p, slope)) {
        t.row({fixed(row.layer->top, 0), fixed(row.layer->bottom, 0), fixed(row.density.kg_m3, 0),
               std::string(source_name(row.density.source)), fixed(row.swe, 1),
               fixed(row.bottom.swe, 1), kpa(row.bottom.normal), kpa(row.bottom.shear)});
    }
    t.print(io.out);
    io.out << std::format("\nwater equivalent {} mm, bulk density {} kg/m3, slope {} deg\n",
                          fixed(total_swe(p), 0), fixed(bulk_density(p), 0), fixed(slope, 0));
    return 0;
}

int skier_command(Args& args, Streams& io) {
    auto given = args.number("slope");
    double penetration = args.number("penetration").value_or(0);
    auto files = args.finish(1, 1);
    if (penetration < 0) {
        throw UsageError("--penetration cannot be negative");
    }
    Profile p = load_pit(files[0], io);
    double slope = slope_for(p, given);
    print_heading(p, io.out);
    auto all = skier_indices(p, slope, penetration);
    if (all.empty()) {
        io.out << "no shear frame tests with a depth were recorded\n";
        return 0;
    }
    Table t;
    t.column("depth").column("strength kPa").column("slab kPa").column("skier kPa");
    t.column("natural").column("SK38").column("", Table::Align::left);
    for (const auto& i : all) {
        auto natural = i.natural_index();
        t.row({fixed(i.depth, 0), kpa(i.strength), kpa(i.slab_shear), kpa(i.skier_shear),
               natural ? fixed(*natural, 2) : "-", fixed(i.sk38, 2),
               i.sk38 < 1 ? "a skier can overload it" : ""});
    }
    t.print(io.out);
    io.out << std::format(
        "\nstrength is the frame reading times 0.65; slab and skier shear are on {} deg, natural "
        "is on {} deg\n",
        fixed(reference_slope, 0), fixed(slope, 0));
    return 0;
}

int temperature_command(Args& args, Streams& io) {
    auto files = args.finish(1, 1);
    Profile p = load_pit(files[0], io);
    print_heading(p, io.out);
    if (p.temperatures().empty()) {
        io.out << "no snow temperatures were recorded\n";
        return 0;
    }
    auto gradients = reading_gradients(p);
    Table t;
    t.column("height").column("depth").column("temp C").column("gradient C/m");
    t.column("", Table::Align::left);
    for (std::size_t i = 0; i < p.temperatures().size(); ++i) {
        const auto& r = p.temperatures()[i];
        std::vector<std::string> row{fixed(r.height, 0), fixed(p.depth_of(r.height), 0),
                                     fixed(r.celsius, 1)};
        if (i > 0) {
            const auto& g = gradients[i - 1];
            row.push_back(fixed(g.per_m, 1));
            row.push_back(g.strong() ? "strong" : "");
        }
        t.row(row);
    }
    t.print(io.out);
    io.out << "\ngradients are from the reading above; strong means at least "
           << fixed(strong_gradient, 0) << " C/m, where facets grow\n";
    if (auto near = near_surface_gradient(p)) {
        io.out << std::format("near surface: {} C/m from {} to {} cm{}\n", fixed(near->per_m, 1),
                              fixed(near->top, 0), fixed(near->bottom, 0),
                              near->strong() ? ", strong enough to facet the surface snow" : "");
    }
    return 0;
}

int tests_command(Args& args, Streams& io) {
    auto files = args.finish(1, 1);
    Profile p = load_pit(files[0], io);
    print_heading(p, io.out);
    if (p.tests().empty()) {
        io.out << "no stability tests were recorded\n";
        return 0;
    }
    auto rated = rate_tests(p);
    Table t;
    t.column("result", Table::Align::left).column("depth").column("height");
    t.column("layer", Table::Align::left).column("rating", Table::Align::left);
    t.column("why", Table::Align::left);
    for (const auto& r : rated) {
        const auto& test = *r.test;
        std::string rating = r.rating ? std::string(rating_name(r.rating->rating)) : "-";
        if (r.rating && r.rating->propagation_likely) {
            rating += ", propagates";
        }
        t.row({test.code(), test.height ? fixed(p.depth_of(*test.height), 0) : "-",
               fixed_or_dash(test.height, 0), r.layer ? r.layer->grain_code() : "-", rating,
               r.rating ? r.rating->reason : "needs the load above it"});
    }
    t.print(io.out);
    if (auto w = worst(rated)) {
        io.out << "\nworst result: " << rating_name(*w) << '\n';
    }
    return 0;
}

constexpr std::array<Command, 6> commands{{
    {"lemons", "count the structural lemons at every interface", "firnline lemons PIT",
     lemons_command},
    {"load", "weigh each layer and the stress it puts on the snow below",
     "firnline load [--slope DEG] PIT", load_command},
    {"profile", "print the layers of a pit", "firnline profile PIT", profile_command},
    {"skier", "work out skier stability indices at shear frame tests",
     "firnline skier [--slope DEG] [--penetration CM] PIT", skier_command},
    {"temperature", "print snow temperatures and the gradients between them",
     "firnline temperature PIT", temperature_command},
    {"tests", "rate the stability tests of a pit", "firnline tests PIT", tests_command},
}};

void print_usage(std::ostream& out) {
    out << "usage: firnline COMMAND [OPTIONS] FILE\n\ncommands:\n";
    for (const auto& c : commands) {
        out << std::format("  {:<12}{}\n", c.name, c.summary);
    }
    out << "\nRun 'firnline COMMAND --help' for the options of a command.\n";
}

}  // namespace

int run(const std::vector<std::string>& words, std::istream& in, std::ostream& out,
        std::ostream& err) {
    if (words.empty()) {
        print_usage(err);
        return 2;
    }
    const std::string& name = words[0];
    if (name == "help" || name == "--help" || name == "-h") {
        print_usage(out);
        return 0;
    }
    if (name == "--version") {
        out << "firnline " << FIRNLINE_VERSION << '\n';
        return 0;
    }
    for (const auto& c : commands) {
        if (c.name != name) {
            continue;
        }
        Args args(std::vector<std::string>(words.begin() + 1, words.end()));
        Streams io{in, out};
        try {
            if (args.flag("help")) {
                out << "usage: " << c.usage << "\n\n" << c.summary << '\n';
                return 0;
            }
            return c.run(args, io);
        } catch (const UsageError& e) {
            err << "firnline " << c.name << ": " << e.what() << "\nusage: " << c.usage << '\n';
            return 2;
        } catch (const InputError& e) {
            err << "firnline " << c.name << ": " << e.what() << '\n';
            return 1;
        }
    }
    err << "firnline: unknown command '" << name << "'\n";
    print_usage(err);
    return 2;
}

}  // namespace firn::cli
