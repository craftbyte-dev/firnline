#pragma once

#include <filesystem>
#include <istream>
#include <optional>
#include <string_view>
#include <vector>

namespace firn {

/// A point on the long profile of an avalanche path, from the top of the starting zone down.
struct PathPoint {
    double distance;   ///< horizontal distance from the top, m
    double elevation;  ///< m above sea level
    /// The sliding friction and mass to drag ratio of the segment that starts here, when the
    /// path gives them: a forest or a gully can slow an avalanche more than open slopes do.
    std::optional<double> mu = std::nullopt;
    std::optional<double> md = std::nullopt;
};

/// The long profile of a path, read down the fall line.
class Path {
  public:
    /// Throws InputError for fewer than two points or distances that do not grow.
    explicit Path(std::vector<PathPoint> points);

    const std::vector<PathPoint>& points() const noexcept { return points_; }

    const PathPoint& top() const noexcept { return points_.front(); }
    const PathPoint& end() const noexcept { return points_.back(); }

    /// The ground elevation at a horizontal distance, interpolated between points.
    double elevation_at(double distance) const;

    /// The slope of a segment in degrees, positive downhill. Segment i runs from point i to i+1.
    double segment_slope(std::size_t i) const;

    /// The first distance at which the path flattens to the given angle or less, which is where
    /// the beta point of the alpha-beta model sits for 10 degrees. Nothing when it never does.
    std::optional<double> first_flattening(double degrees) const;

  private:
    std::vector<PathPoint> points_;
};

/// Reads a path profile as comma separated "distance,elevation" rows under a header row. Two
/// more columns, "mu" and "md", may give the friction and mass to drag ratio of the segment
/// starting at each point; an empty cell or "-" leaves the run's own value.
Path parse_path(std::string_view text);
Path read_path(std::istream& in);
Path read_path_file(const std::filesystem::path& path);

}  // namespace firn
