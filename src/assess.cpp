#include "firnline/assess.hpp"

#include <algorithm>
#include <cmath>
#include <format>

#include "firnline/skier.hpp"
#include "firnline/wet.hpp"

namespace firn {

namespace {

void lower_to(std::optional<Rating>& r, Rating to) {
    if (!r || static_cast<int>(to) > static_cast<int>(*r)) {
        r = to;
    }
}

}  // namespace

Assessment assess(const Profile& profile, double slope_degrees) {
    Assessment a;
    auto rated = rate_tests(profile);
    a.rating = worst(rated);
    a.weakest = worst_interface(profile);

    for (const auto& r : rated) {
        if (!r.rating) {
            continue;
        }
        a.propagation = a.propagation || r.rating->propagation_likely;
        if (r.rating->rating != Rating::good) {
            a.reasons.push_back(std::format("{} is {}: {}", r.test->code(),
                                            rating_name(r.rating->rating), r.rating->reason));
        }
    }

    if (a.weakest && a.weakest->critical()) {
        double at = a.weakest->height;
        bool tested = std::any_of(rated.begin(), rated.end(), [&](const RatedTest& r) {
            return r.test->height && std::abs(*r.test->height - at) <= 2 && r.rating &&
                   r.rating->rating != Rating::good;
        });
        if (tested && a.rating == Rating::fair) {
            a.rating = Rating::poor;
            a.reasons.push_back(
                std::format("a test failed at the interface {:g} cm deep that has {} lemons",
                            a.weakest->depth, a.weakest->sum()));
        } else if (!a.rating) {
            a.rating = Rating::fair;
            a.reasons.push_back(
                std::format("no tests, but the interface {:g} cm deep has {} lemons",
                            a.weakest->depth, a.weakest->sum()));
        }
    } else if (!a.rating && a.weakest) {
        a.rating = Rating::good;
        a.reasons.push_back(
            std::format("no tests, and no interface has more than {} lemons", a.weakest->sum()));
    }

    for (const auto& i : skier_indices(profile, slope_degrees)) {
        a.lowest_sk38 = a.lowest_sk38 ? std::min(*a.lowest_sk38, i.sk38) : i.sk38;
    }
    if (a.lowest_sk38 && *a.lowest_sk38 < 1.5) {
        bool overload = *a.lowest_sk38 < 1;
        lower_to(a.rating, overload ? Rating::poor : Rating::fair);
        a.reasons.push_back(std::format("SK38 of {:.2f}{}", *a.lowest_sk38,
                                        overload ? ": a skier can overload the weak layer" : ""));
    }
    WetAnalysis wet = analyse_wetness(profile);
    if (wet.isothermal == true) {
        for (const auto& b : wet.barriers) {
            if (b.wet_above) {
                lower_to(a.rating, Rating::poor);
                a.wet_instability = true;
                a.reasons.push_back(
                    std::format("the pack is isothermal and water stands above a capillary barrier "
                                "{:g} cm deep",
                                b.depth));
                break;
            }
        }
        if (!a.wet_instability && wet.wetting_front && *wet.wetting_front > 20) {
            lower_to(a.rating, Rating::fair);
            a.wet_instability = true;
            a.reasons.push_back(
                std::format("the pack is isothermal and wet from the surface down to {:g} cm",
                            *wet.wetting_front));
        }
    }
    return a;
}

}  // namespace firn
