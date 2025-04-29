#include <format>

#include "commands.hpp"
#include "firnline/pcm.hpp"
#include "firnline/table.hpp"

namespace firn::cli {

int pcm_command(Args& args, Streams& io) {
    PcmOptions o;
    o.mu = args.number("mu").value_or(o.mu);
    o.md = args.number("md").value_or(o.md);
    o.flow_density = args.number("density").value_or(o.flow_density);
    Format format = take_format(args, {Format::csv});
    auto files = args.finish(1, 1);
    if (o.mu < 0 || o.mu > 1) {
        throw UsageError("--mu must lie from 0 to 1");
    }
    if (o.md <= 0) {
        throw UsageError("--md must be above zero");
    }
    if (o.flow_density <= 0 || o.flow_density > 917) {
        throw UsageError("--density must lie above 0 and at most 917 kg/m3");
    }
    Path path = files[0] == "-" ? read_path(io.in) : read_path_file(files[0]);
    PcmRun run = run_pcm(path, o);
    if (format == Format::text) {
        io.out << std::format("mu {}, M/D {} m, flow density {} kg/m3\n\n", fixed(o.mu, 2),
                              fixed(o.md, 0), fixed(o.flow_density, 0));
    }
    Table t;
    t.column("distance").column("elevation").column("speed m/s").column("pressure kPa");
    t.column("", Table::Align::left);
    for (const auto& p : run.points) {
        t.row({fixed(p.distance, 0), fixed(p.elevation, 0), fixed(p.speed, 1),
               fixed(p.pressure / 1000, 1), std::string(damage(p.pressure))});
    }
    if (format == Format::csv) {
        t.print_csv(io.out);
        return 0;
    }
    t.print(io.out);
    io.out << std::format("\npeak speed {} m/s\n", fixed(run.peak_speed, 1));
    if (run.stop_distance) {
        io.out << std::format("stops {} m from the top at {} m\n", fixed(*run.stop_distance, 0),
                              fixed(*run.stop_elevation, 0));
    } else {
        io.out << "still moving at the end of the profile\n";
    }
    return 0;
}

}  // namespace firn::cli
