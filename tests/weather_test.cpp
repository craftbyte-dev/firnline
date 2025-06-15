#include "firnline/weather.hpp"

#include <cmath>
#include <format>
#include <string>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

using Catch::Matchers::WithinAbs;
using Catch::Matchers::WithinRel;

namespace {

// Three days of hourly records: 25 cm of snow falls through the second day at -6 C under a
// strong wind, then the pack settles at -12 C.
std::vector<firn::Reading> storm() {
    std::string text = "time,hs,ta,vw,vwg\n";
    for (int h = 0; h < 72; ++h) {
        double hs = 100;
        double ta = -3;
        double vw = 2;
        if (h >= 24 && h < 48) {
            hs = 100 + 25.0 * (h - 23) / 24.0;
            ta = -6;
            vw = h < 36 ? 9 : 5;
        } else if (h >= 48) {
            hs = 125 - 0.1 * (h - 47);
            ta = -12;
        }
        text += std::format("2025-02-{:02} {:02}:00,{},{},{},{}\n", 10 + h / 24, h % 24, hs, ta, vw,
                            vw * 1.6);
    }
    return firn::parse_station(text);
}

}  // namespace

TEST_CASE("new snow is lighter the colder it falls", "[weather]") {
    CHECK_THAT(firn::new_snow_density(0), WithinAbs(67.92 + 51.25, 1e-9));
    CHECK_THAT(firn::new_snow_density(-10), WithinAbs(67.92 + 51.25 * std::exp(-10 / 2.59), 1e-9));
    CHECK(firn::new_snow_density(-20) < firn::new_snow_density(-5));
    CHECK_THAT(firn::new_snow_density(2), WithinAbs(159.17, 1e-9));
    CHECK(firn::new_snow_density(8) == 200);
}

TEST_CASE("records are summed by calendar day", "[weather]") {
    auto days = firn::daily(storm());
    REQUIRE(days.size() == 3);
    CHECK(firn::format_date(days[0].day * 1440) == "2025-02-10");
    CHECK(days[0].readings == 24);
    CHECK(days[1].hs == 125);
    CHECK(days[1].ta_min == -6);
    CHECK(days[2].ta_mean == -12);
}

TEST_CASE("a day's new snow is its largest rise since the day before ended", "[weather]") {
    auto days = firn::daily(storm());
    CHECK(days[0].new_snow == 0);
    CHECK_THAT(days[1].new_snow, WithinAbs(25, 1e-9));
    // Settlement never counts as new snow.
    CHECK(days[2].new_snow == 0);
}

TEST_CASE("new snow density comes from the air while it snowed", "[weather]") {
    auto days = firn::daily(storm());
    REQUIRE(days[1].density.has_value());
    CHECK_THAT(*days[1].density, WithinRel(firn::new_snow_density(-6), 1e-12));
    CHECK_THAT(days[1].new_water(), WithinRel(25 * firn::new_snow_density(-6) / 100, 1e-12));
    CHECK_FALSE(days[0].density.has_value());
    CHECK(days[0].new_water() == 0);
}

TEST_CASE("drift hours count the time the wind could move snow", "[weather]") {
    auto days = firn::daily(storm());
    CHECK(days[0].drift_hours == 0);
    CHECK_THAT(days[1].drift_hours, WithinAbs(12, 1e-9));
    CHECK(days[1].vw_max == 9);
    CHECK_THAT(*days[1].gust_max, WithinAbs(14.4, 1e-9));
    CHECK_THAT(*days[1].vw_mean, WithinAbs(7, 1e-9));
}

TEST_CASE("small rises are taken as sensor noise", "[weather]") {
    auto r = firn::parse_station(
        "time,hs\n2025-02-10 06:00,100\n2025-02-10 12:00,100.6\n2025-02-10 18:00,100.2\n");
    auto days = firn::daily(r);
    CHECK(days[0].new_snow == 0);
    firn::WeatherOptions fine;
    fine.noise_cm = 0.5;
    CHECK_THAT(firn::daily(r, fine)[0].new_snow, WithinAbs(0.6, 1e-9));
}

TEST_CASE("the largest three day total runs over neighbouring days", "[weather]") {
    auto days = firn::daily(storm());
    auto storm3 = firn::largest_three_days(days);
    REQUIRE(storm3.has_value());
    CHECK_THAT(storm3->new_snow, WithinAbs(25, 1e-9));
    CHECK(storm3->last_day == days[1].day);
    CHECK_FALSE(firn::largest_three_days({}).has_value());
}

