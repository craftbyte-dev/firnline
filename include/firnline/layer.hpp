#pragma once

#include <optional>
#include <string>
#include <string_view>
#include <utility>

#include "firnline/grain.hpp"
#include "firnline/hardness.hpp"
#include "firnline/wetness.hpp"

namespace firn {

/// Grain size in millimetres, recorded as one value ("1.5") or as a range of the typical grains
/// ("0.5-1"). The average is the midpoint of the range and the largest is its upper end.
struct GrainSize {
    double smallest;
    double largest;

    /// Throws InputError for anything that is not a positive size or an ordered range.
    static GrainSize parse(std::string_view s);

    double average() const noexcept { return (smallest + largest) / 2.0; }

    std::string code() const;

    friend bool operator==(const GrainSize&, const GrainSize&) = default;
};

/// One layer of a snow pit, with heights in centimetres above the ground.
struct Layer {
    explicit Layer(GrainForm f) : form(std::move(f)) {}

    double top = 0;
    double bottom = 0;
    GrainForm form;
    std::optional<GrainForm> secondary;
    std::optional<GrainSize> size;
    std::optional<Hardness> hardness;
    std::optional<double> density;  ///< kg/m3, when it was measured
    Wetness wetness = Wetness::dry();
    std::string comment;

    double thickness() const noexcept { return top - bottom; }
    double middle() const noexcept { return (top + bottom) / 2.0; }

    /// Whether a height lies in the layer. The top belongs to the layer, the bottom to the one
    /// below, so every height in a pit falls in exactly one layer.
    bool contains(double height) const noexcept { return height <= top && height > bottom; }

    /// The grain code as written in a profile: "FC" or, with a secondary form, "FC/DH".
    std::string grain_code() const;

    /// Reads a layer line of a pit file: top, bottom, grain, size, hardness, density and
    /// wetness, then a comment that keeps the observer's own spacing. A '-' marks a value that
    /// was not recorded. Throws InputError for anything it cannot use.
    static Layer parse(std::string_view line);
};

}  // namespace firn
