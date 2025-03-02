#pragma once

#include <optional>
#include <string>
#include <string_view>

namespace firn {

/// The field tests of snowpack stability that a pit file can record.
enum class TestKind {
    compression,      ///< CT: 30 cm column, ten taps each from wrist, elbow and shoulder
    extended_column,  ///< ECT: 90 cm column tapped at one end to see if a fracture crosses it
    rutschblock,      ///< RB: a 2 m block loaded by a skier in seven steps
    propagation_saw,  ///< PST: a saw drawn up the weak layer until the fracture runs on its own
    shear_frame,      ///< SF: the force to shear a 250 cm2 frame along the weak layer
};

/// How a fracture behaved in an extended column or a propagation saw test.
enum class Propagation {
    none,           ///< not a test that records it, or no fracture
    across,         ///< ECTP: the fracture crossed the whole column
    not_across,     ///< ECTN: it started but did not cross
    to_end,         ///< PST End: it ran to the end of the column
    slab_fracture,  ///< PST SF: it stopped where the slab broke
    arrest,         ///< PST Arr: it stopped in the weak layer
};

/// One stability test result as written in a pit file, for example "ECTP12 down 45",
/// "CT13 SP down 45", "RB4 WB at 120", "PST 35/100 End down 45" or "SF 0.85 down 45". The
/// failure is located as a depth below the surface ("down") or a height above the ground ("at").
struct StabilityTest {
    TestKind kind = TestKind::compression;

    /// Taps for CT and ECT, where 0 means the column failed while it was being cut, or the
    /// loading step for RB. Nothing when the column did not fail.
    std::optional<int> score;

    Propagation propagation = Propagation::none;

    /// The fracture character of a CT (SC, SP, RP, PC, BRK or the shear quality Q1 to Q3) or the
    /// release type of an RB (WB, MB, EB), when it was recorded.
    std::string character;

    std::optional<double> cut_cm;     ///< PST: the length sawn when the fracture ran
    std::optional<double> column_cm;  ///< PST: the column length
    std::optional<double> strength;   ///< SF: the shear strength read off the gauge, kPa

    std::optional<double> depth;   ///< the failure as recorded below the surface, cm
    std::optional<double> height;  ///< the failure above the ground, cm, once it is known

    /// Reads one result. Throws InputError for codes, scores or locations it cannot use.
    static StabilityTest parse(std::string_view s);

    /// Whether the test found a failure at all.
    bool fractured() const noexcept;

    /// The result written back the way the observation guidelines write it, without the location.
    std::string code() const;
};

/// The short name of a kind of test: "CT", "ECT", "RB", "PST" or "SF".
std::string_view kind_code(TestKind kind);

}  // namespace firn
