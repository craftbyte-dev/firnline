#include "firnline/cli.hpp"

#include <array>
#include <format>
#include <string_view>

#include "args.hpp"
#include "commands.hpp"
#include "firnline/error.hpp"
#include "firnline/version.hpp"

namespace firn::cli {

namespace {

constexpr std::array<Command, 19> commands{{
    {"caaml", "write a pit as a CAAML 6 snow profile", "firnline caaml [--out FILE] PIT",
     "Writes the site, layers, temperature and density profiles and stability tests as the\n"
     "CAAML 6 XML that avalanche services exchange, with depths from the surface down.\n\n"
     "  --out FILE   write the XML to a file instead of standard output\n",
     caaml_command},
    {"chart", "draw a pit as an SVG snow profile",
     "firnline chart [--width PX] [--height PX] [--out FILE] PIT",
     "Draws the layers as bars of hand hardness coloured by grain class, the snow\n"
     "temperatures as a line and each test at its failure, the way a field book does.\n\n"
     "  --width PX    the width of the drawing; 640 by default\n"
     "  --height PX   the height of the drawing; 720 by default\n"
     "  --out FILE    write the SVG to a file instead of standard output\n",
     chart_command},
    {"check", "look over pits for readings that contradict each other", "firnline check PIT...",
     "Reports snow warmer than freezing, wet layers in cold snow, densities that do not fit\n"
     "their hardness, odd grains, tests that cannot be used as recorded and stretches no\n"
     "layer describes. Exits with 3 when there is something to look at and 1 when a pit\n"
     "cannot be read.\n",
     check_command},
    {"lemons", "count the structural lemons at every interface",
     "firnline lemons [--json | --csv] PIT",
     "Judges each interface between touching layers on the six properties of the threshold\n"
     "sum approach: large grains, a change in grain size, soft snow, a change in hardness,\n"
     "persistent grains and a depth a skier can reach. Five or six mark a structural\n"
     "weakness that is worth a stability test.\n\n"
     "  --json   write the interfaces and their lemons as JSON\n"
     "  --csv    write the table as comma separated values\n",
     lemons_command},
    {"load", "weigh each layer and the stress it puts on the snow below",
     "firnline load [--slope DEG] [--json | --csv] PIT",
     "Prints each layer's density, where it came from, its water equivalent and the normal\n"
     "and shear stress at its base. Layers without a weighed density are estimated from\n"
     "hand hardness and grain class.\n\n"
     "  --slope DEG   the slope angle; the pit's own slope by default, level ground without one\n"
     "  --json        write the table as JSON\n"
     "  --csv         write the table as comma separated values\n",
     load_command},
    {"pcm", "run an avalanche down a path with the PCM speed model",
     "firnline pcm [--mu MU] [--md M] [--density KG/M3] [--csv] PATH.csv",
     "Runs the centre of mass of an avalanche from rest at the top of the path with the\n"
     "Perla, Cheng and McClung model and prints its speed and impact pressure at each\n"
     "point, what that pressure would damage, and where it stops. A path file with mu and\n"
     "md columns sets them segment by segment.\n\n"
     "  --mu MU          sliding friction; 0.25 by default\n"
     "  --md M           mass to drag ratio in metres; 1000 by default\n"
     "  --density KG/M3  flow density for impact pressure; 300 by default\n"
     "  --csv            write the table as comma separated values\n",
     pcm_command},
    {"profile", "print the layers of a pit", "firnline profile [--json | --csv] PIT",
     "Prints the site and every layer from the surface down, with the stretches of the pit\n"
     "that no layer describes.\n\n"
     "  --json   write the site, layers and gaps as JSON\n"
     "  --csv    write the layer table as comma separated values\n",
     profile_command},
    {"ram", "turn a ram penetrometer profile into resistance and hardness",
     "firnline ram [--json] PIT",
     "Works out the ram resistance of each step of the [ram] section from the hammer and\n"
     "tube masses, the drops, the fall and the depth gained, and sets the hand hardness it\n"
     "suggests beside the hardness recorded for the layer, marking a step that disagrees\n"
     "with it by more than a step and a half.\n\n"
     "  --json   write the steps as JSON\n",
     ram_command},
    {"runout", "estimate how far an avalanche path runs with the alpha-beta model",
     "firnline runout [--fit norway|A,B,SD] PATH.csv",
     "Reads the long profile of a path as distance,elevation rows from the top down, finds\n"
     "the beta point where it first flattens to 10 degrees and prints where lines at the\n"
     "fitted alpha angle and one and two standard deviations either side meet the ground.\n\n"
     "  --fit norway|A,B,SD   the regression alpha = A beta + B with residual SD; the\n"
     "                        Norwegian fit 0.96, -1.4, 2.3 by default\n",
     runout_command},
    {"settle", "settle the layers under their own weight",
     "firnline settle [--hours H] [--temperature C] [--json] PIT",
     "Thins each layer under the weight of the snow above it and by destructive\n"
     "metamorphism, keeping its mass, and prints its height, thickness and density before\n"
     "and after. New snow settles fast, old dense snow hardly at all.\n\n"
     "  --hours H         how long to settle; 24 by default\n"
     "  --temperature C   one snow temperature for every layer; the readings by default\n"
     "  --json            write the layers before and after as JSON\n",
     settle_command},
    {"size", "weigh the slab a weak layer would release and give its size",
     "firnline size --depth CM --width M --length M PIT",
     "Weighs the snow above a failure depth over the released area and gives the mass and\n"
     "the destructive size on the Canadian scale, where each size is ten times the mass of\n"
     "the one below.\n\n"
     "  --depth CM    the depth of the failure plane below the surface\n"
     "  --width M     the width of the released slab across the slope\n"
     "  --length M    its length down the slope\n",
     size_command},
    {"skier", "work out skier stability indices at shear frame tests",
     "firnline skier [--slope DEG] [--penetration CM] [--json] PIT",
     "Sets the size corrected shear frame strength against the slab's shear stress and the\n"
     "extra stress of a skier on a 38 degree slope (SK38), and against the slab alone on the\n"
     "pit's own slope (the natural index).\n\n"
     "  --slope DEG        the slope for the natural index; the pit's own slope by default\n"
     "  --penetration CM   how far the skis sink in, which brings the skier closer to the\n"
     "                     weak layer; 0 by default\n"
     "  --json             write the indices as JSON\n",
     skier_command},
    {"stability", "weigh all the evidence of a pit into one rating",
     "firnline stability [--slope DEG] [--json | --csv] PIT...",
     "Puts the test ratings, the interface with the most lemons, the lowest skier\n"
     "stability index, the near surface gradient and any water in an isothermal pack\n"
     "together into one rating of poor, fair or good, with each piece of evidence that set\n"
     "it. Given several pits it prints one line for each.\n\n"
     "  --slope DEG   the slope for the skier stability index; each pit's own by default\n"
     "  --json        write the assessment of one pit as JSON\n"
     "  --csv         write the table of several pits as comma separated values\n",
     stability_command},
    {"station", "sum weather station records day by day",
     "firnline station [--drift-wind M/S] [--spike CM] [--json | --csv] RECORDS.csv",
     "Reads automatic station records with a header row naming time, hs, ta, vw, vwg, dw\n"
     "and rh, and prints each day's snow height, new snow and its density and water, the\n"
     "air temperature range, wind and the hours the wind could drift snow.\n\n"
     "  --drift-wind M/S   the mean wind that starts drift; 7.7 by default\n"
     "  --spike CM         take out snow heights that jump this far and come straight\n"
     "                     back; 10 by default\n"
     "  --json             write the days as JSON\n"
     "  --csv              write the daily table as comma separated values\n",
     station_command},
    {"temperature", "print snow temperatures and the gradients between them",
     "firnline temperature [--csv] PIT",
     "Prints each reading with the gradient from the reading above it and marks gradients of\n"
     "10 C/m or more, where facets grow, and the strongest gradient in the top 30 cm.\n\n"
     "  --csv   write the table as comma separated values\n",
     temperature_command},
    {"thermal", "run heat through the pit under a cold or swinging surface",
     "firnline thermal [--surface C] [--swing C] [--hours H] [--start HOUR] [--json] PIT",
     "Conducts heat through the layers from the measured temperatures, holding the ground\n"
     "at 0 C, and prints the temperatures at the end of the run with the strongest gradient\n"
     "each depth saw on the way. A daily swing is what grows near surface facets.\n\n"
     "  --surface C    the mean surface temperature; the air temperature of the pit by default\n"
     "  --swing C      half the daily range, coldest at 06:00; 0 by default\n"
     "  --hours H      how long to run; 24 by default\n"
     "  --start HOUR   the clock hour the run starts at; 12 by default\n"
     "  --json         write the grid at the start and end of the run as JSON\n",
     thermal_command},
    {"tests", "rate the stability tests of a pit", "firnline tests [--json | --csv] PIT",
     "Rates each compression, extended column, rutschblock and propagation saw test as poor,\n"
     "fair or good, says whether the result shows a fracture able to propagate and names the\n"
     "layer under the failure plane.\n\n"
     "  --json   write the rated tests as JSON\n"
     "  --csv    write the table as comma separated values\n",
     tests_command},
    {"track", "follow persistent weak layers through a series of pits",
     "firnline track [--tolerance CM] [--json] PIT PIT...",
     "Takes each layer of faceted crystals, depth hoar or surface hoar in the first pit and\n"
     "finds it again in each later pit of the series, printing how deep it lies, how its\n"
     "grains and hardness change, its lemons and the tests that failed on it.\n\n"
     "  --tolerance CM   how far the layer's middle may move between pits; 15 by default\n"
     "  --json           write the tracks as JSON\n",
     track_command},
    {"wet", "find the liquid water in a pit and where it could stop", "firnline wet PIT",
     "Lists the wet layers with the water their wetness class stands for, how far the\n"
     "wetting front has gone from the surface, the capillary barriers where fine grains lie\n"
     "on coarse ones and whether the pack is isothermal.\n",
     wet_command},
}};

void print_usage(std::ostream& out) {
    out << "usage: firnline COMMAND [OPTIONS] FILE\n\ncommands:\n";
    for (const auto& c : commands) {
        out << std::format("  {:<12}{}\n", c.name, c.summary);
    }
    out << "\nRun 'firnline COMMAND --help' for the options of a command.\n";
}

}  // namespace

int run(const std::vector<std::string>& words, std::istream& in, std::ostream& out,
        std::ostream& err) {
    if (words.empty()) {
        print_usage(err);
        return 2;
    }
    const std::string& name = words[0];
    if (name == "help" || name == "--help" || name == "-h") {
        if (words.size() > 1) {
            for (const auto& c : commands) {
                if (c.name == words[1]) {
                    out << "usage: " << c.usage << "\n\n" << c.details;
                    return 0;
                }
            }
            err << "firnline: no help for '" << words[1] << "', which is not a command\n";
            print_usage(err);
            return 2;
        }
        print_usage(out);
        return 0;
    }
    if (name == "--version") {
        out << "firnline " << firn::version << '\n';
        return 0;
    }
    for (const auto& c : commands) {
        if (c.name != name) {
            continue;
        }
        Args args(std::vector<std::string>(words.begin() + 1, words.end()));
        Streams io{in, out};
        try {
            if (args.flag("help")) {
                out << "usage: " << c.usage << "\n\n" << c.details;
                return 0;
            }
            return c.run(args, io);
        } catch (const UsageError& e) {
            err << "firnline " << c.name << ": " << e.what() << "\nusage: " << c.usage << '\n';
            return 2;
        } catch (const InputError& e) {
            err << "firnline " << c.name << ": " << e.what() << '\n';
            return 1;
        }
    }
    err << "firnline: unknown command '" << name << "'\n";
    print_usage(err);
    return 2;
}

}  // namespace firn::cli
