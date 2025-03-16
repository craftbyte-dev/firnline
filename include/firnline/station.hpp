#pragma once

#include <cstdint>
#include <filesystem>
#include <istream>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace firn {

/// A clock time as minutes since 1970-01-01 00:00, in whatever time zone the station logs in.
using Minutes = std::int64_t;

/// Reads "2025-02-10 06:00", "2025-02-10T06:00" or "2025-02-10T06:00:00". Seconds must be zero.
/// Throws InputError otherwise.
Minutes parse_time(std::string_view s);

/// The time written back as "2025-02-10 06:00".
std::string format_time(Minutes t);

/// The date alone, "2025-02-10".
std::string format_date(Minutes t);

/// The day a time falls on, counted from 1970-01-01.
inline Minutes day_of(Minutes t) {
    return t >= 0 ? t / 1440 : (t - 1439) / 1440;
}

/// One record of an automatic weather station. Anything but the time may be missing.
struct Reading {
    Minutes time;
    std::optional<double> hs;   ///< snow height, cm
    std::optional<double> ta;   ///< air temperature, C
    std::optional<double> vw;   ///< mean wind speed, m/s
    std::optional<double> vwg;  ///< wind gust, m/s
    std::optional<double> dw;   ///< wind direction, degrees from north
    std::optional<double> rh;   ///< relative humidity, percent
};

/// Reads station records as comma separated values with a header row. The header names the
/// columns: "time" is required and "hs", "ta", "vw", "vwg", "dw" and "rh" may follow in any
/// order; other columns are skipped. An empty cell, "-", "NA" or "NaN" is a missing value. The
/// records must run forward in time with no time given twice. Throws InputError naming the line.
std::vector<Reading> parse_station(std::string_view text);

std::vector<Reading> read_station(std::istream& in);

std::vector<Reading> read_station_file(const std::filesystem::path& path);

}  // namespace firn
