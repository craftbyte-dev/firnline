#pragma once

#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "firnline/field_tests.hpp"
#include "firnline/layer.hpp"
#include "firnline/ram.hpp"

namespace firn {

/// Reads an aspect as a compass point ("N", "NE", "WSW") or as degrees from 0 to 360, and
/// returns degrees clockwise from north. Throws InputError otherwise.
double parse_aspect(std::string_view s);

/// Checks a sky, precipitation or wind observation against the codes field books use and
/// returns it in upper case. Throws InputError naming the codes it accepts.
std::string parse_sky(std::string_view s);
std::string parse_precipitation(std::string_view s);
std::string parse_wind(std::string_view s);

/// The sixteen point compass name of an aspect in degrees.
std::string_view compass_point(double degrees);

/// Where and when a pit was dug.
struct Site {
    std::string name;
    std::string date;
    std::string observer;
    std::optional<double> elevation;        ///< m above sea level
    std::optional<double> aspect;           ///< degrees clockwise from north
    std::optional<double> slope;            ///< degrees from horizontal
    std::optional<double> air_temperature;  ///< degrees Celsius
    std::string sky;                        ///< CLR, FEW, SCT, BKN, OVC or X (obscured)
    std::string precipitation;              ///< NIL, snow S-1 to S10, graupel G or rain RV to RH
    std::string wind;  ///< speed class C, L, M, S or X, then a compass direction
    /// Whether the observer measured down from the surface rather than up from the ground. The
    /// profile always holds heights above the ground; this only records how they were taken.
    bool measured_from_surface = false;
};

/// A snow temperature reading at a height above the ground.
struct TemperaturePoint {
    double height;   ///< cm above ground
    double celsius;  ///< degrees Celsius
};

/// What was measured in a pit besides its layers.
struct Observations {
    std::vector<TemperaturePoint> temperatures;
    std::vector<StabilityTest> tests;
    std::optional<RamProfile> ram;
};

/// A snow pit: the site, the total snow height and the layers from the surface down.
class Profile {
  public:
    /// Sorts the layers and temperatures from the top down and checks that they fit the pit:
    /// every layer has a top above its bottom, lies between the ground and the surface and does
    /// not overlap another, and every reading lies within the snowpack. Gaps between layers are
    /// allowed, since observers often skip a thin stretch, and are listed by gaps(). A test
    /// located by its depth below the surface is given the matching height above the ground.
    /// Throws InputError when the pit does not fit together.
    Profile(Site site, double height, std::vector<Layer> layers, Observations observations = {});

    const Site& site() const noexcept { return site_; }

    /// Total snow height (HS) in cm.
    double height() const noexcept { return height_; }

    /// The layers from the surface down.
    const std::vector<Layer>& layers() const noexcept { return layers_; }

    /// The temperature readings from the surface down.
    const std::vector<TemperaturePoint>& temperatures() const noexcept {
        return observations_.temperatures;
    }

    /// The stability tests in the order they were recorded.
    const std::vector<StabilityTest>& tests() const noexcept { return observations_.tests; }

    /// The ram penetrometer profile, when one was driven.
    const std::optional<RamProfile>& ram() const noexcept { return observations_.ram; }

    /// Depth below the surface in cm of a height above the ground.
    double depth_of(double height) const noexcept { return height_ - height; }

    /// The layer holding a height above the ground, or nullptr in a gap or outside the pit.
    const Layer* layer_at(double height) const noexcept;

    /// Stretches of the pit no layer describes, as (top, bottom) heights.
    struct Gap {
        double top;
        double bottom;
    };
    std::vector<Gap> gaps() const;

  private:
    void fit_layers();
    void fit_temperatures();
    void place_tests();
    void fit_ram() const;

    Site site_;
    double height_;
    std::vector<Layer> layers_;
    Observations observations_;
};

}  // namespace firn
