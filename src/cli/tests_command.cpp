#include <string>

#include "commands.hpp"
#include "firnline/rating.hpp"
#include "firnline/table.hpp"

namespace firn::cli {

int tests_command(Args& args, Streams& io) {
    Format format = take_format(args, {Format::csv});
    auto files = args.finish(1, 1);
    Profile p = load_pit(files[0], io);
    if (format == Format::text) {
        print_heading(p, io.out);
    }
    if (p.tests().empty() && format == Format::text) {
        io.out << "no stability tests were recorded\n";
        return 0;
    }
    auto rated = rate_tests(p);
    Table t;
    t.column("result", Table::Align::left).column("depth").column("height");
    t.column("layer", Table::Align::left).column("rating", Table::Align::left);
    t.column("why", Table::Align::left);
    for (const auto& r : rated) {
        const auto& test = *r.test;
        std::string rating = r.rating ? std::string(rating_name(r.rating->rating)) : "-";
        if (r.rating && r.rating->propagation_likely) {
            rating += ", propagates";
        }
        t.row({test.code(), test.height ? fixed(p.depth_of(*test.height), 0) : "-",
               fixed_or_dash(test.height, 0), r.layer ? r.layer->grain_code() : "-", rating,
               r.rating ? r.rating->reason : "needs the load above it"});
    }
    if (format == Format::csv) {
        t.print_csv(io.out);
        return 0;
    }
    t.print(io.out);
    if (auto w = worst(rated)) {
        io.out << "\nworst result: " << rating_name(*w) << '\n';
    }
    return 0;
}

}  // namespace firn::cli
