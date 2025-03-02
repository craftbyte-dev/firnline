#include "firnline/field_tests.hpp"

#include <array>
#include <format>
#include <vector>

#include "firnline/error.hpp"
#include "firnline/text.hpp"

namespace firn {

namespace {

constexpr std::array<std::string_view, 8> ct_characters{"SC",  "SP", "RP", "PC",
                                                        "BRK", "Q1", "Q2", "Q3"};
constexpr std::array<std::string_view, 3> rb_releases{"WB", "MB", "EB"};

[[noreturn]] void fail(const std::string& message) {
    throw InputError(message);
}

int taps(std::string_view digits, std::string_view code, int most) {
    auto n = text::integer(digits);
    if (!n || *n < 1 || *n > most) {
        fail("'" + std::string(code) + "' needs a score from 1 to " + std::to_string(most));
    }
    return *n;
}

template <std::size_t N>
std::string known(std::string_view token, const std::array<std::string_view, N>& allowed,
                  const char* what) {
    std::string up = text::upper(token);
    for (auto a : allowed) {
        if (a == up) {
            return up;
        }
    }
    fail("unknown " + std::string(what) + " '" + std::string(token) + "'");
}

/// Reads the head of the result, the code with its score: ECTP12, CT13, RB4 and so on.
void read_head(StabilityTest& t, std::string_view head) {
    std::string up = text::upper(head);
    std::string_view u = up;
    if (u.starts_with("ECT")) {
        t.kind = TestKind::extended_column;
        u.remove_prefix(3);
        if (u == "X") {
            return;
        }
        if (u.empty() || (u[0] != 'P' && u[0] != 'N')) {
            fail("'" + std::string(head) + "' is not an ECT result such as ECTP12, ECTN4 or ECTX");
        }
        t.propagation = u[0] == 'P' ? Propagation::across : Propagation::not_across;
        u.remove_prefix(1);
        t.score = u == "V" ? 0 : taps(u, head, 30);
        return;
    }
    if (u.starts_with("CT")) {
        t.kind = TestKind::compression;
        u.remove_prefix(2);
        if (u == "N") {
            return;
        }
        t.score = u == "V" ? 0 : taps(u, head, 30);
        return;
    }
    if (u.starts_with("RB")) {
        t.kind = TestKind::rutschblock;
        u.remove_prefix(2);
        t.score = taps(u, head, 7);
        return;
    }
    if (u == "PST") {
        t.kind = TestKind::propagation_saw;
        return;
    }
    if (u == "SF") {
        t.kind = TestKind::shear_frame;
        return;
    }
    fail("unknown stability test '" + std::string(head) + "'");
}

void read_pst(StabilityTest& t, std::string_view lengths, std::string_view result) {
    auto parts = text::split(lengths, '/');
    auto cut = parts.size() == 2 ? text::number(parts[0]) : std::nullopt;
    auto column = parts.size() == 2 ? text::number(parts[1]) : std::nullopt;
    if (!cut || !column || *cut <= 0 || *column <= *cut) {
        fail("a PST needs the cut and column lengths in cm, such as 35/100");
    }
    t.cut_cm = cut;
    t.column_cm = column;
    if (text::iequals(result, "End")) {
        t.propagation = Propagation::to_end;
    } else if (text::iequals(result, "SF")) {
        t.propagation = Propagation::slab_fracture;
    } else if (text::iequals(result, "Arr")) {
        t.propagation = Propagation::arrest;
    } else {
        fail("a PST ends with End, SF or Arr, not '" + std::string(result) + "'");
    }
}

}  // namespace

std::string_view kind_code(TestKind kind) {
    switch (kind) {
        case TestKind::compression:
            return "CT";
        case TestKind::extended_column:
            return "ECT";
        case TestKind::rutschblock:
            return "RB";
        case TestKind::propagation_saw:
            return "PST";
        case TestKind::shear_frame:
            return "SF";
    }
    return "";
}

StabilityTest StabilityTest::parse(std::string_view s) {
    auto f = text::fields(s);
    if (f.empty()) {
        fail("empty stability test");
    }
    StabilityTest t;
    read_head(t, f[0]);
    std::size_t i = 1;
    auto next = [&]() -> std::optional<std::string_view> {
        if (i < f.size() && !text::iequals(f[i], "down") && !text::iequals(f[i], "at")) {
            return f[i++];
        }
        return std::nullopt;
    };
    if (t.kind == TestKind::propagation_saw) {
        auto lengths = next();
        auto result = next();
        if (!lengths || !result) {
            fail("a PST is written as PST 35/100 End");
        }
        read_pst(t, *lengths, *result);
    } else if (t.kind == TestKind::shear_frame) {
        auto value = next();
        auto kpa = value ? text::number(*value) : std::nullopt;
        if (!kpa || *kpa <= 0) {
            fail("a shear frame test needs its strength in kPa, such as SF 0.85");
        }
        t.strength = kpa;
    } else if (auto extra = next()) {
        if (t.kind == TestKind::compression) {
            t.character = known(*extra, ct_characters, "fracture character");
        } else if (t.kind == TestKind::rutschblock) {
            t.character = known(*extra, rb_releases, "release type");
        } else {
            fail("unexpected '" + std::string(*extra) + "' after " + std::string(f[0]));
        }
    }
    if (i < f.size()) {
        bool down = text::iequals(f[i], "down");
        if (i + 1 >= f.size()) {
            fail("'" + std::string(f[i]) + "' needs a number of cm");
        }
        auto cm = text::number(f[i + 1]);
        if (!cm || *cm < 0) {
            fail("'" + std::string(f[i + 1]) + "' is not a number of cm");
        }
        (down ? t.depth : t.height) = cm;
        i += 2;
    }
    if (i < f.size()) {
        fail("unexpected '" + std::string(f[i]) + "' after the location");
    }
    if (!t.fractured() && (t.depth || t.height)) {
        fail(std::string(f[0]) + " found no failure, so it has no depth");
    }
    return t;
}

bool StabilityTest::fractured() const noexcept {
    switch (kind) {
        case TestKind::compression:
        case TestKind::extended_column:
            return score.has_value();
        case TestKind::rutschblock:
            return score.has_value() && *score < 7;
        case TestKind::propagation_saw:
        case TestKind::shear_frame:
            return true;
    }
    return false;
}

std::string StabilityTest::code() const {
    auto score_text = [&] { return *score == 0 ? std::string("V") : std::to_string(*score); };
    switch (kind) {
        case TestKind::compression: {
            std::string out = score ? "CT" + score_text() : "CTN";
            return character.empty() ? out : out + " " + character;
        }
        case TestKind::extended_column:
            if (!score) {
                return "ECTX";
            }
            return std::string("ECT") + (propagation == Propagation::across ? "P" : "N") +
                   score_text();
        case TestKind::rutschblock: {
            std::string out = "RB" + std::to_string(*score);
            return character.empty() ? out : out + " " + character;
        }
        case TestKind::propagation_saw: {
            std::string_view result = propagation == Propagation::to_end          ? "End"
                                      : propagation == Propagation::slab_fracture ? "SF"
                                                                                  : "Arr";
            return std::format("PST {:g}/{:g} {}", *cut_cm, *column_cm, result);
        }
        case TestKind::shear_frame:
            return std::format("SF {:g}", *strength);
    }
    return "";
}

}  // namespace firn
