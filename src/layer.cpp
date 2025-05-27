#include "firnline/layer.hpp"

#include <format>

#include "firnline/error.hpp"
#include "firnline/text.hpp"

namespace firn {

namespace {

std::string size_text(double mm) {
    return std::format("{:g}", mm);
}

}  // namespace

GrainSize GrainSize::parse(std::string_view s) {
    std::string_view t = text::trim(s);
    auto fail = [&](const std::string& why) -> GrainSize {
        throw InputError("grain size '" + std::string(s) + "' " + why);
    };
    auto dash = t.find('-', 1);
    if (dash == std::string_view::npos) {
        auto v = text::number(t);
        if (!v) {
            return fail("is not a number of millimetres");
        }
        if (*v <= 0) {
            return fail("must be above zero");
        }
        return {*v, *v};
    }
    auto a = text::number(t.substr(0, dash));
    auto b = text::number(t.substr(dash + 1));
    if (!a || !b) {
        return fail("is not a range such as 0.5-1");
    }
    if (*a <= 0 || *b < *a) {
        return fail("must run from a smaller size above zero to a larger one");
    }
    return {*a, *b};
}

std::string GrainSize::code() const {
    if (smallest == largest) {
        return size_text(smallest);
    }
    return size_text(smallest) + "-" + size_text(largest);
}

Layer Layer::parse(std::string_view line) {
    auto f = text::fields(line);
    if (f.size() < 7) {
        throw InputError("a layer needs top, bottom, grain, size, hardness, density and wetness");
    }
    auto number = [](std::string_view field, const char* what) {
        auto v = text::number(field);
        if (!v) {
            throw InputError(std::string(what) + " '" + std::string(field) + "' is not a number");
        }
        return *v;
    };
    auto grains = text::split(f[2], '/');
    if (grains.size() > 2) {
        throw InputError("a layer takes at most a primary and a secondary grain form");
    }
    Layer layer(GrainForm::parse(grains[0]));
    if (grains.size() == 2) {
        layer.secondary = GrainForm::parse(grains[1]);
    }
    layer.top = number(f[0], "top");
    layer.bottom = number(f[1], "bottom");
    if (f[3] != "-") {
        layer.size = GrainSize::parse(f[3]);
    }
    if (f[4] != "-") {
        layer.hardness = Hardness::parse(f[4]);
    }
    if (f[5] != "-") {
        double rho = number(f[5], "density");
        if (rho <= 0 || rho > 917) {
            throw InputError("density must lie above 0 and at most 917 kg/m3, the density of ice");
        }
        layer.density = rho;
    }
    if (f[6] != "-") {
        layer.wetness = Wetness::parse(f[6]);
    }
    if (f.size() > 7) {
        const char* from = f[7].data();
        const char* to = f.back().data() + f.back().size();
        layer.comment = std::string(from, static_cast<std::size_t>(to - from));
    }
    return layer;
}

std::string Layer::grain_code() const {
    if (!secondary) {
        return form.code();
    }
    return form.code() + "/" + secondary->code();
}

}  // namespace firn
