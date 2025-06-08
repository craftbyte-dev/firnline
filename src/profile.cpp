#include "firnline/profile.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <format>
#include <initializer_list>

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

namespace {

std::string one_of(std::string_view s, std::initializer_list<std::string_view> codes,
                   const char* what) {
    std::string up = text::upper(text::trim(s));
    for (auto c : codes) {
        if (c == up) {
            return up;
        }
    }
    std::string list;
    for (auto c : codes) {
        list += (list.empty() ? "" : ", ") + std::string(c);
    }
    throw InputError(std::string(what) + " '" + std::string(s) + "' is not one of " + list);
}

}  // namespace

std::string parse_sky(std::string_view s) {
    return one_of(s, {"CLR", "FEW", "SCT", "BKN", "OVC", "X"}, "sky");
}

std::string parse_precipitation(std::string_view s) {
    return one_of(s, {"NIL", "S-1", "S1", "S2", "S5", "S10", "G", "RV", "RL", "RM", "RH"},
                  "precipitation");
}

std::string parse_wind(std::string_view s) {
    auto f = text::fields(s);
    if (f.empty() || f.size() > 2) {
        throw InputError("wind is a speed class and a direction, such as M NE");
    }
    std::string speed = one_of(f[0], {"C", "L", "M", "S", "X"}, "wind speed");
    if (f.size() == 1) {
        return speed;
    }
    return speed + " " + std::string(compass_point(parse_aspect(f[1])));
}

std::string_view compass_point(double degrees) {
    double d = std::fmod(std::fmod(degrees, 360.0) + 360.0, 360.0);
    auto i = static_cast<std::size_t>(std::lround(d / 22.5)) % points.size();
    return points[i];
}

Profile::Profile(Site site, double height, std::vector<Layer> layers, Observations observations)
    : site_(std::move(site)),
      height_(height),
      layers_(std::move(layers)),
      observations_(std::move(observations)) {
    if (!(height_ > 0)) {
        throw InputError("the snow height must be above zero, not " + cm(height_));
    }
    fit_layers();
    fit_temperatures();
    place_tests();
    fit_ram();
}

void Profile::fit_ram() const {
    if (!observations_.ram) {
        return;
    }
    const auto& ram = *observations_.ram;
    if (!(ram.hammer_kg > 0) || ram.tube_kg < 0) {
        throw InputError("a ram profile needs a hammer heavier than nothing");
    }
    double above = 0;
    for (const auto& s : ram.steps) {
        if (s.drops < 0 || s.fall_cm < 0 || (s.drops > 0 && !(s.fall_cm > 0))) {
            throw InputError("a ram step needs a count of drops and a fall above zero");
        }
        if (s.depth_cm < above) {
            throw InputError("the ram went from " + cm(above) + " back up to " + cm(s.depth_cm));
        }
        if (s.depth_cm > height_) {
            throw InputError("the ram reached " + cm(s.depth_cm) + ", below the snowpack of " +
                             cm(height_));
        }
        above = s.depth_cm;
    }
}

void Profile::fit_layers() {
    if (layers_.empty()) {
        throw InputError("the pit has no layers");
    }
    std::stable_sort(layers_.begin(), layers_.end(),
                     [](const Layer& a, const Layer& b) { return a.top > b.top; });
    const Layer* above = nullptr;
    for (const auto& layer : layers_) {
        std::string span = "the layer from " + cm(layer.top) + " to " + cm(layer.bottom);
        if (layer.top <= layer.bottom) {
            throw InputError(span + " has its top at or below its bottom");
        }
        if (layer.bottom < 0 || layer.top > height_) {
            throw InputError(span + " lies outside the snowpack of " + cm(height_));
        }
        if (above != nullptr && layer.top > above->bottom) {
            throw InputError(span + " overlaps the one above it, which ends at " +
                             cm(above->bottom));
        }
        above = &layer;
    }
}

void Profile::fit_temperatures() {
    auto& readings = observations_.temperatures;
    std::stable_sort(
        readings.begin(), readings.end(),
        [](const TemperaturePoint& a, const TemperaturePoint& b) { return a.height > b.height; });
    for (std::size_t i = 0; i < readings.size(); ++i) {
        const auto& t = readings[i];
        if (t.height < 0 || t.height > height_) {
            throw InputError("the temperature reading at " + cm(t.height) +
                             " lies outside the snowpack of " + cm(height_));
        }
        if (i > 0 && t.height == readings[i - 1].height) {
            throw InputError("two temperature readings at " + cm(t.height));
        }
    }
}

void Profile::place_tests() {
    for (auto& test : observations_.tests) {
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
