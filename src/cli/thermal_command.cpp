#include <algorithm>
#include <cmath>
#include <format>
#include <string>

#include "commands.hpp"
#include "firnline/heat.hpp"
#include "firnline/table.hpp"
#include "firnline/thermal.hpp"

namespace firn::cli {

int thermal_command(Args& args, Streams& io) {
    auto surface = args.number("surface");
    double swing = args.number("swing").value_or(0);
    double hours = args.number("hours").value_or(24);
    double start = args.number("start").value_or(12);
    auto files = args.finish(1, 1);
    if (swing < 0) {
        throw UsageError("--swing cannot be negative");
    }
    if (hours <= 0 || hours > 24 * 60) {
        throw UsageError("--hours must be above 0 and at most 1440");
    }
    if (start < 0 || start >= 24) {
        throw UsageError("--start is a clock hour from 0 to below 24");
    }
    Profile p = load_pit(files[0], io);
    SurfaceForcing forcing{surface.value_or(p.site().air_temperature.value_or(-10)), swing, start};
    if (forcing.mean_c > 0) {
        throw UsageError("--surface must be at or below 0 C, since snow cannot be warmer");
    }
    HeatOptions options;
    options.hours = hours;
    HeatRun run = run_heat(p, forcing, options);

    print_heading(p, io.out);
    io.out << std::format("surface {} C", fixed(forcing.mean_c, 1));
    if (swing > 0) {
        io.out << std::format(" with a daily swing of {} C", fixed(swing, 1));
    }
    io.out << std::format(" for {} hours from {:02}:00, ground at {} C\n\n", fixed(hours, 0),
                          static_cast<int>(start), fixed(run.start.front(), 1));
    Table t;
    t.column("height").column("depth").column("start C").column("end C");
    t.column("strongest C/m").column("", Table::Align::left);
    for (double h = p.height(); h > -1e-9; h -= 10) {
        std::size_t i = run.nearest(h);
        double strongest = run.strongest_gradient[i];
        t.row({fixed(h, 0), fixed(p.depth_of(h), 0), fixed(run.start[i], 1),
               fixed(run.end_at(h), 1), fixed(strongest, 1),
               strongest >= strong_gradient ? "facets" : ""});
    }
    t.print(io.out);
    io.out
        << "\nstrongest is the largest gradient over the 10 cm around each height during the run\n";
    double before = run.start_cold_content();
    double after = run.end_cold_content();
    io.out << std::format(
        "cold content {} kJ/m2 at the start and {} at the end, {} by the surface\n",
        fixed(before / 1000, 0), fixed(after / 1000, 0), after >= before ? "cooled" : "warmed");
    return 0;
}

}  // namespace firn::cli
