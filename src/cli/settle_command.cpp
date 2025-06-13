#include <format>

#include "commands.hpp"
#include "firnline/settle.hpp"
#include "firnline/table.hpp"

namespace firn::cli {

int settle_command(Args& args, Streams& io) {
    double hours = args.number("hours").value_or(24);
    auto celsius = args.number("temperature");
    Format format = take_format(args, {Format::json});
    auto files = args.finish(1, 1);
    if (hours <= 0 || hours > 24 * 60) {
        throw UsageError("--hours must be above 0 and at most 1440");
    }
    if (celsius && *celsius > 0) {
        throw UsageError("--temperature must be at or below 0 C");
    }
    Profile p = load_pit(files[0], io);
    SettleOptions options;
    options.hours = hours;
    options.celsius = celsius;
    Settlement s = settle(p, options);
    if (format == Format::json) {
        JsonWriter w(io.out);
        w.begin_object();
        write_site(w, p);
        w.field("hours", hours).field("start_height", s.start_height).field("height", s.height);
        w.key("layers").begin_array();
        for (const auto& l : s.layers) {
            w.begin_object().field("grain", l.layer->grain_code());
            w.field("top_before", l.layer->top).field("top", l.top).field("bottom", l.bottom);
            w.field("density_before", l.start_density).field("density", l.density);
            w.end_object();
        }
        w.end_array().end_object();
        w.finish();
        return 0;
    }

    print_heading(p, io.out);
    Table t;
    t.column("grain", Table::Align::left).column("top").column("after").column("thick");
    t.column("after").column("density").column("after").column("settled");
    for (const auto& l : s.layers) {
        double before = l.layer->thickness();
        double after = l.top - l.bottom;
        t.row({l.layer->grain_code(), fixed(l.layer->top, 0), fixed(l.top, 1), fixed(before, 1),
               fixed(after, 1), fixed(l.start_density, 0), fixed(l.density, 0),
               fixed((1 - after / before) * 100, 0) + "%"});
    }
    t.print(io.out);
    io.out << std::format("\nafter {} hours the surface falls {} cm, from {} to {} cm\n",
                          fixed(hours, 0), fixed(s.drop(), 1), fixed(s.start_height, 0),
                          fixed(s.height, 1));
    return 0;
}

}  // namespace firn::cli
