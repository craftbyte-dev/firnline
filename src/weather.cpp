#include "firnline/weather.hpp"

#include <algorithm>
#include <cmath>

namespace firn {

namespace {

void raise(std::optional<double>& high, double v) {
    high = high ? std::max(*high, v) : v;
}

void widen(std::optional<double>& low, std::optional<double>& high, double v) {
    low = low ? std::min(*low, v) : v;
    raise(high, v);
}

}  // namespace

double new_snow_density(double air_c) {
    if (air_c <= 0) {
        return 67.92 + 51.25 * std::exp(air_c / 2.59);
    }
    return std::min(200.0, 119.17 + 20.0 * air_c);
}

double drift_rate(double wind_m_s, double drift_wind) {
    if (wind_m_s < drift_wind) {
        return 0;
    }
    return std::pow(wind_m_s, 3.8) / 233847.0;
}

std::vector<Day> daily(const std::vector<Reading>& records, const WeatherOptions& options) {
    std::vector<Day> out;
    double ta_sum = 0;
    double vw_sum = 0;
    int ta_n = 0;
    int vw_n = 0;
    double snowing_sum = 0;
    int snowing_n = 0;
    auto close = [&]() {
        if (out.empty()) {
            return;
        }
        Day& d = out.back();
        if (ta_n > 0) {
            d.ta_mean = ta_sum / ta_n;
        }
        if (vw_n > 0) {
            d.vw_mean = vw_sum / vw_n;
        }
        if (d.new_snow > 0) {
            if (snowing_n > 0) {
                d.density = new_snow_density(snowing_sum / snowing_n);
            } else if (d.ta_mean) {
                d.density = new_snow_density(*d.ta_mean);
            }
        }
        ta_sum = vw_sum = snowing_sum = 0;
        ta_n = vw_n = snowing_n = 0;
    };

    std::optional<double> previous_hs;
    for (std::size_t i = 0; i < records.size(); ++i) {
        const Reading& r = records[i];
        Minutes day = day_of(r.time);
        if (out.empty() || out.back().day != day) {
            close();
            Day fresh{};
            fresh.day = day;
            out.push_back(fresh);
        }
        Day& d = out.back();
        ++d.readings;
        if (r.hs) {
            if (!d.first_hs) {
                d.first_hs = r.hs;
            }
            d.hs = r.hs;
            // Look back over this day and to the last snow height of the day before, so snow
            // that fell yesterday is never counted again today.
            double lowest = *r.hs;
            for (std::size_t j = i; j-- > 0;) {
                if (records[j].hs) {
                    lowest = std::min(lowest, *records[j].hs);
                    if (day_of(records[j].time) < day) {
                        break;
                    }
                }
            }
            double rise = *r.hs - lowest;
            if (rise >= options.noise_cm) {
                d.new_snow = std::max(d.new_snow, rise);
            }
            if (previous_hs && *r.hs - *previous_hs > 0 && r.ta) {
                snowing_sum += *r.ta;
                ++snowing_n;
            }
            previous_hs = r.hs;
        }
        Minutes span = i + 1 < records.size() ? records[i + 1].time - r.time : 60;
        double hours = static_cast<double>(std::min<Minutes>(span, 180)) / 60.0;
        if (r.ta) {
            widen(d.ta_min, d.ta_max, *r.ta);
            if (*r.ta > 0) {
                d.warm_hours += hours;
            }
            ta_sum += *r.ta;
            ++ta_n;
        }
        if (r.vw) {
            raise(d.vw_max, *r.vw);
            vw_sum += *r.vw;
            ++vw_n;
            if (*r.vw >= options.drift_wind) {
                d.drift_hours += hours;
                d.transport += drift_rate(*r.vw, options.drift_wind) * hours * 3600.0;
            }
        }
        if (r.vwg) {
            raise(d.gust_max, *r.vwg);
        }
    }
    close();
    return out;
}

Despiked despike(const std::vector<Reading>& records, double limit_cm) {
    Despiked out{records, 0};
    auto& r = out.records;
    for (std::size_t i = 1; i + 1 < r.size(); ++i) {
        if (!r[i].hs || !records[i - 1].hs || !records[i + 1].hs) {
            continue;
        }
        double before = *records[i - 1].hs;
        double after = *records[i + 1].hs;
        double here = *r[i].hs;
        bool up = here - std::max(before, after) > limit_cm;
        bool down = std::min(before, after) - here > limit_cm;
        if ((up || down) && std::abs(before - after) <= limit_cm) {
            r[i].hs.reset();
            ++out.removed;
        }
    }
    return out;
}

std::vector<Outage> outages(const std::vector<Reading>& records) {
    std::vector<Outage> out;
    if (records.size() < 3) {
        return out;
    }
    std::vector<Minutes> steps;
    for (std::size_t i = 1; i < records.size(); ++i) {
        steps.push_back(records[i].time - records[i - 1].time);
    }
    std::vector<Minutes> sorted = steps;
    std::nth_element(sorted.begin(),
                     sorted.begin() + static_cast<std::ptrdiff_t>(sorted.size() / 2), sorted.end());
    Minutes usual = sorted[sorted.size() / 2];
    for (std::size_t i = 0; i < steps.size(); ++i) {
        if (steps[i] > 3 * usual) {
            out.push_back({records[i].time, records[i + 1].time});
        }
    }
    return out;
}

std::optional<Storm> largest_three_days(const std::vector<Day>& days) {
    std::optional<Storm> best;
    for (std::size_t i = 0; i < days.size(); ++i) {
        double sum = 0;
        for (std::size_t j = i + 1; j-- > 0 && days[j].day > days[i].day - 3;) {
            sum += days[j].new_snow;
        }
        if (!best || sum > best->new_snow) {
            best = Storm{days[i].day, sum};
        }
    }
    return best;
}

}  // namespace firn
