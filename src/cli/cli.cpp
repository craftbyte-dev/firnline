#include "firnline/cli.hpp"

#include <array>
#include <format>
#include <string_view>

#include "args.hpp"
#include "firnline/error.hpp"
#include "firnline/pit_reader.hpp"
#include "firnline/table.hpp"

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

constexpr std::array<Command, 1> commands{{
    {"profile", "print the layers of a pit", "firnline profile PIT", profile_command},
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
