#pragma once

#include <string>
#include <string_view>

namespace firn {

/// Hand hardness, the object an observer can push into a layer with a force of 10 to 15 N.
///
/// The index runs fist = 1, four fingers = 2, one finger = 3, pencil = 4, knife = 5 and ice = 6.
/// A trailing '+' or '-' moves a third of a step, so "4F+" is 2.33 and "1F-" is 2.67. A range
/// such as "4F-1F" records a layer between two steps and sits halfway between them.
class Hardness {
  public:
    /// Reads a code such as "F", "4F+", "1F-", "P" or the range "F-4F". Case is ignored.
    /// Throws InputError for anything else.
    static Hardness parse(std::string_view code);

    /// The closest single code to an index, clamped to the scale from "F-" to "I".
    static Hardness nearest(double index);

    /// The index, in steps from fist (1) to ice (6).
    double index() const noexcept { return (low_ + high_) / 6.0; }

    /// The canonical code: upper case, with a range written low first.
    std::string code() const;

    bool is_range() const noexcept { return low_ != high_; }

    /// The approximate ram resistance band in newtons for this step, from the International
    /// Classification for Seasonal Snow on the Ground. Ranges take the band of both steps.
    struct Band {
        double low;
        double high;
    };
    Band ram_resistance() const noexcept;

    friend bool operator==(const Hardness&, const Hardness&) = default;

  private:
    Hardness(int low, int high) : low_(low), high_(high) {}

    // Both ends in thirds of a step: fist is 3, fist plus 4, four fingers minus 5.
    int low_;
    int high_;
};

}  // namespace firn
