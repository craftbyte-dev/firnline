#include <format>
#include <string>

#include "commands.hpp"
#include "firnline/load.hpp"
#include "firnline/table.hpp"

namespace firn::cli {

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

}  // namespace firn::cli
