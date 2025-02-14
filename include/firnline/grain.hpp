#pragma once

#include <string>
#include <string_view>
#include <utility>

namespace firn {

/// The nine main grain shape classes of the International Classification for Seasonal Snow on
/// the Ground (Fierz and others, 2009).
enum class GrainClass {
    PP,  ///< precipitation particles
    MM,  ///< machine made snow
    DF,  ///< decomposing and fragmented precipitation particles
    RG,  ///< rounded grains
    FC,  ///< faceted crystals
    DH,  ///< depth hoar
    SH,  ///< surface hoar
    MF,  ///< melt forms
    IF,  ///< ice formations
};

/// The two letter code of a class, such as "FC".
std::string_view class_code(GrainClass c);

/// The class name as the classification gives it, such as "faceted crystals".
std::string_view class_name(GrainClass c);

/// A grain shape: a main class and, when the observer recorded one, a subclass.
class GrainForm {
  public:
    /// Reads a code such as "FC", "FCxr", "dh" or "SHsu". The class is matched without regard to
    /// case and the subclass must be one the classification defines for that class.
    /// Throws InputError otherwise.
    static GrainForm parse(std::string_view code);

    explicit GrainForm(GrainClass main) : main_(main) {}

    GrainClass main() const noexcept { return main_; }

    /// The subclass letters such as "xr", or empty when only the class was recorded.
    const std::string& subclass() const noexcept { return sub_; }

    /// The code as written in a profile: "FC" or "FCxr".
    std::string code() const;

    /// The subclass name when there is one, otherwise the class name.
    std::string_view name() const;

    /// Faceted crystals, depth hoar and surface hoar. These weak layers keep their weakness for
    /// weeks and drive most deep slab accidents.
    bool persistent() const noexcept;

    /// Rounding forms of the persistent classes (FCxr, DHxr, SHxr), which are gaining strength.
    bool rounding() const noexcept;

    friend bool operator==(const GrainForm&, const GrainForm&) = default;

  private:
    GrainForm(GrainClass main, std::string sub) : main_(main), sub_(std::move(sub)) {}

    GrainClass main_;
    std::string sub_;
};

}  // namespace firn
