#include <format>
#include <string>

#include "commands.hpp"
#include "firnline/load.hpp"
#include "firnline/table.hpp"

namespace firn::cli {

int load_command(Args& args, Streams& io) {
    auto given = args.number("slope");
    Format format = take_format(args, {Format::json, Format::csv});
    auto files = args.finish(1, 1);
    Profile p = load_pit(files[0], io);
    double slope = slope_for(p, given);
    if (format == Format::json) {
        JsonWriter w(io.out);
        w.begin_object();
        write_site(w, p);
        w.field("slope", slope).field("swe", total_swe(p)).field("bulk_density", bulk_density(p));
        w.key("layers").begin_array();
        for (const auto& row : load_table(p, slope)) {
            w.begin_object().field("top", row.layer->top).field("bottom", row.layer->bottom);
            w.field("density", row.density.kg_m3);
            w.field("density_from", source_name(row.density.source)).field("swe", row.swe);
            w.field("swe_above_base", row.bottom.swe).field("normal_pa", row.bottom.normal);
            w.field("shear_pa", row.bottom.shear).end_object();
        }
        w.end_array().end_object();
        w.finish();
        return 0;
    }
    if (format == Format::text) {
        print_heading(p, io.out);
    }
    Table t;
    t.column("top").column("bottom").column("density").column("from", Table::Align::left);
    t.column("swe mm").column("above mm").column("normal kPa").column("shear kPa");
    for (const auto& row : load_table(p, slope)) {
        t.row({fixed(row.layer->top, 0), fixed(row.layer->bottom, 0), fixed(row.density.kg_m3, 0),
               std::string(source_name(row.density.source)), fixed(row.swe, 1),
               fixed(row.bottom.swe, 1), kpa(row.bottom.normal), kpa(row.bottom.shear)});
    }
    if (format == Format::csv) {
        t.print_csv(io.out);
        return 0;
    }
    t.print(io.out);
    io.out << std::format("\nwater equivalent {} mm, bulk density {} kg/m3, slope {} deg\n",
                          fixed(total_swe(p), 0), fixed(bulk_density(p), 0), fixed(slope, 0));
    return 0;
}

}  // namespace firn::cli
