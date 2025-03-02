#include "firnline/profile.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <format>

#include "firnline/error.hpp"
#include "firnline/text.hpp"

namespace firn {

namespace {

constexpr std::array<std::string_view, 16> points{"N", "NNE", "NE", "ENE", "E", "ESE", "SE", "SSE",
                                                  "S", "SSW", "SW", "WSW", "W", "WNW", "NW", "NNW"};

std::string cm(double v) {
    return std::format("{:g} cm", v);
}

}  // namespace

double parse_aspect(std::string_view s) {
    std::string_view t = text::trim(s);
    for (std::size_t i = 0; i < points.size(); ++i) {
        if (text::iequals(t, points[i])) {
            return static_cast<double>(i) * 22.5;
        }
    }
    auto v = text::number(t);
    if (!v || *v < 0 || *v > 360) {
        throw InputError("aspect '" + std::string(s) +
                         "' is neither a compass point nor degrees from 0 to 360");
    }
    return *v == 360 ? 0 : *v;
}

std::string_view compass_point(double degrees) {
    double d = std::fmod(std::fmod(degrees, 360.0) + 360.0, 360.0);
    auto i = static_cast<std::size_t>(std::lround(d / 22.5)) % points.size();
    return points[i];
}

Profile::Profile(Site site, double height, std::vector<Layer> layers,
                 std::vector<TemperaturePoint> temperatures, std::vector<StabilityTest> tests)
    : site_(std::move(site)),
      height_(height),
      layers_(std::move(layers)),
      temperatures_(std::move(temperatures)),
      tests_(std::move(tests)) {
    if (!(height_ > 0)) {
        throw InputError("the snow height must be above zero, not " + cm(height_));
    }
    if (layers_.empty()) {
        throw InputError("the pit has no layers");
    }
    std::stable_sort(layers_.begin(), layers_.end(),
                     [](const Layer& a, const Layer& b) { return a.top > b.top; });
    for (const auto& layer : layers_) {
        if (layer.top <= layer.bottom) {
            throw InputError("the layer from " + cm(layer.top) + " to " + cm(layer.bottom) +
                             " has its top at or below its bottom");
        }
        if (layer.bottom < 0 || layer.top > height_) {
            throw InputError("the layer from " + cm(layer.top) + " to " + cm(layer.bottom) +
                             " lies outside the snowpack of " + cm(height_));
        }
    }
    for (std::size_t i = 1; i < layers_.size(); ++i) {
        if (layers_[i].top > layers_[i - 1].bottom) {
            throw InputError("the layer from " + cm(layers_[i].top) + " to " +
                             cm(layers_[i].bottom) + " overlaps the one above it, which ends at " +
                             cm(layers_[i - 1].bottom));
        }
    }
    std::stable_sort(
        temperatures_.begin(), temperatures_.end(),
        [](const TemperaturePoint& a, const TemperaturePoint& b) { return a.height > b.height; });
    for (std::size_t i = 0; i < temperatures_.size(); ++i) {
        const auto& t = temperatures_[i];
        if (t.height < 0 || t.height > height_) {
            throw InputError("the temperature reading at " + cm(t.height) +
                             " lies outside the snowpack of " + cm(height_));
        }
        if (i > 0 && t.height == temperatures_[i - 1].height) {
            throw InputError("two temperature readings at " + cm(t.height));
        }
    }
    for (auto& test : tests_) {
        if (test.depth && !test.height) {
            test.height = height_ - *test.depth;
        }
        if (test.height && (*test.height < 0 || *test.height > height_)) {
            throw InputError("the " + test.code() + " failure at " + cm(*test.height) +
                             " lies outside the snowpack of " + cm(height_));
        }
        if (test.depth && std::abs(height_ - *test.depth - *test.height) > 1e-9) {
            throw InputError("the " + test.code() + " failure is given both a depth and a height " +
                             "that do not agree");
        }
    }
}

const Layer* Profile::layer_at(double height) const noexcept {
    for (const auto& layer : layers_) {
        if (layer.contains(height)) {
            return &layer;
        }
    }
    // The ground itself belongs to the lowest layer when that layer reaches it.
    if (height == 0 && layers_.back().bottom == 0) {
        return &layers_.back();
    }
    return nullptr;
}

std::vector<Profile::Gap> Profile::gaps() const {
    std::vector<Gap> out;
    double above = height_;
    for (const auto& layer : layers_) {
        if (layer.top < above) {
            out.push_back({above, layer.top});
        }
        above = layer.bottom;
    }
    if (above > 0) {
        out.push_back({above, 0});
    }
    return out;
}

}  // namespace firn
