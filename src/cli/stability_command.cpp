#include <format>

#include "commands.hpp"
#include "firnline/assess.hpp"
#include "firnline/table.hpp"
#include "firnline/thermal.hpp"

namespace firn::cli {

int stability_command(Args& args, Streams& io) {
    auto given = args.number("slope");
    Format format = take_format(args, {Format::json});
    auto files = args.finish(1, 1);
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
