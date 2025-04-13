#include <fstream>

#include "commands.hpp"
#include "firnline/chart.hpp"
#include "firnline/error.hpp"

namespace firn::cli {

int chart_command(Args& args, Streams& io) {
    ChartOptions o;
    auto width = args.number("width");
    auto height = args.number("height");
    auto out = args.option("out");
    auto files = args.finish(1, 1);
    if (width) {
        if (*width < 300 || *width > 4000) {
            throw UsageError("--width must lie from 300 to 4000 pixels");
        }
        o.width = static_cast<int>(*width);
    }
    if (height) {
        if (*height < 300 || *height > 4000) {
            throw UsageError("--height must lie from 300 to 4000 pixels");
        }
        o.height = static_cast<int>(*height);
    }
    Profile p = load_pit(files[0], io);
    if (!out) {
        write_chart(p, io.out, o);
        return 0;
    }
    std::ofstream file(*out, std::ios::binary);
    if (!file) {
        throw InputError("cannot write " + *out);
    }
    write_chart(p, file, o);
    io.out << "wrote " << *out << '\n';
    return 0;
}

}  // namespace firn::cli
