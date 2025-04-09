#include <format>

#include "commands.hpp"
#include "firnline/hardness.hpp"
#include "firnline/ram.hpp"
#include "firnline/table.hpp"

namespace firn::cli {

int ram_command(Args& args, Streams& io) {
    auto files = args.finish(1, 1);
    Profile p = load_pit(files[0], io);
    print_heading(p, io.out);
    if (!p.ram() || p.ram()->steps.empty()) {
        io.out << "no ram profile was recorded\n";
        return 0;
    }
    Table t;
    t.column("from").column("to").column("resistance N").column("hand", Table::Align::left);
    t.column("recorded", Table::Align::left);
    for (const auto& r : ram_layers(*p.ram())) {
        double middle = p.height() - (r.top_depth + r.bottom_depth) / 2;
        const Layer* layer = p.layer_at(middle);
        std::string recorded =
            layer && layer->hardness ? layer->hardness->code() + " " + layer->grain_code() : "-";
        t.row({fixed(r.top_depth, 0), fixed(r.bottom_depth, 0), fixed(r.resistance, 0),
               Hardness::nearest(hardness_from_ram(r.resistance)).code(), recorded});
    }
    t.print(io.out);
    io.out << std::format("\ndepths are below the surface; hammer {} kg, tube {} kg\n",
                          fixed(p.ram()->hammer_kg, 1), fixed(p.ram()->tube_kg, 1));
    return 0;
}

}  // namespace firn::cli
