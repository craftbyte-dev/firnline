#include <format>

#include "commands.hpp"
#include "firnline/table.hpp"
#include "firnline/thermal.hpp"
#include "firnline/wet.hpp"

namespace firn::cli {

int wet_command(Args& args, Streams& io) {
    auto files = args.finish(1, 1);
    Profile p = load_pit(files[0], io);
    WetAnalysis a = analyse_wetness(p);
    print_heading(p, io.out);
    if (a.wet.empty()) {
        io.out << "every layer is dry\n";
    } else {
        Table t;
        t.column("top").column("bottom").column("grain", Table::Align::left);
        t.column("water", Table::Align::left).column("mm");
        for (const auto& w : a.wet) {
            t.row({fixed(w.layer->top, 0), fixed(w.layer->bottom, 0), w.layer->grain_code(),
                   w.layer->wetness.code(), fixed(w.water_mm, 1)});
        }
        t.print(io.out);
        io.out << std::format("\nliquid water {} mm\n", fixed(a.water_mm, 1));
    }
    if (a.wetting_front) {
        io.out << std::format("wet from the surface down to {} cm\n", fixed(*a.wetting_front, 0));
    }
    for (const auto& b : a.barriers) {
        io.out << std::format("capillary barrier {} cm deep: {} over {}{}\n", fixed(b.depth, 0),
                              b.fine->grain_code(), b.coarse->grain_code(),
                              b.wet_above ? ", with water already above it" : "");
    }
    if (a.isothermal) {
        io.out << (*a.isothermal ? "the pack is isothermal and can carry water to the ground\n"
                                 : "the pack is still below freezing in places\n");
    }
    if (auto cc = cold_content(p); cc && cc->melt_mm() >= 0.05) {
        io.out << std::format("{} mm of meltwater would have to refreeze before it is all at 0 C\n",
                              fixed(cc->melt_mm(), 1));
    }
    return 0;
}

}  // namespace firn::cli
