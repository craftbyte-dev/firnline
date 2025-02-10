#include "firnline/hardness.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <optional>

#include "firnline/error.hpp"
#include "firnline/text.hpp"

namespace firn {

namespace {

struct Step {
    std::string_view code;
    int index;
};

// Two character codes come first so "4F" is not read as a stray digit before "F".
constexpr std::array<Step, 6> steps{{
    {"4F", 2},
    {"1F", 3},
    {"F", 1},
    {"P", 4},
    {"K", 5},
    {"I", 6},
}};

constexpr std::array<std::string_view, 6> names{"F", "4F", "1F", "P", "K", "I"};

// Ram resistance in N for each step, as tabulated by Fierz and others (2009).
constexpr std::array<Hardness::Band, 6> bands{{
    {0, 50},
    {50, 175},
    {175, 390},
    {390, 715},
    {715, 1200},
    {1200, 2500},
}};

/// Reads one step from the front of the view, advancing past it.
std::optional<int> take_step(std::string_view& s) {
    for (const auto& step : steps) {
        if (s.size() >= step.code.size() &&
            text::iequals(s.substr(0, step.code.size()), step.code)) {
            s.remove_prefix(step.code.size());
            return step.index;
        }
    }
    return std::nullopt;
}

std::string thirds_code(int thirds) {
    int step = (thirds + 1) / 3;
    std::string out(names[static_cast<std::size_t>(step - 1)]);
    int rest = thirds - step * 3;
    if (rest > 0) {
        out += '+';
    } else if (rest < 0) {
        out += '-';
    }
    return out;
}

}  // namespace

Hardness Hardness::parse(std::string_view code) {
    std::string_view s = text::trim(code);
    auto fail = [&]() -> Hardness {
        throw InputError("unknown hand hardness '" + std::string(code) + "'");
    };
    auto first = take_step(s);
    if (!first) {
        return fail();
    }
    if (s.empty()) {
        return {*first * 3, *first * 3};
    }
    if (s == "+") {
        if (*first == 6) {
            return fail();
        }
        return {*first * 3 + 1, *first * 3 + 1};
    }
    if (s.front() != '-') {
        return fail();
    }
    s.remove_prefix(1);
    if (s.empty()) {
        if (*first == 1) {
            // "F-" is the softest code there is; it sits a third below fist.
            return {2, 2};
        }
        return {*first * 3 - 1, *first * 3 - 1};
    }
    auto second = take_step(s);
    if (!second || !s.empty() || *second == *first) {
        return fail();
    }
    int a = std::min(*first, *second) * 3;
    int b = std::max(*first, *second) * 3;
    return {a, b};
}

Hardness Hardness::nearest(double index) {
    int thirds = static_cast<int>(std::lround(index * 3.0));
    thirds = std::clamp(thirds, 2, 18);
    return {thirds, thirds};
}

std::string Hardness::code() const {
    if (low_ == high_) {
        return thirds_code(low_);
    }
    return thirds_code(low_) + "-" + thirds_code(high_);
}

Hardness::Band Hardness::ram_resistance() const noexcept {
    auto step = [](int thirds) {
        return static_cast<std::size_t>(std::clamp((thirds + 1) / 3, 1, 6) - 1);
    };
    return {bands[step(low_)].low, bands[step(high_)].high};
}

}  // namespace firn
