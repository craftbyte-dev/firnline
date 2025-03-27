#include "firnline/terrain.hpp"

#include <cmath>
#include <format>
#include <numbers>
#include <string>
#include <utility>

#include "firnline/error.hpp"
#include "firnline/lines.hpp"
#include "firnline/text.hpp"

namespace firn {

Path::Path(std::vector<PathPoint> points) : points_(std::move(points)) {
    if (points_.size() < 2) {
        throw InputError("a path needs at least two points");
    }
    for (std::size_t i = 1; i < points_.size(); ++i) {
        if (points_[i].distance <= points_[i - 1].distance) {
            throw InputError(
                std::format("path distances must grow from the top down, but {:g} m "
                            "follows {:g} m",
                            points_[i].distance, points_[i - 1].distance));
        }
    }
}

double Path::elevation_at(double distance) const {
    if (distance <= points_.front().distance) {
        return points_.front().elevation;
    }
    for (std::size_t i = 1; i < points_.size(); ++i) {
        const auto& a = points_[i - 1];
        const auto& b = points_[i];
        if (distance <= b.distance) {
            double f = (distance - a.distance) / (b.distance - a.distance);
            return a.elevation + f * (b.elevation - a.elevation);
        }
    }
    return points_.back().elevation;
}

double Path::segment_slope(std::size_t i) const {
    const auto& a = points_[i];
    const auto& b = points_[i + 1];
    return std::atan2(a.elevation - b.elevation, b.distance - a.distance) * 180.0 /
           std::numbers::pi;
}

std::optional<double> Path::first_flattening(double degrees) const {
    for (std::size_t i = 0; i + 1 < points_.size(); ++i) {
        if (segment_slope(i) <= degrees) {
            return points_[i].distance;
        }
    }
    return std::nullopt;
}

Path parse_path(std::string_view all) {
    std::vector<PathPoint> points;
    bool header = false;
    for (const auto& l : text::lines(all)) {
        int line = l.number;
        std::string_view s = text::strip_comment(l.text);
        if (s.empty()) {
            continue;
        }
        auto cells = text::split(s, ',');
        if (!header) {
            if (cells.size() != 2 || !text::iequals(cells[0], "distance") ||
                !text::iequals(cells[1], "elevation")) {
                throw InputError("a path file starts with the header distance,elevation", line);
            }
            header = true;
            continue;
        }
        auto d = cells.size() == 2 ? text::number(cells[0]) : std::nullopt;
        auto z = cells.size() == 2 ? text::number(cells[1]) : std::nullopt;
        if (!d || !z) {
            throw InputError("expected a distance and an elevation in metres", line);
        }
        if (!points.empty() && *d <= points.back().distance) {
            throw InputError("path distances must grow from the top down", line);
        }
        points.push_back({*d, *z});
    }
    return Path(std::move(points));
}

Path read_path(std::istream& in) {
    return parse_path(text::read_all(in));
}

Path read_path_file(const std::filesystem::path& path) {
    return parse_path(text::read_file(path));
}

}  // namespace firn
