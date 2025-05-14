// The program as a whole: usage, help, versions and exit statuses.

#include <string>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "cli_support.hpp"

using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::StartsWith;
using firn::testing::run;
using firn::testing::small_pit;

TEST_CASE("no command prints the usage and fails", "[cli]") {
    auto r = run({});
    CHECK(r.status == 2);
    CHECK_THAT(r.err, StartsWith("usage: firnline COMMAND"));
    CHECK(r.out.empty());
}

TEST_CASE("help and version go to standard output", "[cli]") {
    auto help = run({"help"});
    CHECK(help.status == 0);
    CHECK_THAT(help.out, ContainsSubstring("profile"));
    auto version = run({"--version"});
    CHECK(version.status == 0);
    CHECK_THAT(version.out, StartsWith("firnline "));
}

TEST_CASE("an unknown command is named", "[cli]") {
    auto r = run({"stabilty"});
    CHECK(r.status == 2);
    CHECK_THAT(r.err, StartsWith("firnline: unknown command 'stabilty'"));
}

TEST_CASE("every command explains itself with --help", "[cli]") {
    auto r = run({"profile", "--help"});
    CHECK(r.status == 0);
    CHECK_THAT(r.out, StartsWith("usage: firnline profile [--json | --csv] PIT"));
}

TEST_CASE("problems in the pit file exit with status 1", "[cli]") {
    auto r = run({"profile", "-"}, "[layers]\n10 0 ZZ 1 F 100 D\n");
    CHECK(r.status == 1);
    CHECK(r.err == "firnline profile: line 2: unknown grain form 'ZZ'\n");
}

TEST_CASE("usage problems show the command's usage", "[cli]") {
    auto r = run({"profile"});
    CHECK(r.status == 2);
    CHECK(r.err ==
          "firnline profile: expected a file\nusage: firnline profile [--json | --csv] PIT\n");
}

TEST_CASE("help for a command describes its options", "[cli]") {
    auto r = run({"skier", "--help"});
    CHECK(r.status == 0);
    CHECK_THAT(
        r.out,
        StartsWith("usage: firnline skier [--slope DEG] [--penetration CM] [--json] PIT\n\n"));
    CHECK_THAT(r.out, ContainsSubstring("  --penetration CM"));
    for (const char* name : {"caaml", "chart", "check", "lemons", "load", "pcm", "profile", "ram",
                             "runout", "settle", "size", "skier", "stability", "station",
                             "temperature", "thermal", "tests", "track", "wet"}) {
        INFO(name);
        auto h = run({name, "--help"});
        CHECK(h.status == 0);
        CHECK(h.out.size() > 80);
        CHECK(h.out.back() == '\n');
    }
}
