#include <format>

#include "commands.hpp"
#include "firnline/summary.hpp"
#include "firnline/table.hpp"

namespace firn::cli {

namespace {

void write_json(const Profile& p, std::ostream& out) {
    JsonWriter w(out);
    w.begin_object();
    write_site(w, p);
    w.key("layers").begin_array();
    for (const auto& l : p.layers()) {
        w.begin_object();
        w.field("top", l.top).field("bottom", l.bottom).field("grain", l.form.code());
        w.key("secondary");
        if (l.secondary) {
            w.value(l.secondary->code());
        } else {
            w.null();
        }
        w.key("size");
        if (l.size) {
            w.begin_object().field("smallest", l.size->smallest).field("largest", l.size->largest);
            w.end_object();
        } else {
            w.null();
        }
        w.key("hardness");
        if (l.hardness) {
            w.begin_object().field("code", l.hardness->code()).field("index", l.hardness->index());
            w.end_object();
        } else {
            w.null();
        }
        w.field("density", l.density).field("wetness", l.wetness.code());
        w.field("comment", l.comment).end_object();
    }
    w.end_array();
    PitSummary sum = summarise(p);
    w.key("summary").begin_object();
    w.field("swe", sum.swe).field("bulk_density", sum.bulk_density);
    w.field("persistent_cm", sum.persistent_cm).field("crusts", sum.crusts);
    w.field("weighed_cm", sum.weighed_cm).field("mean_temperature", sum.mean_celsius);
    w.field("deepest_persistent", sum.deepest_persistent);
    w.end_object();
    w.key("gaps").begin_array();
    for (const auto& g : p.gaps()) {
        w.begin_object().field("top", g.top).field("bottom", g.bottom).end_object();
    }
    w.end_array();
    w.end_object();
    w.finish();
}

}  // namespace

int profile_command(Args& args, Streams& io) {
    Format format = take_format(args, {Format::json, Format::csv});
    auto files = args.finish(1, 1);
    Profile p = load_pit(files[0], io);
    if (format == Format::json) {
        write_json(p, io.out);
        return 0;
    }
    if (format == Format::text) {
        print_heading(p, io.out);
    }
    Table t;
    t.column("top").column("bottom").column("depth");
    t.column("grain", Table::Align::left).column("size", Table::Align::left);
    t.column("hand", Table::Align::left).column("density").column("water", Table::Align::left);
    t.column("comment", Table::Align::left);
    for (const auto& l : p.layers()) {
        t.row({fixed(l.top, 0), fixed(l.bottom, 0), fixed(p.depth_of(l.top), 0), l.grain_code(),
               l.size ? l.size->code() : "-", l.hardness ? l.hardness->code() : "-",
               fixed_or_dash(l.density, 0), l.wetness.code(), l.comment});
    }
    if (format == Format::csv) {
        t.print_csv(io.out);
        return 0;
    }
    t.print(io.out);
    auto gaps = p.gaps();
    io.out << '\n' << p.layers().size() << (p.layers().size() == 1 ? " layer" : " layers");
    if (!gaps.empty()) {
        double missing = 0;
        for (const auto& g : gaps) {
            missing += g.top - g.bottom;
        }
        io.out << std::format(", {} cm in {} not described", fixed(missing, 0),
                              gaps.size() == 1 ? "1 gap" : std::to_string(gaps.size()) + " gaps");
    }
    io.out << '\n';
    PitSummary sum = summarise(p);
    io.out << std::format("water {} mm, bulk density {} kg/m3, {} cm weighed\n", fixed(sum.swe, 0),
                          fixed(sum.bulk_density, 0), fixed(sum.weighed_cm, 0));
    io.out << std::format("persistent grains {} cm, {}% of the pack", fixed(sum.persistent_cm, 0),
                          fixed(sum.persistent_share() * 100, 0));
    if (sum.deepest_persistent) {
        io.out << std::format(", the deepest from {} cm", fixed(*sum.deepest_persistent, 0));
    }
    io.out << std::format("; {} {}\n", sum.crusts, sum.crusts == 1 ? "crust" : "crusts");
    if (sum.mean_celsius) {
        io.out << std::format("mean snow temperature {} C\n", fixed(*sum.mean_celsius, 1));
    }
    return 0;
}

}  // namespace firn::cli
