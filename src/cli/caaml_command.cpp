#include <fstream>

#include "commands.hpp"
#include "firnline/caaml.hpp"
#include "firnline/error.hpp"

namespace firn::cli {

int caaml_command(Args& args, Streams& io) {
    auto out = args.option("out");
    auto files = args.finish(1, 1);
    Profile p = load_pit(files[0], io);
    if (!out) {
        write_caaml(p, io.out);
        return 0;
    }
    std::ofstream file(*out, std::ios::binary);
    if (!file) {
        throw InputError("cannot write " + *out);
    }
    write_caaml(p, file);
    io.out << "wrote " << *out << '\n';
    return 0;
}

}  // namespace firn::cli
