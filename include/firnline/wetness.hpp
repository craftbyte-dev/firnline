#pragma once

#include <string>
#include <string_view>

namespace firn {

/// Liquid water content as an observer judges it in the pit: dry (D), moist (M), wet (W),
/// very wet (V) and soaked (S), indexed 1 to 5. A range such as "M-W" sits halfway between.
class Wetness {
  public:
    /// Reads "D", "M", "W", "V", "S" or a range of two neighbours such as "D-M".
    /// Throws InputError otherwise.
    static Wetness parse(std::string_view code);

    static Wetness dry() { return Wetness(2, 2); }

    double index() const noexcept { return (low_ + high_) / 4.0; }

    std::string code() const;

    /// Whether the layer holds no liquid water at all.
    bool is_dry() const noexcept { return high_ == 2; }

    /// The rough volume fraction of liquid water in percent that the class stands for: the
    /// midpoint of the band the classification gives, 0 for dry and 15 for soaked.
    double water_percent() const noexcept;

    friend bool operator==(const Wetness&, const Wetness&) = default;

  private:
    Wetness(int low, int high) : low_(low), high_(high) {}

    // Both ends doubled so that a range lands on a whole number: dry is 2, moist 4.
    int low_;
    int high_;
};

}  // namespace firn
