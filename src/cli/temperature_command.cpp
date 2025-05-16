#include <format>
#include <string>
#include <vector>

#include "commands.hpp"
#include "firnline/table.hpp"
#include "firnline/thermal.hpp"

namespace firn::cli {

int temperature_command(Args& args, Streams& io) {
    Format format = take_format(args, {Format::csv});
    auto files = args.finish(1, 1);
    Profile p = load_pit(files[0], io);
    if (format == Format::text) {
        print_heading(p, io.out);
    }
    if (p.temperatures().empty() && format == Format::text) {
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
    if (format == Format::csv) {
        t.print_csv(io.out);
        return 0;
    }
    t.print(io.out);
    io.out << "\ngradients are from the reading above; strong means at least "
           << fixed(strong_gradient, 0) << " C/m, where facets grow\n";
    if (auto cc = cold_content(p)) {
        io.out << std::format("cold content {} kJ/m2, as much as {} mm of meltwater refreezing\n",
                              fixed(cc->joules_m2 / 1000, 0), fixed(cc->melt_mm(), 1));
    }
    if (auto near = near_surface_gradient(p)) {
        io.out << std::format("near surface: {} C/m from {} to {} cm{}\n", fixed(near->per_m, 1),
                              fixed(near->top, 0), fixed(near->bottom, 0),
                              near->strong() ? ", strong enough to facet the surface snow" : "");
    }
    return 0;
}

}  // namespace firn::cli
