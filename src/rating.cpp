#include "firnline/rating.hpp"

#include <format>

namespace firn {

namespace {

bool sudden(const std::string& character) {
    return character == "SC" || character == "SP" || character == "Q1";
}

Rating better(Rating r) {
    return r == Rating::poor ? Rating::fair : Rating::good;
}

TestRating rate_ect(const StabilityTest& t) {
    if (!t.score) {
        return {Rating::good, false, "no fracture"};
    }
    if (t.propagation == Propagation::not_across) {
        return {Rating::good, false, "the fracture did not cross the column"};
    }
    if (*t.score <= 21) {
        return {Rating::poor, true, "crossed the column within 21 taps"};
    }
    return {Rating::fair, true, "crossed the column, but only after 21 taps"};
}

TestRating rate_ct(const StabilityTest& t) {
    if (!t.score) {
        return {Rating::good, false, "no fracture"};
    }
    int taps = *t.score;
    if (t.character.empty()) {
        Rating r = taps <= 10 ? Rating::poor : taps <= 20 ? Rating::fair : Rating::good;
        return {r, false, "fracture character not recorded, rated on taps alone"};
    }
    if (sudden(t.character)) {
        if (taps <= 10) {
            return {Rating::poor, true, "sudden fracture within 10 taps"};
        }
        if (taps <= 20) {
            return {Rating::fair, true, "sudden fracture within 20 taps"};
        }
        return {Rating::good, false, "sudden fracture, but only from the shoulder"};
    }
    if (taps <= 10) {
        return {Rating::fair, false, "resistant fracture within 10 taps"};
    }
    return {Rating::good, false, "resistant fracture"};
}

TestRating rate_rb(const StabilityTest& t) {
    int step = *t.score;
    if (step >= 7) {
        return {Rating::good, false, "no failure in seven steps"};
    }
    Rating r = step <= 3 ? Rating::poor : step <= 5 ? Rating::fair : Rating::good;
    bool whole = t.character != "EB";
    std::string why = std::format("failed at step {}", step);
    if (!whole) {
        r = better(r);
        why += ", edge of the block only";
    } else if (!t.character.empty()) {
        why += t.character == "WB" ? ", whole block" : ", most of the block";
    }
    return {r, whole && step <= 5, why};
}

TestRating rate_pst(const StabilityTest& t) {
    double ratio = *t.cut_cm / *t.column_cm;
    if (t.propagation != Propagation::to_end) {
        return {Rating::good, false,
                t.propagation == Propagation::arrest ? "fracture arrested" : "the slab broke"};
    }
    std::string why = std::format("ran to the end from a cut of {:.0f}%", ratio * 100);
    if (ratio < 0.5) {
        return {Rating::poor, true, why};
    }
    return {Rating::fair, true, why};
}

}  // namespace

std::string_view rating_name(Rating r) {
    switch (r) {
        case Rating::good:
            return "good";
        case Rating::fair:
            return "fair";
        case Rating::poor:
            return "poor";
    }
    return "";
}

std::optional<TestRating> rate(const StabilityTest& test) {
    switch (test.kind) {
        case TestKind::extended_column:
            return rate_ect(test);
        case TestKind::compression:
            return rate_ct(test);
        case TestKind::rutschblock:
            return rate_rb(test);
        case TestKind::propagation_saw:
            return rate_pst(test);
        case TestKind::shear_frame:
            return std::nullopt;
    }
    return std::nullopt;
}

std::vector<RatedTest> rate_tests(const Profile& profile) {
    std::vector<RatedTest> out;
    for (const auto& t : profile.tests()) {
        const Layer* layer = t.height ? profile.layer_at(*t.height) : nullptr;
        out.push_back({&t, rate(t), layer});
    }
    return out;
}

std::optional<Rating> worst(const std::vector<RatedTest>& rated) {
    std::optional<Rating> out;
    for (const auto& r : rated) {
        if (r.rating && (!out || static_cast<int>(r.rating->rating) > static_cast<int>(*out))) {
            out = r.rating->rating;
        }
    }
    return out;
}

}  // namespace firn
