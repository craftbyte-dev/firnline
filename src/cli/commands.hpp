#pragma once

#include <string_view>

#include "args.hpp"
#include "common.hpp"

namespace firn::cli {

/// A subcommand of the firnline program.
struct Command {
    std::string_view name;
    std::string_view summary;
    std::string_view usage;
    /// What the command prints and what each option does, shown by --help.
    std::string_view details;
    int (*run)(Args&, Streams&);
};

int caaml_command(Args& args, Streams& io);
int chart_command(Args& args, Streams& io);
int check_command(Args& args, Streams& io);
int lemons_command(Args& args, Streams& io);
int load_command(Args& args, Streams& io);
int pcm_command(Args& args, Streams& io);
int profile_command(Args& args, Streams& io);
int ram_command(Args& args, Streams& io);
int runout_command(Args& args, Streams& io);
int settle_command(Args& args, Streams& io);
int size_command(Args& args, Streams& io);
int skier_command(Args& args, Streams& io);
int stability_command(Args& args, Streams& io);
int station_command(Args& args, Streams& io);
int temperature_command(Args& args, Streams& io);
int track_command(Args& args, Streams& io);
int wet_command(Args& args, Streams& io);
int thermal_command(Args& args, Streams& io);
int tests_command(Args& args, Streams& io);

}  // namespace firn::cli
