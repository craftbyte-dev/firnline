#include "firnline/heat.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <stdexcept>

#include "firnline/density.hpp"
#include "firnline/thermal.hpp"

namespace firn {

namespace {

/// The density at a height, taking a gap from the nearest layer above it, or below it at the
/// surface, as the load does.
double density_at(const Profile& p, double height) {
    const Layer* nearest = nullptr;
    for (const auto& l : p.layers()) {
        if (l.contains(height) || (height == 0 && l.bottom == 0)) {
            return density_of(l).kg_m3;
        }
        if (l.bottom >= height) {
            nearest = &l;
        }
    }
    if (nearest == nullptr) {
        nearest = &p.layers().front();
    }
    return density_of(*nearest).kg_m3;
}

/// Solves a tridiagonal system in place by the Thomas algorithm. a is below the diagonal, b on
/// it and c above it; d holds the right hand side and receives the solution.
void solve_tridiagonal(std::vector<double> a, std::vector<double> b, std::vector<double> c,
                       std::vector<double>& d) {
    std::size_t n = d.size();
    for (std::size_t i = 1; i < n; ++i) {
        double m = a[i] / b[i - 1];
        b[i] -= m * c[i - 1];
        d[i] -= m * d[i - 1];
    }
    d[n - 1] /= b[n - 1];
    for (std::size_t i = n - 1; i-- > 0;) {
        d[i] = (d[i] - c[i] * d[i + 1]) / b[i];
    }
}

}  // namespace

double conductivity(double kg_m3) {
    double rho = kg_m3 / 1000.0;
    if (rho < 0.156) {
        return 0.023 + 0.234 * rho;
    }
    return 0.138 - 1.01 * rho + 3.233 * rho * rho;
}

double SurfaceForcing::at(double seconds) const {
    double hour = start_hour + seconds / 3600.0;
    // Coldest at 06:00, warmest at 18:00.
    double t = mean_c - swing_c * std::cos((hour - 6.0) * std::numbers::pi / 12.0);
    return std::min(t, 0.0);
}

double HeatRun::end_at(double height) const {
    if (height <= heights.front()) {
        return end.front();
    }
    if (height >= heights.back()) {
        return end.back();
    }
    auto it = std::lower_bound(heights.begin(), heights.end(), height);
    auto i = static_cast<std::size_t>(it - heights.begin());
    double f = (height - heights[i - 1]) / (heights[i] - heights[i - 1]);
    return end[i - 1] + f * (end[i] - end[i - 1]);
}

double HeatRun::cold_content(const std::vector<double>& t) const {
    // The trapezoid rule over the grid, each point carrying half of each cell it bounds.
    double joules = 0;
    for (std::size_t i = 0; i + 1 < heights.size(); ++i) {
        double dz = (heights[i + 1] - heights[i]) / 100.0;
        joules += dz / 2 * (capacity[i] * -t[i] + capacity[i + 1] * -t[i + 1]);
    }
    return joules;
}

std::size_t HeatRun::nearest(double height) const {
    auto it = std::lower_bound(heights.begin(), heights.end(), height);
    if (it == heights.end()) {
        return heights.size() - 1;
    }
    auto i = static_cast<std::size_t>(it - heights.begin());
    if (i > 0 && height - heights[i - 1] < heights[i] - height) {
        return i - 1;
    }
    return i;
}

HeatRun run_heat(const Profile& profile, const SurfaceForcing& surface,
                 const HeatOptions& options) {
    if (!(options.hours > 0) || !(options.step_s > 0) || !(options.cell_cm > 0) ||
        !(options.span_cm > 0)) {
        throw std::invalid_argument("a heat run needs positive hours, step, cell size and span");
    }
    double ground = options.ground_c.value_or(0);
    if (!options.ground_c && !profile.temperatures().empty() &&
        profile.temperatures().back().height == 0) {
        ground = std::min(profile.temperatures().back().celsius, 0.0);
    }
    double hs = profile.height();
    auto cells = static_cast<std::size_t>(std::max(2.0, std::ceil(hs / options.cell_cm)));
    double dz = hs / static_cast<double>(cells) / 100.0;
    std::size_t n = cells + 1;

    HeatRun run;
    run.hours = options.hours;
    std::vector<double> capacity(n);
    std::vector<double> k_face(cells);
    for (std::size_t i = 0; i < n; ++i) {
        double h = hs * static_cast<double>(i) / static_cast<double>(cells);
        run.heights.push_back(h);
        capacity[i] = density_at(profile, h) * ice_specific_heat;
    }
    run.capacity = capacity;
    for (std::size_t i = 0; i < cells; ++i) {
        double mid = (run.heights[i] + run.heights[i + 1]) / 2;
        k_face[i] = conductivity(density_at(profile, mid));
    }

    std::vector<double> t(n);
    for (std::size_t i = 0; i < n; ++i) {
        double h = run.heights[i];
        auto measured = temperature_at(profile, h);
        double line = ground + (surface.mean_c - ground) * h / hs;
        t[i] = std::min(measured.value_or(line), 0.0);
    }
    t.front() = ground;
    if (profile.temperatures().empty()) {
        t.back() = surface.at(0);
    }
    run.start = t;
    run.strongest_gradient.assign(n, 0.0);
    auto half =
        static_cast<std::size_t>(std::max(1.0, std::round(options.span_cm / 2 / (dz * 100))));

    auto steps = static_cast<long>(std::ceil(options.hours * 3600.0 / options.step_s));
    double dt = options.hours * 3600.0 / static_cast<double>(steps);
    std::vector<double> a(n);
    std::vector<double> b(n);
    std::vector<double> c(n);
    std::vector<double> d(n);
    for (long s = 1; s <= steps; ++s) {
        double top = surface.at(static_cast<double>(s) * dt);
        for (std::size_t i = 1; i + 1 < n; ++i) {
            double lo = k_face[i - 1] / (dz * dz);
            double hi = k_face[i] / (dz * dz);
            double r = dt / capacity[i];
            a[i] = -0.5 * r * lo;
            c[i] = -0.5 * r * hi;
            b[i] = 1 + 0.5 * r * (lo + hi);
            d[i] = t[i] + 0.5 * r * (lo * (t[i - 1] - t[i]) + hi * (t[i + 1] - t[i]));
        }
        // Fixed temperatures at the ground and the surface.
        a[0] = 0;
        b[0] = 1;
        c[0] = 0;
        d[0] = ground;
        a[n - 1] = 0;
        b[n - 1] = 1;
        c[n - 1] = 0;
        d[n - 1] = top;
        solve_tridiagonal(a, b, c, d);
        for (std::size_t i = 0; i < n; ++i) {
            t[i] = std::min(d[i], 0.0);
        }
        for (std::size_t i = 0; i < n; ++i) {
            std::size_t lo = i > half ? i - half : 0;
            std::size_t hi = std::min(i + half, n - 1);
            double g = std::abs(t[hi] - t[lo]) / (static_cast<double>(hi - lo) * dz);
            run.strongest_gradient[i] = std::max(run.strongest_gradient[i], g);
        }
    }
    run.end = t;
    return run;
}

}  // namespace firn
