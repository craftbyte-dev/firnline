#include <format>

#include "commands.hpp"
#include "firnline/table.hpp"

namespace firn::cli {

int profile_command(Args& args, Streams& io) {
    auto files = args.finish(1, 1);
    Profile p = load_pit(files[0], io);
    print_heading(p, io.out);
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
    return 0;
}

}  // namespace firn::cli
