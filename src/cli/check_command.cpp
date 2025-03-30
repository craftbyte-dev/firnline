#include <format>

#include "commands.hpp"
#include "firnline/check.hpp"
#include "firnline/error.hpp"

namespace firn::cli {

int check_command(Args& args, Streams& io) {
    auto files = args.finish(1, 1000);
    int problems = 0;
    int unreadable = 0;
    for (const auto& file : files) {
        try {
            Profile p = load_pit(file, io);
            auto findings = check_profile(p);
            problems += static_cast<int>(findings.size());
            for (const auto& f : findings) {
                io.out << file << ": " << f.message << '\n';
            }
            if (findings.empty() && files.size() > 1) {
                io.out << file << ": ok\n";
            }
        } catch (const InputError& e) {
            ++unreadable;
            io.out << file << ": cannot be read: " << e.what() << '\n';
        }
    }
    if (unreadable > 0) {
        return 1;
    }
    if (problems > 0) {
        io.out << std::format("{} {} to look at\n", problems, problems == 1 ? "thing" : "things");
        return 3;
    }
    if (files.size() == 1) {
        io.out << files[0] << ": ok\n";
    }
    return 0;
}

}  // namespace firn::cli
