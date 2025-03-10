#include <format>

#include "commands.hpp"
#include "firnline/skier.hpp"
#include "firnline/table.hpp"

namespace firn::cli {

int skier_command(Args& args, Streams& io) {
    auto given = args.number("slope");
    double penetration = args.number("penetration").value_or(0);
    auto files = args.finish(1, 1);
    if (penetration < 0) {
        throw UsageError("--penetration cannot be negative");
    }
    Profile p = load_pit(files[0], io);
    double slope = slope_for(p, given);
    print_heading(p, io.out);
    auto all = skier_indices(p, slope, penetration);
    if (all.empty()) {
        io.out << "no shear frame tests with a depth were recorded\n";
        return 0;
    }
    Table t;
    t.column("depth").column("strength kPa").column("slab kPa").column("skier kPa");
    t.column("natural").column("SK38").column("", Table::Align::left);
    for (const auto& i : all) {
        auto natural = i.natural_index();
        t.row({fixed(i.depth, 0), kpa(i.strength), kpa(i.slab_shear), kpa(i.skier_shear),
               natural ? fixed(*natural, 2) : "-", fixed(i.sk38, 2),
               i.sk38 < 1 ? "a skier can overload it" : ""});
    }
    t.print(io.out);
    io.out << std::format(
        "\nstrength is the frame reading times 0.65; slab and skier shear are on {} deg, natural "
        "is on {} deg\n",
        fixed(reference_slope, 0), fixed(slope, 0));
    return 0;
}

}  // namespace firn::cli
