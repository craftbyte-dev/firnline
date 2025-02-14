#include "firnline/wetness.hpp"

#include <algorithm>
#include <array>
#include <cstdlib>

#include "firnline/error.hpp"
#include "firnline/text.hpp"

namespace firn {

namespace {

constexpr std::array<char, 5> letters{'D', 'M', 'W', 'V', 'S'};

// Midpoints of the volume fraction bands: dry 0, moist 0 to 3, wet 3 to 8, very wet 8 to 15,
// soaked above 15.
constexpr std::array<double, 5> percent{0.0, 1.5, 5.5, 11.5, 15.0};

int step(char c) {
    for (std::size_t i = 0; i < letters.size(); ++i) {
        if (letters[i] == c || letters[i] == c - 'a' + 'A') {
            return static_cast<int>(i) + 1;
        }
    }
    return 0;
}

}  // namespace

Wetness Wetness::parse(std::string_view code) {
    std::string_view s = text::trim(code);
    auto fail = [&]() -> Wetness {
        throw InputError("unknown liquid water content '" + std::string(code) +
                         "', expected one of D, M, W, V, S or a range such as D-M");
    };
    if (s.size() == 1) {
        int a = step(s[0]);
        if (a == 0) {
            return fail();
        }
        return {a * 2, a * 2};
    }
    if (s.size() == 3 && s[1] == '-') {
        int a = step(s[0]);
        int b = step(s[2]);
        if (a == 0 || b == 0 || std::abs(a - b) != 1) {
            return fail();
        }
        return {std::min(a, b) * 2, std::max(a, b) * 2};
    }
    return fail();
}

std::string Wetness::code() const {
    std::string out(1, letters[static_cast<std::size_t>(low_ / 2 - 1)]);
    if (high_ != low_) {
        out += '-';
        out += letters[static_cast<std::size_t>(high_ / 2 - 1)];
    }
    return out;
}

double Wetness::water_percent() const noexcept {
    double a = percent[static_cast<std::size_t>(low_ / 2 - 1)];
    double b = percent[static_cast<std::size_t>(high_ / 2 - 1)];
    return (a + b) / 2.0;
}

}  // namespace firn
