#include <format>
#include <string>
#include <vector>

#include "commands.hpp"
#include "firnline/table.hpp"
#include "firnline/track.hpp"

namespace firn::cli {

int track_command(Args& args, Streams& io) {
    double tolerance = args.number("tolerance").value_or(15);
    Format format = take_format(args, {Format::json});
    auto files = args.finish(2, 1000);
    if (tolerance <= 0) {
        throw UsageError("--tolerance must be above zero");
    }
    std::vector<Profile> pits;
    for (const auto& f : files) {
        pits.push_back(load_pit(f, io));
    }
    auto tracks = track_layers(pits, tolerance);
    if (format == Format::json) {
        JsonWriter w(io.out);
        w.begin_object().field("pits", static_cast<int>(pits.size()));
        w.key("tracks").begin_array();
        for (const auto& track : tracks) {
            w.begin_object().field("complete", track.complete(pits.size()));
            w.key("sightings").begin_array();
            for (const auto& s : track.sightings) {
                const Profile& p = pits[s.pit];
                w.begin_object().field("pit", files[s.pit]).field("date", p.site().date);
                w.field("depth", s.depth).field("height", s.layer->top);
                w.field("grain", s.layer->grain_code());
                w.key("lemons");
                if (s.lemons) {
                    w.value(*s.lemons);
                } else {
                    w.null();
                }
                w.key("failed").begin_array();
                for (const auto* f : s.failures) {
                    w.value(f->code());
                }
                w.end_array().end_object();
            }
            w.end_array().end_object();
        }
        w.end_array().end_object();
        w.finish();
        return 0;
    }
    if (tracks.empty()) {
        io.out << "the first pit has no persistent weak layers to follow\n";
        return 0;
    }
    for (std::size_t k = 0; k < tracks.size(); ++k) {
        const auto& first = tracks[k].sightings.front();
        io.out << (k > 0 ? "\n" : "")
               << std::format("{} from {} cm deep in the first pit\n", first.layer->grain_code(),
                              fixed(first.depth, 0));
        Table t;
        t.column("pit", Table::Align::left).column("depth").column("height");
        t.column("grain", Table::Align::left).column("size", Table::Align::left);
        t.column("hand", Table::Align::left).column("lemons").column("failed", Table::Align::left);
        for (const auto& s : tracks[k].sightings) {
            const Profile& p = pits[s.pit];
            std::string failed;
            for (const auto* f : s.failures) {
                failed += (failed.empty() ? "" : ", ") + f->code();
            }
            t.row({p.site().date.empty() ? files[s.pit] : p.site().date, fixed(s.depth, 0),
                   fixed(s.layer->top, 0), s.layer->grain_code(),
                   s.layer->size ? s.layer->size->code() : "-",
                   s.layer->hardness ? s.layer->hardness->code() : "-",
                   s.lemons ? std::to_string(*s.lemons) : "-", failed});
        }
        t.print(io.out);
        if (!tracks[k].complete(pits.size())) {
            io.out << "  not found after this pit\n";
        }
    }
    return 0;
}

}  // namespace firn::cli
