#include "firnline/lemons.hpp"

#include <cmath>

namespace firn {

namespace {

/// The softer of two layers, breaking a tie towards persistent and then larger grains.
const Layer* weaker(const Layer& a, const Layer& b) {
    if (a.hardness && b.hardness && a.hardness->index() != b.hardness->index()) {
        return a.hardness->index() < b.hardness->index() ? &a : &b;
    }
    if (a.form.persistent() != b.form.persistent()) {
        return a.form.persistent() ? &a : &b;
    }
    if (a.size && b.size && a.size->average() != b.size->average()) {
        return a.size->average() > b.size->average() ? &a : &b;
    }
    // Weak layers sit under slabs far more often than over them.
    return &b;
}

void set(Interface& i, Lemon l, bool value) {
    i.flags[static_cast<int>(l)] = value;
    i.known[static_cast<int>(l)] = true;
}

Interface judge(const Profile& p, const Layer& above, const Layer& below,
                const LemonThresholds& limits) {
    Interface i{below.top, p.depth_of(below.top), &above, &below, weaker(above, below)};
    const Layer& weak = *i.weak;
    if (weak.size) {
        set(i, Lemon::grain_size, weak.size->average() >= limits.grain_size);
    }
    if (above.size && below.size) {
        double d = std::abs(above.size->average() - below.size->average());
        set(i, Lemon::grain_size_difference, d >= limits.grain_size_difference - 1e-9);
    }
    if (weak.hardness) {
        set(i, Lemon::hardness, weak.hardness->index() <= limits.hardness + 1e-9);
    }
    if (above.hardness && below.hardness) {
        double d = std::abs(above.hardness->index() - below.hardness->index());
        set(i, Lemon::hardness_difference, d >= limits.hardness_difference - 1e-9);
    }
    set(i, Lemon::persistent, weak.form.persistent());
    set(i, Lemon::depth, i.depth >= limits.shallowest && i.depth <= limits.deepest);
    return i;
}

}  // namespace

std::string_view lemon_name(Lemon l) {
    switch (l) {
        case Lemon::grain_size:
            return "large grains";
        case Lemon::grain_size_difference:
            return "grain size change";
        case Lemon::hardness:
            return "soft";
        case Lemon::hardness_difference:
            return "hardness change";
        case Lemon::persistent:
            return "persistent grains";
        case Lemon::depth:
            return "skier depth";
    }
    return "";
}

int Interface::sum() const noexcept {
    int n = 0;
    for (bool f : flags) {
        n += f ? 1 : 0;
    }
    return n;
}

int Interface::judged() const noexcept {
    int n = 0;
    for (bool k : known) {
        n += k ? 1 : 0;
    }
    return n;
}

std::vector<Interface> interfaces(const Profile& profile, const LemonThresholds& limits) {
    std::vector<Interface> out;
    const auto& layers = profile.layers();
    for (std::size_t k = 1; k < layers.size(); ++k) {
        if (layers[k].top == layers[k - 1].bottom) {
            out.push_back(judge(profile, layers[k - 1], layers[k], limits));
        }
    }
    return out;
}

std::optional<Interface> worst_interface(const Profile& profile, const LemonThresholds& limits) {
    std::optional<Interface> best;
    for (const auto& i : interfaces(profile, limits)) {
        if (!best || i.sum() > best->sum()) {
            best = i;
        }
    }
    return best;
}

}  // namespace firn
