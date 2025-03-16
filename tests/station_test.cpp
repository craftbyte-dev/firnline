#include "firnline/station.hpp"

#include <sstream>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "firnline/error.hpp"

using Catch::Matchers::ContainsSubstring;
using firn::parse_station;
using firn::parse_time;

TEST_CASE("times read as minutes since 1970", "[station]") {
    CHECK(parse_time("1970-01-01 00:00") == 0);
    CHECK(parse_time("1970-01-02 00:01") == 1441);
    CHECK(parse_time("2025-02-10T06:00") == parse_time("2025-02-10 06:00"));
    CHECK(parse_time("2025-02-10T06:00:00") == parse_time("2025-02-10 06:00"));
    CHECK(parse_time("2025-03-01 00:00") - parse_time("2025-02-28 00:00") == 1440);
    CHECK(parse_time("2024-03-01 00:00") - parse_time("2024-02-28 00:00") == 2880);
}

TEST_CASE("times write back the way they were read", "[station]") {
    for (const char* t : {"2025-02-10 06:00", "2024-02-29 23:59", "2000-01-01 00:00",
                          "1969-12-31 23:30", "2100-12-31 12:00"}) {
        INFO(t);
        CHECK(firn::format_time(parse_time(t)) == t);
    }
    CHECK(firn::format_date(parse_time("2025-02-10 06:00")) == "2025-02-10");
    CHECK(firn::day_of(parse_time("1969-12-31 23:30")) == -1);
}

TEST_CASE("times that are not real are refused", "[station]") {
    for (const char* bad : {"", "2025-02-10", "2025-02-30 06:00", "2025-13-01 06:00",
                            "2025-02-10 24:00", "2025-02-10 06:60", "2025/02/10 06:00",
                            "2025-02-10 06:00:30", "2023-02-29 00:00", "2025-02-10 6:00"}) {
        INFO(bad);
        CHECK_THROWS_AS(parse_time(bad), firn::InputError);
    }
}

TEST_CASE("station records read by their header names", "[station]") {
    auto r = parse_station(
        "time,ta,hs,vw,dw,vwg,rh,battery\n"
        "2025-02-10 06:00,-8.5,182,4.2,310,9.1,88,12.7\n"
        "2025-02-10 07:00,-8.1,183,,-,NA,NaN,12.6\n");
    REQUIRE(r.size() == 2);
    CHECK(r[0].ta == -8.5);
    CHECK(r[0].hs == 182);
    CHECK(r[0].vw == 4.2);
    CHECK(r[0].dw == 310);
    CHECK(r[0].vwg == 9.1);
    CHECK(r[0].rh == 88);
    CHECK(r[1].hs == 183);
    CHECK_FALSE(r[1].vw.has_value());
    CHECK_FALSE(r[1].dw.has_value());
    CHECK_FALSE(r[1].vwg.has_value());
    CHECK_FALSE(r[1].rh.has_value());
}

TEST_CASE("comments, blank lines and Windows endings are skipped", "[station]") {
    auto r = parse_station("# station Col\r\ntime,hs\r\n\r\n2025-02-10 06:00,100\r\n");
    REQUIRE(r.size() == 1);
    CHECK(r[0].hs == 100);
}

TEST_CASE("bad station records name their line", "[station]") {
    CHECK_THROWS_WITH(parse_station("hs,ta\n"), "line 1: the header has no time column");
    CHECK_THROWS_WITH(parse_station("time,hs\n2025-02-10 06:00\n"),
                      "line 2: expected 2 cells, found 1");
    CHECK_THROWS_WITH(parse_station("time,hs\n2025-02-10 06:00,deep\n"),
                      "line 2: 'deep' is not a number");
    CHECK_THROWS_WITH(parse_station("time,hs\nyesterday,10\n"),
                      ContainsSubstring("line 2: time 'yesterday'"));
    CHECK_THROWS_WITH(parse_station("time,hs\n2025-02-10 07:00,10\n2025-02-10 06:00,11\n"),
                      "line 3: records must run forward in time, but 2025-02-10 06:00 follows "
                      "2025-02-10 07:00");
    CHECK_THROWS_WITH(parse_station(""), "the station file is empty");
}

TEST_CASE("station records read from streams", "[station]") {
    std::istringstream in("time,hs\n2025-02-10 06:00,100\n2025-02-10 07:00,101\n");
    CHECK(firn::read_station(in).size() == 2);
    CHECK_THROWS_AS(firn::read_station_file("no/such/station.csv"), firn::InputError);
}
