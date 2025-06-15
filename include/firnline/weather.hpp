#pragma once

#include <optional>
#include <vector>

#include "firnline/station.hpp"

namespace firn {

/// The density of freshly fallen snow in kg/m3 from the air temperature in C, by Hedstrom and
/// Pomeroy (1998): 67.92 + 51.25 exp(T / 2.59) at or below freezing, and 119.17 + 20 T, at most
/// 200, above it.
double new_snow_density(double air_c);

struct WeatherOptions {
    /// The mean wind speed in m/s at which dry snow starts to drift. Li and Pomeroy (1997) found
    /// 7.7 m/s on average for dry snow.
    double drift_wind = 7.7;
    /// A rise of the snow height smaller than this is taken as sensor noise, cm.
    double noise_cm = 1.0;
};

/// One day of station records.
struct Day {
    Minutes day;  ///< days since 1970-01-01
    int readings = 0;
    std::optional<double> hs;       ///< the last snow height of the day, cm
    double new_snow = 0;            ///< HN24, cm
    std::optional<double> density;  ///< of the new snow, kg/m3, when there was any
    std::optional<double> ta_min;
    std::optional<double> ta_max;
    std::optional<double> ta_mean;
    std::optional<double> vw_mean;
    std::optional<double> vw_max;
    std::optional<double> gust_max;
    double drift_hours = 0;          ///< hours with the wind at or above the drift speed
    double transport = 0;            ///< snow the wind could carry over each metre of a ridge, kg/m
    double warm_hours = 0;           ///< hours with the air above freezing
    std::optional<double> first_hs;  ///< the first snow height of the day, cm

    /// How far the snow height fell over a day without new snow, cm: the pack settling, or
    /// melting when the air was warm. Nothing on a day with new snow or without two heights.
    std::optional<double> settled() const noexcept {
        if (new_snow > 0 || !first_hs || !hs || readings < 2) {
            return std::nullopt;
        }
        return *first_hs > *hs ? *first_hs - *hs : 0.0;
    }

    /// The settlement as a share of the snow height, percent per day.
    std::optional<double> settlement_rate() const noexcept {
        auto s = settled();
        if (!s || !first_hs || *first_hs <= 0) {
            return std::nullopt;
        }
        return *s / *first_hs * 100.0;
    }

    /// The water in the new snow, mm.
    double new_water() const noexcept { return density ? new_snow * *density / 100.0 : 0; }
};

/// Sums the records day by day.
///
/// The new snow of a day (HN24) is the largest rise of the snow height above its lowest value
/// since the last record of the day before, over every record of the day, so a storm across
/// midnight is shared between the days and never counted twice. Settlement during a storm makes
/// this a little less than a board would show. The new snow density comes from the mean air
/// temperature over the records where the snow height rose. Each record stands for the time to the
/// next one, at most three hours, when counting drift hours.
std::vector<Day> daily(const std::vector<Reading>& records, const WeatherOptions& options = {});

/// The rate at which wind carries snow across each metre of width, kg/(m s), by Tabler (1991):
/// the 3.8th power of the wind speed at 10 m over 233,847. Below the drift speed nothing moves.
double drift_rate(double wind_m_s, double drift_wind = 7.7);

/// Snow height readings that jump away from both neighbours by more than a limit and come
/// straight back, as when something passes under the sensor, are taken out before new snow is
/// counted. Returns the records with those readings missing, and how many were taken out.
struct Despiked {
    std::vector<Reading> records;
    int removed = 0;
};
Despiked despike(const std::vector<Reading>& records, double limit_cm = 10);

/// A stretch with no records at all, from the last record before it to the first after it.
struct Outage {
    Minutes from;
    Minutes to;
};

/// The stretches where the records stop for more than three times their usual interval, which is
/// the median time between records.
std::vector<Outage> outages(const std::vector<Reading>& records);

/// The most new snow in any run of three days in a row, as cm, with the day the run ends on.
struct Storm {
    Minutes last_day;
    double new_snow;
};
std::optional<Storm> largest_three_days(const std::vector<Day>& days);

}  // namespace firn
