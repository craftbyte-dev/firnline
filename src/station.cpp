#include "firnline/station.hpp"

#include <array>
#include <format>
#include <fstream>
#include <iterator>

#include "firnline/error.hpp"
#include "firnline/text.hpp"

namespace firn {

namespace {

// Days from 1970-01-01 to a civil date in the proleptic Gregorian calendar (Hinnant's method).
std::int64_t days_from_civil(std::int64_t y, unsigned m, unsigned d) {
    y -= m <= 2 ? 1 : 0;
    std::int64_t era = (y >= 0 ? y : y - 399) / 400;
    auto yoe = static_cast<unsigned>(y - era * 400);
    unsigned doy = (153 * (m > 2 ? m - 3 : m + 9) + 2) / 5 + d - 1;
    unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + static_cast<std::int64_t>(doe) - 719468;
}

struct Civil {
    std::int64_t year;
    unsigned month;
    unsigned day;
};

Civil civil_from_days(std::int64_t z) {
    z += 719468;
    std::int64_t era = (z >= 0 ? z : z - 146096) / 146097;
    auto doe = static_cast<unsigned>(z - era * 146097);
    unsigned yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    std::int64_t y = static_cast<std::int64_t>(yoe) + era * 400;
    unsigned doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    unsigned mp = (5 * doy + 2) / 153;
    unsigned d = doy - (153 * mp + 2) / 5 + 1;
    unsigned m = mp < 10 ? mp + 3 : mp - 9;
    return {y + (m <= 2 ? 1 : 0), m, d};
}

bool leap(std::int64_t y) {
    return (y % 4 == 0 && y % 100 != 0) || y % 400 == 0;
}

unsigned days_in(std::int64_t y, unsigned m) {
    constexpr std::array<unsigned, 12> days{31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    return m == 2 && leap(y) ? 29 : days[m - 1];
}

std::optional<unsigned> digits(std::string_view s) {
    if (s.empty()) {
        return std::nullopt;
    }
    unsigned v = 0;
    for (char c : s) {
        if (c < '0' || c > '9') {
            return std::nullopt;
        }
        v = v * 10 + static_cast<unsigned>(c - '0');
    }
    return v;
}

enum class Column { time, hs, ta, vw, vwg, dw, rh, other };

Column column_of(std::string_view name) {
    std::string n = text::lower(text::trim(name));
    if (n == "time") {
        return Column::time;
    }
    if (n == "hs") {
        return Column::hs;
    }
    if (n == "ta") {
        return Column::ta;
    }
    if (n == "vw") {
        return Column::vw;
    }
    if (n == "vwg") {
        return Column::vwg;
    }
    if (n == "dw") {
        return Column::dw;
    }
    if (n == "rh") {
        return Column::rh;
    }
    return Column::other;
}

bool missing(std::string_view cell) {
    return cell.empty() || cell == "-" || text::iequals(cell, "NA") || text::iequals(cell, "NaN");
}

}  // namespace

Minutes parse_time(std::string_view s) {
    std::string_view t = text::trim(s);
    auto fail = [&]() -> Minutes {
        throw InputError("time '" + std::string(s) + "' is not written as 2025-02-10 06:00");
    };
    if (t.size() != 16 && t.size() != 19) {
        return fail();
    }
    if (t[4] != '-' || t[7] != '-' || (t[10] != ' ' && t[10] != 'T') || t[13] != ':') {
        return fail();
    }
    auto y = digits(t.substr(0, 4));
    auto mo = digits(t.substr(5, 2));
    auto d = digits(t.substr(8, 2));
    auto h = digits(t.substr(11, 2));
    auto mi = digits(t.substr(14, 2));
    if (!y || !mo || !d || !h || !mi || *mo < 1 || *mo > 12 || *d < 1 || *d > days_in(*y, *mo) ||
        *h > 23 || *mi > 59) {
        return fail();
    }
    if (t.size() == 19 && (t[16] != ':' || t.substr(17) != "00")) {
        return fail();
    }
    return days_from_civil(*y, *mo, *d) * 1440 + *h * 60 + *mi;
}

std::string format_date(Minutes t) {
    Civil c = civil_from_days(day_of(t));
    return std::format("{:04}-{:02}-{:02}", c.year, c.month, c.day);
}

std::string format_time(Minutes t) {
    Minutes in_day = t - day_of(t) * 1440;
    return std::format("{} {:02}:{:02}", format_date(t), in_day / 60, in_day % 60);
}

std::vector<Reading> parse_station(std::string_view all) {
    std::vector<Reading> out;
    std::vector<Column> columns;
    int line = 0;
    std::size_t start = 0;
    if (all.size() >= 3 && static_cast<unsigned char>(all[0]) == 0xEF &&
        static_cast<unsigned char>(all[1]) == 0xBB && static_cast<unsigned char>(all[2]) == 0xBF) {
        start = 3;
    }
    while (start < all.size()) {
        auto end = all.find('\n', start);
        std::string_view raw =
            all.substr(start, end == std::string_view::npos ? all.size() - start : end - start);
        start = end == std::string_view::npos ? all.size() : end + 1;
        ++line;
        std::string_view s = text::trim(raw);
        if (s.empty() || s.front() == '#') {
            continue;
        }
        auto cells = text::split(s, ',');
        if (columns.empty()) {
            bool has_time = false;
            for (auto c : cells) {
                columns.push_back(column_of(c));
                has_time = has_time || columns.back() == Column::time;
            }
            if (!has_time) {
                throw InputError("the header has no time column", line);
            }
            continue;
        }
        if (cells.size() != columns.size()) {
            throw InputError(
                std::format("expected {} cells, found {}", columns.size(), cells.size()), line);
        }
        Reading r{};
        for (std::size_t i = 0; i < cells.size(); ++i) {
            std::string_view cell = cells[i];
            if (columns[i] == Column::time) {
                try {
                    r.time = parse_time(cell);
                } catch (const InputError& e) {
                    throw InputError(e.what(), line);
                }
                continue;
            }
            if (columns[i] == Column::other || missing(cell)) {
                continue;
            }
            auto v = text::number(cell);
            if (!v) {
                throw InputError("'" + std::string(cell) + "' is not a number", line);
            }
            switch (columns[i]) {
                case Column::hs:
                    r.hs = v;
                    break;
                case Column::ta:
                    r.ta = v;
                    break;
                case Column::vw:
                    r.vw = v;
                    break;
                case Column::vwg:
                    r.vwg = v;
                    break;
                case Column::dw:
                    r.dw = v;
                    break;
                case Column::rh:
                    r.rh = v;
                    break;
                case Column::time:
                case Column::other:
                    break;
            }
        }
        if (!out.empty() && r.time <= out.back().time) {
            throw InputError("records must run forward in time, but " + format_time(r.time) +
                                 " follows " + format_time(out.back().time),
                             line);
        }
        out.push_back(r);
    }
    if (columns.empty()) {
        throw InputError("the station file is empty");
    }
    return out;
}

std::vector<Reading> read_station(std::istream& in) {
    std::string all((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    return parse_station(all);
}

std::vector<Reading> read_station_file(const std::filesystem::path& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        throw InputError("cannot open " + path.string());
    }
    return read_station(in);
}

}  // namespace firn
