// The readme has to keep up with the program: every command it lists must exist, every command
// must be listed, and every example command line in it must run.

#include <algorithm>
#include <filesystem>
#include <string>
#include <vector>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "cli_support.hpp"
#include "firnline/lines.hpp"
#include "firnline/text.hpp"

using Catch::Matchers::ContainsSubstring;
using firn::testing::run;

namespace {

const std::filesystem::path root = std::filesystem::path(FIRNLINE_EXAMPLES).parent_path();

std::string readme() {
    return firn::text::read_file(root / "README.md");
}

/// The names in the first column of the readme's command table.
std::vector<std::string> listed() {
    std::vector<std::string> out;
    std::string text = readme();
    for (const auto& line : firn::text::lines(text)) {
        std::string_view s = line.text;
        if (s.starts_with("| `")) {
            auto end = s.find('`', 3);
            out.emplace_back(s.substr(3, end - 3));
        }
    }
    return out;
}

/// The example command lines in the shell blocks, with the program name dropped and paths made
/// absolute.
std::vector<std::vector<std::string>> examples() {
    std::vector<std::vector<std::string>> out;
    std::string text = readme();
    bool in_shell = false;
    for (const auto& line : firn::text::lines(text)) {
        if (line.text.starts_with("```")) {
            in_shell = line.text == "```sh";
            continue;
        }
        if (!in_shell || !line.text.starts_with("firnline ")) {
            continue;
        }
        std::vector<std::string> words;
        for (auto w : firn::text::fields(line.text.substr(9))) {
            std::string word(w);
            if (word.starts_with("examples/")) {
                word = (root / word).string();
            }
            words.push_back(word);
        }
        out.push_back(words);
    }
    return out;
}

}  // namespace

TEST_CASE("the readme lists every command and only real ones", "[readme]") {
    auto names = listed();
    REQUIRE(names.size() >= 18);
    auto usage = run({"help"}).out;
    for (const auto& name : names) {
        INFO(name);
        CHECK(run({"help", name}).status == 0);
    }
    for (const auto& line : firn::text::lines(usage)) {
        auto f = firn::text::fields(line.text);
        if (line.text.starts_with("  ") && !f.empty()) {
            INFO(f[0]);
            CHECK(std::find(names.begin(), names.end(), std::string(f[0])) != names.end());
        }
    }
}

TEST_CASE("every example in the readme runs", "[readme]") {
    auto all = examples();
    REQUIRE(all.size() >= 8);
    auto svg = std::filesystem::temp_directory_path() / "firnline_readme.svg";
    for (auto words : all) {
        for (auto& w : words) {
            if (w.ends_with(".svg")) {
                w = svg.string();
            }
        }
        INFO(words[0]);
        auto r = run(words);
        CHECK(r.status == 0);
        CHECK(r.err.empty());
    }
    std::filesystem::remove(svg);
}

TEST_CASE("help names a command or refuses", "[readme]") {
    auto r = run({"help", "lemons"});
    CHECK_THAT(r.out, ContainsSubstring("usage: firnline lemons"));
    auto bad = run({"help", "avalanche"});
    CHECK(bad.status == 2);
    CHECK_THAT(bad.err, ContainsSubstring("no help for 'avalanche', which is not a command"));
}
