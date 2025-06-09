#include <cmath>
#include <format>
#include <vector>

#include "commands.hpp"
#include "firnline/hardness.hpp"
#include "firnline/ram.hpp"
#include "firnline/table.hpp"

namespace firn::cli {

int ram_command(Args& args, Streams& io) {
    Format format = take_format(args, {Format::json});
    auto files = args.finish(1, 1);
    Profile p = load_pit(files[0], io);
    std::vector<RamLayer> steps = p.ram() ? ram_layers(*p.ram()) : std::vector<RamLayer>{};
    auto layer_for = [&](const RamLayer& r) {
        return p.layer_at(p.height() - (r.top_depth + r.bottom_depth) / 2);
    };
    // A step more than a step and a half of hand hardness from the layer's, as check reports.
    auto disagrees = [&](const RamLayer& r, const Layer* layer) {
        return layer && layer->hardness &&
               std::abs(hardness_from_ram(r.resistance) - layer->hardness->index()) > 1.5;
    };
    if (format == Format::json) {
        JsonWriter w(io.out);
        w.begin_object();
        write_site(w, p);
        w.key("steps").begin_array();
        for (const auto& r : steps) {
            const Layer* layer = layer_for(r);
            w.begin_object().field("from", r.top_depth).field("to", r.bottom_depth);
            w.field("resistance", r.resistance);
            w.field("hand", Hardness::nearest(hardness_from_ram(r.resistance)).code());
            w.key("recorded");
            if (layer && layer->hardness) {
                w.value(layer->hardness->code());
            } else {
                w.null();
            }
            w.field("disagrees", disagrees(r, layer)).end_object();
        }
        w.end_array().end_object();
        w.finish();
        return 0;
    }
    print_heading(p, io.out);
    if (steps.empty()) {
        io.out << "no ram profile was recorded\n";
        return 0;
    }
    Table t;
    t.column("from").column("to").column("resistance N").column("hand", Table::Align::left);
    t.column("recorded", Table::Align::left).column("", Table::Align::left);
    for (const auto& r : steps) {
        const Layer* layer = layer_for(r);
        std::string recorded =
            layer && layer->hardness ? layer->hardness->code() + " " + layer->grain_code() : "-";
        t.row({fixed(r.top_depth, 0), fixed(r.bottom_depth, 0), fixed(r.resistance, 0),
               Hardness::nearest(hardness_from_ram(r.resistance)).code(), recorded,
               disagrees(r, layer) ? "disagrees" : ""});
    }
    t.print(io.out);
    io.out << std::format("\ndepths are below the surface; hammer {} kg, tube {} kg\n",
                          fixed(p.ram()->hammer_kg, 1), fixed(p.ram()->tube_kg, 1));
    return 0;
}

}  // namespace firn::cli
