#include <format>
#include <string>

#include "commands.hpp"
#include "firnline/runout.hpp"
#include "firnline/table.hpp"
#include "firnline/text.hpp"

namespace firn::cli {

namespace {

AlphaBetaFit fit_from(const std::optional<std::string>& given) {
    AlphaBetaFit fit;
    if (!given || text::iequals(*given, "norway")) {
        return fit;
    }
    auto parts = text::split(*given, ',');
    auto a = parts.size() == 3 ? text::number(parts[0]) : std::nullopt;
    auto b = parts.size() == 3 ? text::number(parts[1]) : std::nullopt;
    auto sd = parts.size() == 3 ? text::number(parts[2]) : std::nullopt;
    if (!a || !b || !sd || *sd < 0) {
        throw UsageError("--fit takes norway or A,B,SD for alpha = A beta + B");
    }
    return {*a, *b, *sd, std::format("alpha = {:g} beta {:+g}, sd {:g}", *a, *b, *sd)};
}

}  // namespace

int runout_command(Args& args, Streams& io) {
    AlphaBetaFit fit = fit_from(args.option("fit"));
    auto files = args.finish(1, 1);
    Path path = files[0] == "-" ? read_path(io.in) : read_path_file(files[0]);
    auto ab = alpha_beta(path, fit);
    if (!ab) {
        io.out << "the path never flattens to 10 degrees, so it has no beta point\n";
        return 0;
    }
    io.out << std::format("beta point {} m from the top at {} m, beta {} deg\n",
                          fixed(ab->beta_distance, 0), fixed(ab->beta_elevation, 0),
                          fixed(ab->beta, 1));
    io.out << std::format("alpha {} deg by {}\n\n", fixed(ab->alpha, 1), fit.name);
    Table t;
    t.column("", Table::Align::left).column("alpha").column("distance").column("elevation");
    t.column("past beta");
    const char* labels[] = {"alpha - 2 sd", "alpha - 1 sd", "alpha", "alpha + 1 sd"};
    for (std::size_t i = 0; i < ab->runouts.size(); ++i) {
        const auto& r = ab->runouts[i];
        t.row({labels[i], fixed(r.alpha, 1), r.distance ? fixed(*r.distance, 0) : "beyond",
               fixed_or_dash(r.elevation, 0), fixed_or_dash(r.past(ab->beta_distance), 0)});
    }
    t.print(io.out);
    io.out << "\ndistances are horizontal from the top of the starting zone, in metres\n";
    return 0;
}

}  // namespace firn::cli