TEST_CASE("days missing from the record end a three day run", "[weather]") {
    std::vector<firn::Day> days(2);
    days[0].day = 100;
    days[0].new_snow = 20;
    days[1].day = 105;
    days[1].new_snow = 15;
    auto s = firn::largest_three_days(days);
    CHECK(s->new_snow == 20);
    CHECK(s->last_day == 100);
}

TEST_CASE("a storm across midnight is shared between the days, not counted twice", "[weather]") {
    auto r = firn::parse_station(
        "time,hs\n2025-02-10 12:00,100\n2025-02-10 22:00,110\n2025-02-11 04:00,118\n"
        "2025-02-11 20:00,117\n");
    auto days = firn::daily(r);
    REQUIRE(days.size() == 2);
    CHECK_THAT(days[0].new_snow, WithinAbs(10, 1e-9));
    CHECK_THAT(days[1].new_snow, WithinAbs(8, 1e-9));
}

TEST_CASE("wind carries snow by the 3.8th power of its speed", "[weather]") {
    CHECK(firn::drift_rate(5) == 0);
    CHECK_THAT(firn::drift_rate(10), WithinRel(std::pow(10.0, 3.8) / 233847.0, 1e-12));
    CHECK_THAT(firn::drift_rate(20) / firn::drift_rate(10), WithinRel(std::pow(2.0, 3.8), 1e-12));
    CHECK(firn::drift_rate(6, 5) > 0);
}

TEST_CASE("days add up the snow the wind carried", "[weather]") {
    auto days = firn::daily(storm());
    CHECK(days[0].transport == 0);
    CHECK_THAT(days[1].transport, WithinRel(firn::drift_rate(9) * 12 * 3600, 1e-9));
}

TEST_CASE("hours above freezing are counted", "[weather]") {
    auto r = firn::parse_station(
        "time,ta\n2025-03-10 10:00,-1\n2025-03-10 11:00,1.5\n2025-03-10 12:00,2\n"
        "2025-03-10 13:00,0\n");
    auto days = firn::daily(r);
    CHECK_THAT(days[0].warm_hours, WithinAbs(2, 1e-12));
}

TEST_CASE("a snow height that jumps and comes straight back is taken out", "[weather]") {
    auto r = firn::parse_station(
        "time,hs\n2025-02-10 06:00,100\n2025-02-10 07:00,135\n2025-02-10 08:00,101\n"
        "2025-02-10 09:00,70\n2025-02-10 10:00,101\n2025-02-10 11:00,102\n");
    auto d = firn::despike(r);
    CHECK(d.removed == 2);
    CHECK_FALSE(d.records[1].hs.has_value());
    CHECK_FALSE(d.records[3].hs.has_value());
    CHECK(d.records[5].hs == 102);
    CHECK(firn::daily(d.records)[0].new_snow == 2);
    CHECK(firn::daily(r)[0].new_snow == 35);
}

TEST_CASE("a real step in the snow height is kept", "[weather]") {
    auto r = firn::parse_station(
        "time,hs\n2025-02-10 06:00,100\n2025-02-10 07:00,115\n2025-02-10 08:00,130\n");
    CHECK(firn::despike(r).removed == 0);
    CHECK(firn::despike(r, 5).removed == 0);
}

TEST_CASE("stretches without records are found", "[weather]") {
    auto r = firn::parse_station(
        "time,hs\n2025-02-10 06:00,100\n2025-02-10 07:00,100\n2025-02-10 08:00,100\n"
        "2025-02-10 15:00,100\n2025-02-10 16:00,100\n");
    auto gaps = firn::outages(r);
    REQUIRE(gaps.size() == 1);
    CHECK(firn::format_time(gaps[0].from) == "2025-02-10 08:00");
    CHECK(firn::format_time(gaps[0].to) == "2025-02-10 15:00");
    CHECK(firn::outages(firn::parse_station("time\n2025-02-10 06:00\n")).empty());
}

TEST_CASE("days without new snow show how far the pack settled", "[weather]") {
    auto days = firn::daily(storm());
    // The third day settles 0.1 cm an hour from 124.9 at midnight to 122.6 at 23:00.
    REQUIRE(days[2].settled().has_value());
    CHECK_THAT(*days[2].settled(), WithinAbs(2.3, 1e-9));
    CHECK_THAT(*days[2].settlement_rate(), WithinAbs(2.3 / 124.9 * 100, 1e-9));
    CHECK_FALSE(days[1].settled().has_value());
    CHECK(*days[0].settled() == 0);
}

TEST_CASE("a day with a single snow height has no settlement", "[weather]") {
    auto days = firn::daily(firn::parse_station("time,hs\n2025-02-10 06:00,100\n"));
    CHECK_FALSE(days[0].settled().has_value());
    CHECK_FALSE(days[0].settlement_rate().has_value());
}
