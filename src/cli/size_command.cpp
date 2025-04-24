#include <format>

#include "commands.hpp"
#include "firnline/size.hpp"
#include "firnline/table.hpp"

namespace firn::cli {

int size_command(Args& args, Streams& io) {
    auto depth = args.number("depth");
    auto width = args.number("width");
    auto length = args.number("length");
    auto files = args.finish(1, 1);
    if (!depth || !width || !length) {
        throw UsageError("--depth, --width and --length are all needed");
    }
    if (*width <= 0 || *length <= 0) {
        throw UsageError("--width and --length must be above zero");
    }
    Profile p = load_pit(files[0], io);
    if (*depth <= 0 || *depth > p.height()) {
        throw UsageError(
            std::format("--depth must lie within the snowpack of {} cm", fixed(p.height(), 0)));
    }
    Release r = release(p, *depth, *width, *length);
    print_heading(p, io.out);
    io.out << std::format("slab above {} cm: {} kg/m2 of snow\n", fixed(r.depth, 0),
                          fixed(r.swe, 0));
    io.out << std::format("released area {} by {} m: {} m2\n", fixed(*width, 0), fixed(*length, 0),
                          fixed(r.area, 0));
    io.out << std::format("mass {} t, size {}: {}\n", fixed(r.tonnes, 0), fixed(r.size, 1),
                          size_description(r.size));
    return 0;
}

}  // namespace firn::cli
