// The less travelled paths: empty inputs, files written to disk, and the answers a command gives
// when there is nothing to report.

#include <filesystem>
#include <fstream>
#include <string>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "cli_support.hpp"
#include "firnline/density.hpp"
#include "firnline/pit_reader.hpp"
#include "firnline/ram.hpp"
#include "firnline/thermal.hpp"

using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::StartsWith;
using firn::testing::run;
using firn::testing::small_pit;

namespace {

std::filesystem::path scratch(const char* name) {
    return std::filesystem::temp_directory_path() / name;
}

std::string write(const char* name, const std::string& text) {
    auto path = scratch(name).string();
    std::ofstream(path, std::ios::binary) << text;
    return path;
}

}  // namespace

TEST_CASE("the caaml command writes a file when asked", "[edges]") {
    auto path = scratch("firnline_edges.xml").string();
    auto r = run({"caaml", "--out", path, "-"}, small_pit);
    CHECK(r.status == 0);
    CHECK(r.out == "wrote " + path + "\n");
    CHECK(std::filesystem::file_size(path) > 500);
    std::filesystem::remove(path);
}

TEST_CASE("a path that never flattens has no runout", "[edges]") {
    auto r = run({"runout", "-"}, "distance,elevation\n0,1000\n100,900\n200,800\n");
    CHECK(r.status == 0);
    CHECK(r.out == "the path never flattens to 10 degrees, so it has no beta point\n");
}

TEST_CASE("an avalanche still moving at the end of the profile is said so", "[edges]") {
    auto r = run({"pcm", "-"}, "distance,elevation\n0,1000\n100,900\n200,800\n");
    CHECK_THAT(r.out, ContainsSubstring("still moving at the end of the profile\n"));
    auto csv = run({"pcm", "--csv", "-"}, "distance,elevation\n0,1000\n100,900\n");
    CHECK_THAT(csv.out, StartsWith("distance,elevation,speed m/s,pressure kPa,note\n0,1000,0.0,"));
}

TEST_CASE("a one layer pit without readings has little to weigh", "[edges]") {
    auto r = run({"stability", "--json", "-"}, "[layers]\n60 0 RG 1 1F 250 D\n");
    CHECK(r.status == 0);
    CHECK_THAT(r.out, ContainsSubstring("  \"rating\": null,\n"));
    CHECK_THAT(r.out, ContainsSubstring("  \"wet_instability\": false,\n"));
    CHECK_THAT(r.out, ContainsSubstring("  \"weakest_interface\": null,\n"));
    CHECK_THAT(r.out, ContainsSubstring("  \"near_surface_gradient\": null,\n"));
    auto text = run({"stability", "-"}, "[layers]\n60 0 RG 1 1F 250 D\n");
    CHECK_THAT(text.out, ContainsSubstring("stability: not known\n"));
}

TEST_CASE("a station file with a header and no records", "[edges]") {
    auto r = run({"station", "-"}, "time,hs,ta\n");
    CHECK(r.status == 0);
    CHECK(r.out == "the station file has no records\n");
    auto csv = run({"station", "--csv", "-"},
                   "time,hs,ta\n2025-02-10 06:00,100,2\n2025-02-10 07:00,100,1\n");
    CHECK_THAT(csv.out, StartsWith("date,HS,HN24,density,water mm,TA min,TA max,wind,gust"));
    auto warm =
        run({"station", "-"}, "time,hs,ta\n2025-02-10 06:00,100,2\n2025-02-10 07:00,100,1\n");
    CHECK_THAT(warm.out, ContainsSubstring("the air was above freezing for 2 hours\n"));
}

TEST_CASE("the track command reports what it cannot follow", "[edges]") {
    auto plain = write("firnline_edges_a.pit", "[layers]\n100 0 RG 1 1F 250 D\n");
    auto other =
        write("firnline_edges_b.pit", "[layers]\n100 50 RG 1 1F 250 D\n40 0 FC 1 4F 250 D\n");
    auto r = run({"track", plain, other});
    CHECK(r.out == "the first pit has no persistent weak layers to follow\n");
    auto lost = run({"track", other, plain});
    CHECK_THAT(lost.out, ContainsSubstring("  not found after this pit\n"));
    auto json = run({"track", "--json", other, plain});
    CHECK_THAT(json.out, ContainsSubstring("\"lemons\": null,"));
    CHECK(run({"track", "--tolerance", "0", other, plain}).status == 2);
    std::filesystem::remove(plain);
    std::filesystem::remove(other);
}

TEST_CASE("every grain class has a density line", "[edges]") {
    for (const char* code : {"PP", "MM", "DF", "RG", "FC", "DH", "SH", "MF", "IF"}) {
        INFO(code);
        auto form = firn::GrainForm::parse(code);
        double typical = firn::estimate_density(form, firn::typical_hardness(form));
        CHECK(typical > 30);
        CHECK(typical <= firn::ice_density);
    }
    CHECK(firn::estimate_density(firn::GrainForm::parse("IF"), 6) == 850);
    CHECK(firn::estimate_density(firn::GrainForm::parse("MM"), 4) == 400);
}

TEST_CASE("a negative ram resistance reads as the softest snow", "[edges]") {
    CHECK(firn::hardness_from_ram(-5) == 0.5);
    CHECK(firn::ram_layers({1, 1, {}}).empty());
}

TEST_CASE("layers beyond the readings give no gradient", "[edges]") {
    auto p = firn::parse_pit(
        "[layers]\n100 80 PP 1 F 80 D\n80 40 RG 1 1F 230 D\n40 0 FC 1 4F 260 D\n"
        "[temperatures]\n70 -5\n50 -3\n");
    auto g = firn::layer_gradients(p);
    REQUIRE(g.size() == 1);
    CHECK(g[0].top == 70);
    CHECK(g[0].bottom == 50);
    CHECK(*firn::temperature_at(p, 60) == -4);
}
