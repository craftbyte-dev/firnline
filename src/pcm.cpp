#include "firnline/pcm.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

#include "firnline/load.hpp"

namespace firn {

PcmRun run_pcm(const Path& path, const PcmOptions& options) {
    if (options.mu < 0 || !(options.md > 0) || !(options.flow_density > 0)) {
        throw std::invalid_argument("the PCM model needs mu >= 0, M/D > 0 and a flow density");
    }
    const auto& p = path.points();
    PcmRun run;
    run.points.push_back({p[0].distance, p[0].elevation, 0, 0});
    double v2 = 0;
    double previous_theta = 0;
    for (std::size_t i = 0; i + 1 < p.size(); ++i) {
        double dx = p[i + 1].distance - p[i].distance;
        double dz = p[i].elevation - p[i + 1].elevation;
        double theta = std::atan2(dz, dx);
        double length = std::hypot(dx, dz);
        if (i > 0 && theta < previous_theta) {
            double c = std::cos(previous_theta - theta);
            v2 *= c * c;
        }
        double mu = p[i].mu.value_or(options.mu);
        double md = p[i].md.value_or(options.md);
        double a = gravity * (std::sin(theta) - mu * std::cos(theta));
        double fade = std::exp(-2 * length / md);
        double end = a * md * (1 - fade) + v2 * fade;
        if (end <= 0) {
            // It stops within the segment, where v^2 falls to zero.
            double s = v2 > 0 && a < 0 ? -md / 2 * std::log(a * md / (a * md - v2)) : 0.0;
            double f = std::clamp(s / length, 0.0, 1.0);
            run.stop_distance = p[i].distance + f * dx;
            run.stop_elevation = p[i].elevation - f * dz;
            return run;
        }
        v2 = end;
        double v = std::sqrt(v2);
        run.peak_speed = std::max(run.peak_speed, v);
        run.points.push_back({p[i + 1].distance, p[i + 1].elevation, v, options.flow_density * v2});
        previous_theta = theta;
    }
    return run;
}

std::string_view damage(double pressure_pa) {
    double kpa = pressure_pa / 1000.0;
    if (kpa >= 1000) {
        return "moves reinforced concrete";
    }
    if (kpa >= 100) {
        return "uproots mature forest";
    }
    if (kpa >= 30) {
        return "destroys wood frame houses";
    }
    if (kpa >= 5) {
        return "pushes in doors";
    }
    if (kpa >= 1) {
        return "breaks windows";
    }
    return "";
}

}  // namespace firn
