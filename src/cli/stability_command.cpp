#include <format>
#include <optional>
#include <string>
#include <vector>

#include "commands.hpp"
#include "firnline/assess.hpp"
#include "firnline/table.hpp"
#include "firnline/thermal.hpp"

namespace firn::cli {

namespace {

/// One line for each pit, for an overview of a day's or a season's pits.
int many(const std::vector<std::string>& files, std::optional<double> given, Format format,
         Streams& io) {
    Table t;
    t.column("pit", Table::Align::left).column("rating", Table::Align::left);
    t.column("propagation", Table::Align::left).column("weakest", Table::Align::left);
    t.column("SK38").column("wet", Table::Align::left);
    for (const auto& file : files) {
        Profile p = load_pit(file, io);
        Assessment a = assess(p, slope_for(p, given));
        std::string name = p.site().date.empty() ? file : p.site().date;
        if (!p.site().name.empty()) {
            name = p.site().name + ", " + name;
        }
        t.row({name, a.rating ? std::string(rating_name(*a.rating)) : "-",
               a.propagation ? "yes" : "no",
               a.weakest
                   ? std::format("{} lemons at {} cm", a.weakest->sum(), fixed(a.weakest->depth, 0))
                   : "-",
               fixed_or_dash(a.lowest_sk38, 2), a.wet_instability ? "yes" : "no"});
    }
    if (format == Format::csv) {
        t.print_csv(io.out);
    } else {
        t.print(io.out);
    }
    return 0;
}

}  // namespace

int stability_command(Args& args, Streams& io) {
    auto given = args.number("slope");
    Format format = take_format(args, {Format::json, Format::csv});
    auto files = args.finish(1, 1000);
    if (files.size() > 1) {
        if (format == Format::json) {
            throw UsageError("--json takes one pit; give several for a table");
        }
        return many(files, given, format, io);
    }
    if (format == Format::csv) {
        throw UsageError("--csv is for a table of several pits");
    }
    Profile p = load_pit(files[0], io);
    double slope = slope_for(p, given);
    Assessment a = assess(p, slope);
    auto near = near_surface_gradient(p);
    if (format == Format::json) {
        JsonWriter w(io.out);
        w.begin_object();
        write_site(w, p);
        w.key("rating");
        if (a.rating) {
            w.value(rating_name(*a.rating));
        } else {
            w.null();
        }
        w.field("propagation", a.propagation).field("wet_instability", a.wet_instability);
        w.field("lowest_sk38", a.lowest_sk38);
        w.key("weakest_interface");
        if (a.weakest) {
            w.begin_object().field("depth", a.weakest->depth).field("height", a.weakest->height);
            w.field("lemons", a.weakest->sum()).field("judged", a.weakest->judged());
            w.end_object();
        } else {
            w.null();
        }
        w.key("near_surface_gradient");
        if (near) {
            w.value(near->per_m);
        } else {
            w.null();
        }
        w.key("reasons").begin_array();
        for (const auto& r : a.reasons) {
            w.value(r);
        }
        w.end_array().end_object();
        w.finish();
        return 0;
    }
    print_heading(p, io.out);
    io.out << "stability: " << (a.rating ? rating_name(*a.rating) : "not known") << '\n';
    for (const auto& r : a.reasons) {
        io.out << "  " << r << '\n';
    }
    io.out << '\n';
    if (a.weakest) {
        io.out << std::format("weakest interface: {} cm deep, {} of {} lemons, {} over {}\n",
                              fixed(a.weakest->depth, 0), a.weakest->sum(), a.weakest->judged(),
                              a.weakest->above->grain_code(), a.weakest->below->grain_code());
    }
    io.out << "propagation: "
           << (a.propagation ? "a test showed a fracture able to run" : "none shown") << '\n';
    if (a.lowest_sk38) {
        io.out << std::format("lowest SK38: {}\n", fixed(*a.lowest_sk38, 2));
    }
    if (near) {
        io.out << std::format("near surface gradient: {} C/m{}\n", fixed(near->per_m, 1),
                              near->strong() ? ", faceting" : "");
    }
    return 0;
}

}  // namespace firn::cli
