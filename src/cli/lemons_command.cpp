#include <format>
#include <string>

#include "commands.hpp"
#include "firnline/lemons.hpp"
#include "firnline/table.hpp"

namespace firn::cli {

int lemons_command(Args& args, Streams& io) {
    Format format = take_format(args, {Format::json, Format::csv});
    auto files = args.finish(1, 1);
    Profile p = load_pit(files[0], io);
    if (format == Format::json) {
        JsonWriter w(io.out);
        w.begin_object();
        write_site(w, p);
        w.key("interfaces").begin_array();
        for (const auto& i : interfaces(p)) {
            w.begin_object().field("depth", i.depth).field("height", i.height);
            w.field("over", i.above->grain_code()).field("under", i.below->grain_code());
            w.field("weak", i.weak == i.above ? "over" : "under");
            w.field("lemons", i.sum()).field("judged", i.judged()).field("critical", i.critical());
            w.key("flags").begin_array();
            for (int k = 0; k < lemon_count; ++k) {
                if (i.flags[k]) {
                    w.value(lemon_name(static_cast<Lemon>(k)));
                }
            }
            w.end_array().end_object();
        }
        w.end_array().end_object();
        w.finish();
        return 0;
    }
    if (format == Format::text) {
        print_heading(p, io.out);
    }
    auto all = interfaces(p);
    if (all.empty() && format == Format::text) {
        io.out << "no two layers touch, so there are no interfaces to judge\n";
        return 0;
    }
    Table t;
    t.column("depth").column("height").column("over", Table::Align::left);
    t.column("under", Table::Align::left).column("weak", Table::Align::left);
    t.column("lemons", Table::Align::left).column("flags", Table::Align::left);
    for (const auto& i : all) {
        std::string flags;
        for (int k = 0; k < lemon_count; ++k) {
            if (i.flags[k]) {
                flags +=
                    (flags.empty() ? "" : ", ") + std::string(lemon_name(static_cast<Lemon>(k)));
            }
        }
        std::string sum = std::format("{} of {}", i.sum(), i.judged());
        if (i.critical()) {
            sum += " !";
        }
        t.row({fixed(i.depth, 0), fixed(i.height, 0), i.above->grain_code(), i.below->grain_code(),
               i.weak == i.above ? "over" : "under", sum, flags});
    }
    if (format == Format::csv) {
        t.print_csv(io.out);
        return 0;
    }
    t.print(io.out);
    auto w = worst_interface(p);
    io.out << std::format("\nmost lemons: {} at {} cm deep{}\n", w->sum(), fixed(w->depth, 0),
                          w->critical() ? ", a structural weakness worth testing" : "");
    return 0;
}

}  // namespace firn::cli
